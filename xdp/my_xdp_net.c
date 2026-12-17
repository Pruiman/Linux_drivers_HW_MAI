// SPDX-License-Identifier: GPL-2.0
/*
 * Учебный виртуальный сетевой драйвер для лабораторной работы №1:
 * "Интеграция page_pool и нативного XDP (DRV_MODE) в сетевой драйвер Linux"
 *
 * Целевое ядро: Linux 6.x
 *
 * Архитектура:
 *   Модуль создает пару связанных Ethernet-интерфейсов: xdp0 и xdp1.
 *   Пакет, отправленный через xdp0 (ndo_start_xmit), помещается в SPSC-кольцо
 *   приема парного интерфейса xdp1, после чего планирует выполнение NAPI.
 */

#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/netdevice.h>
#include <linux/etherdevice.h>
#include <linux/skbuff.h>
#include <linux/bpf.h>
#include <linux/bpf_trace.h>
#include <linux/filter.h>
#include <linux/ethtool.h>
#include <linux/ptr_ring.h>
#include <net/xdp.h>
#include <net/page_pool/helpers.h>

#define DRV_NAME        "my_xdp_net"
#define RX_RING_SIZE    512

/* Максимальный MTU для линейного XDP (одна страница без фрагментации) */
#define MY_XDP_MAX_MTU  (PAGE_SIZE - XDP_PACKET_HEADROOM - \
                         SKB_DATA_ALIGN(sizeof(struct skb_shared_info)) - \
                         ETH_HLEN)

struct my_xdp_desc {
    struct page *page;
    u32 len;
};

struct my_xdp_stats {
    u64 rx_packets;
    u64 rx_bytes;
    u64 tx_packets;
    u64 tx_bytes;
    u64 xdp_drop;
    u64 xdp_pass;
    u64 xdp_redirect;
    u64 xdp_aborted;
    u64 xdp_errors;
};

struct my_xdp_priv {
    struct net_device *dev;
    struct net_device *peer;        /* Парный интерфейс (xdp0 <-> xdp1) */

    struct napi_struct napi;
    struct page_pool *page_pool;
    struct xdp_rxq_info xdp_rxq;
    struct bpf_prog __rcu *xdp_prog;

    /* Программное RX-кольцо для передачи страниц от peer->xmit в dev->poll */
    struct ptr_ring rx_queue;

    struct my_xdp_stats stats;
};

/* =========================================================================
 * ЭТАП 1: Инициализация и освобождение page_pool и xdp_rxq_info
 * ========================================================================= */

static int my_xdp_create_rx_pool(struct my_xdp_priv *priv)
{
    struct page_pool_params pp_params = {
        .order = 0,
        .flags = 0,
        .pool_size = RX_RING_SIZE,
        .nid = NUMA_NO_NODE,
        .napi = &priv->napi,
        .max_len = PAGE_SIZE - XDP_PACKET_HEADROOM -
                   SKB_DATA_ALIGN(sizeof(struct skb_shared_info)),
        .offset = XDP_PACKET_HEADROOM,
    };
    int err;

    priv->page_pool = page_pool_create(&pp_params);
    if (IS_ERR(priv->page_pool)) {
        err = PTR_ERR(priv->page_pool);
        priv->page_pool = NULL;
        return err;
    }

    err = xdp_rxq_info_reg(&priv->xdp_rxq, priv->dev, 0, priv->napi.napi_id);
    if (err < 0)
        goto err_pool;

    err = xdp_rxq_info_reg_mem_model(&priv->xdp_rxq, MEM_TYPE_PAGE_POOL,
                                     priv->page_pool);
    if (err < 0)
        goto err_rxq;

    return 0;

err_rxq:
    xdp_rxq_info_unreg(&priv->xdp_rxq);
err_pool:
    page_pool_destroy(priv->page_pool);
    priv->page_pool = NULL;
    return err;
}

static void my_xdp_destroy_rx_pool(struct my_xdp_priv *priv)
{
    if (xdp_rxq_info_is_reg(&priv->xdp_rxq))
        xdp_rxq_info_unreg(&priv->xdp_rxq);

    page_pool_destroy(priv->page_pool);
    priv->page_pool = NULL;
}

/* =========================================================================
 * ЭТАП 3: Data Plane (NAPI Poll и обработка вердиктов XDP)
 * ========================================================================= */

static int my_xdp_pass_skb(struct my_xdp_priv *priv, struct page *page,
                           u32 headroom, u32 len)
{
    struct sk_buff *skb;
    void *hard_start = page_address(page);

    skb = napi_build_skb(hard_start, PAGE_SIZE);
    if (!skb)
        return -ENOMEM;

    skb_reserve(skb, headroom);
    skb_put(skb, len);
    skb->protocol = eth_type_trans(skb, priv->dev);
    skb_mark_for_recycle(skb);
    napi_gro_receive(&priv->napi, skb);
    return 0;
}

static int my_xdp_poll(struct napi_struct *napi, int budget)
{
    struct my_xdp_priv *priv = container_of(napi, struct my_xdp_priv, napi);
    struct bpf_prog *xdp_prog;
    struct xdp_buff xdp;
    bool need_flush = false;
    int work_done = 0;

    rcu_read_lock();
    xdp_prog = rcu_dereference(priv->xdp_prog);
    xdp_init_buff(&xdp, PAGE_SIZE, &priv->xdp_rxq);

    while (work_done < budget) {
        struct my_xdp_desc *desc = ptr_ring_consume(&priv->rx_queue);
        struct page *page;
        u32 len, act;

        if (!desc)
            break;

        page = desc->page;
        len = desc->len;
        kfree(desc);

        priv->stats.rx_packets++;
        priv->stats.rx_bytes += len;

        /* Если XDP-программа не загружена — сразу отправляем в стек */
        if (!xdp_prog) {
            if (my_xdp_pass_skb(priv, page, XDP_PACKET_HEADROOM, len) < 0)
                page_pool_recycle_direct(priv->page_pool, page);
            work_done++;
            continue;
        }

        xdp_prepare_buff(&xdp, page_address(page), XDP_PACKET_HEADROOM, len, true);
        act = bpf_prog_run_xdp(xdp_prog, &xdp);

        switch (act) {
        case XDP_DROP:
            page_pool_recycle_direct(priv->page_pool, page);
            priv->stats.xdp_drop++;
            break;

        case XDP_ABORTED:
            trace_xdp_exception(priv->dev, xdp_prog, act);
            page_pool_recycle_direct(priv->page_pool, page);
            priv->stats.xdp_aborted++;
            break;

        case XDP_PASS: {
            u32 headroom = xdp.data - xdp.data_hard_start;
            u32 pkt_len = xdp.data_end - xdp.data;

            if (my_xdp_pass_skb(priv, page, headroom, pkt_len) < 0)
                page_pool_recycle_direct(priv->page_pool, page);
            priv->stats.xdp_pass++;
            break;
        }

        case XDP_REDIRECT:
            if (xdp_do_redirect(priv->dev, &xdp, xdp_prog) < 0) {
                trace_xdp_exception(priv->dev, xdp_prog, act);
                page_pool_recycle_direct(priv->page_pool, page);
                priv->stats.xdp_errors++;
            } else {
                need_flush = true;
                priv->stats.xdp_redirect++;
            }
            break;

        default:
            bpf_warn_invalid_xdp_action(priv->dev, xdp_prog, act);
            page_pool_recycle_direct(priv->page_pool, page);
            break;
        }

        work_done++;
    }

    if (need_flush)
        xdp_do_flush();

    rcu_read_unlock();

    if (work_done < budget) {
        if (napi_complete_done(napi, work_done)) {
            /* Если за время завершения пришли новые пакеты — перепланируем NAPI */
            if (!ptr_ring_empty(&priv->rx_queue))
                napi_schedule(napi);
        }
    }

    return work_done;
}

/* =========================================================================
 * Путь передачи (TX отправителя -> RX-кольцо получателя)
 * ========================================================================= */

static netdev_tx_t my_xdp_start_xmit(struct sk_buff *skb, struct net_device *dev)
{
    struct my_xdp_priv *priv = netdev_priv(dev);
    struct net_device *peer_dev = priv->peer;
    struct my_xdp_priv *peer_priv;
    struct my_xdp_desc *desc;
    struct page *page;
    u32 len = skb->len;

    if (!peer_dev || !(peer_dev->flags & IFF_UP))
        goto drop;

    peer_priv = netdev_priv(peer_dev);
    if (!peer_priv->page_pool)
        goto drop;

    if (len > MY_XDP_MAX_MTU + ETH_HLEN)
        goto drop;

    page = page_pool_dev_alloc_pages(peer_priv->page_pool);
    if (!page)
        goto drop;

    skb_copy_bits(skb, 0, page_address(page) + XDP_PACKET_HEADROOM, len);

    desc = kmalloc(sizeof(*desc), GFP_ATOMIC);
    if (!desc) {
        page_pool_put_full_page(peer_priv->page_pool, page, false);
        goto drop;
    }

    desc->page = page;
    desc->len = len;

    if (ptr_ring_produce(&peer_priv->rx_queue, desc) < 0) {
        kfree(desc);
        page_pool_put_full_page(peer_priv->page_pool, page, false);
        goto drop;
    }

    priv->stats.tx_packets++;
    priv->stats.tx_bytes += len;
    dev_kfree_skb(skb);

    /* Планируем NAPI на принимающем интерфейсе */
    napi_schedule(&peer_priv->napi);
    return NETDEV_TX_OK;

drop:
    priv->stats.xdp_errors++;
    dev_kfree_skb(skb);
    return NETDEV_TX_OK;
}

/* =========================================================================
 * ЭТАП 2: Control Plane (ndo_bpf, ndo_change_mtu, ndo_open / ndo_stop)
 * ========================================================================= */

static int my_xdp_setup_prog(struct net_device *dev, struct bpf_prog *prog,
                             struct netlink_ext_ack *extack)
{
    struct my_xdp_priv *priv = netdev_priv(dev);
    struct bpf_prog *old_prog;

    if (prog && dev->mtu > MY_XDP_MAX_MTU) {
        NL_SET_ERR_MSG_MOD(extack, "MTU too large for linear XDP");
        return -EINVAL;
    }

    old_prog = xchg(&priv->xdp_prog, prog);
    if (old_prog)
        bpf_prog_put(old_prog);

    return 0;
}

static int my_xdp_ndo_bpf(struct net_device *dev, struct netdev_bpf *bpf)
{
    switch (bpf->command) {
    case XDP_SETUP_PROG:
        return my_xdp_setup_prog(dev, bpf->prog, bpf->extack);
    default:
        return -EINVAL;
    }
}

static int my_xdp_change_mtu(struct net_device *dev, int new_mtu)
{
    struct my_xdp_priv *priv = netdev_priv(dev);

    if (READ_ONCE(priv->xdp_prog) && new_mtu > MY_XDP_MAX_MTU)
        return -EINVAL;

    WRITE_ONCE(dev->mtu, new_mtu);
    return 0;
}

static int my_xdp_open(struct net_device *dev)
{
    struct my_xdp_priv *priv = netdev_priv(dev);
    int err;

    err = ptr_ring_init(&priv->rx_queue, RX_RING_SIZE, GFP_KERNEL);
    if (err)
        return err;

    netif_napi_add(dev, &priv->napi, my_xdp_poll);

    err = my_xdp_create_rx_pool(priv);
    if (err) {
        netif_napi_del(&priv->napi);
        ptr_ring_cleanup(&priv->rx_queue, NULL);
        return err;
    }

    napi_enable(&priv->napi);
    netif_start_queue(dev);
    return 0;
}

static void my_xdp_drain_rx_queue(struct my_xdp_priv *priv)
{
    struct my_xdp_desc *desc;

    while ((desc = ptr_ring_consume(&priv->rx_queue)) != NULL) {
        page_pool_put_full_page(priv->page_pool, desc->page, false);
        kfree(desc);
    }
}

static int my_xdp_stop(struct net_device *dev)
{
    struct my_xdp_priv *priv = netdev_priv(dev);

    netif_stop_queue(dev);
    napi_disable(&priv->napi);

    my_xdp_drain_rx_queue(priv);
    ptr_ring_cleanup(&priv->rx_queue, NULL);

    my_xdp_destroy_rx_pool(priv);
    netif_napi_del(&priv->napi);

    return 0;
}

/* =========================================================================
 * Статистика ethtool -S
 * ========================================================================= */

static const char my_xdp_gstrings_stats[][ETH_GSTRING_LEN] = {
    "rx_packets",
    "rx_bytes",
    "tx_packets",
    "tx_bytes",
    "rx_xdp_drop",
    "rx_xdp_pass",
    "rx_xdp_redirect",
    "rx_xdp_aborted",
    "xdp_errors",
};

#define MY_XDP_STATS_LEN ARRAY_SIZE(my_xdp_gstrings_stats)

static void my_xdp_get_strings(struct net_device *dev, u32 stringset, u8 *data)
{
    if (stringset == ETH_SS_STATS)
        memcpy(data, my_xdp_gstrings_stats, sizeof(my_xdp_gstrings_stats));
}

static int my_xdp_get_sset_count(struct net_device *dev, int sset)
{
    return (sset == ETH_SS_STATS) ? MY_XDP_STATS_LEN : -EOPNOTSUPP;
}

static void my_xdp_get_ethtool_stats(struct net_device *dev,
                                     struct ethtool_stats *stats, u64 *data)
{
    struct my_xdp_priv *priv = netdev_priv(dev);

    data[0] = priv->stats.rx_packets;
    data[1] = priv->stats.rx_bytes;
    data[2] = priv->stats.tx_packets;
    data[3] = priv->stats.tx_bytes;
    data[4] = priv->stats.xdp_drop;
    data[5] = priv->stats.xdp_pass;
    data[6] = priv->stats.xdp_redirect;
    data[7] = priv->stats.xdp_aborted;
    data[8] = priv->stats.xdp_errors;
}

static const struct ethtool_ops my_xdp_ethtool_ops = {
    .get_strings       = my_xdp_get_strings,
    .get_sset_count    = my_xdp_get_sset_count,
    .get_ethtool_stats = my_xdp_get_ethtool_stats,
};

static const struct net_device_ops my_xdp_netdev_ops = {
    .ndo_open       = my_xdp_open,
    .ndo_stop       = my_xdp_stop,
    .ndo_start_xmit = my_xdp_start_xmit,
    .ndo_bpf        = my_xdp_ndo_bpf,
    .ndo_change_mtu = my_xdp_change_mtu,
};

/* =========================================================================
 * Инициализация и выгрузка модуля ядра
 * ========================================================================= */

static struct net_device *dev_xdp0;
static struct net_device *dev_xdp1;

static void my_xdp_setup_dev(struct net_device *dev)
{
    ether_setup(dev);
    dev->netdev_ops  = &my_xdp_netdev_ops;
    dev->ethtool_ops = &my_xdp_ethtool_ops;
    dev->min_mtu     = ETH_MIN_MTU;
    dev->max_mtu     = 9000;

    eth_hw_addr_random(dev);

    xdp_set_features_flag(dev, NETDEV_XDP_ACT_BASIC | NETDEV_XDP_ACT_REDIRECT);
}

static int __init my_xdp_init(void)
{
    struct my_xdp_priv *priv0, *priv1;
    int err;

    dev_xdp0 = alloc_netdev(sizeof(struct my_xdp_priv), "xdp0",
                            NET_NAME_ENUM, my_xdp_setup_dev);
    if (!dev_xdp0)
        return -ENOMEM;

    dev_xdp1 = alloc_netdev(sizeof(struct my_xdp_priv), "xdp1",
                            NET_NAME_ENUM, my_xdp_setup_dev);
    if (!dev_xdp1) {
        free_netdev(dev_xdp0);
        return -ENOMEM;
    }

    priv0 = netdev_priv(dev_xdp0);
    priv1 = netdev_priv(dev_xdp1);

    priv0->dev  = dev_xdp0;
    priv0->peer = dev_xdp1;
    priv1->dev  = dev_xdp1;
    priv1->peer = dev_xdp0;

    err = register_netdev(dev_xdp0);
    if (err)
        goto err_free;

    err = register_netdev(dev_xdp1);
    if (err)
        goto err_unreg0;

    pr_info("%s: loaded (xdp0 <-> xdp1)\n", DRV_NAME);
    return 0;

err_unreg0:
    unregister_netdev(dev_xdp0);
err_free:
    free_netdev(dev_xdp1);
    free_netdev(dev_xdp0);
    return err;
}

static void __exit my_xdp_exit(void)
{
    struct bpf_prog *prog;

    unregister_netdev(dev_xdp1);
    unregister_netdev(dev_xdp0);

    /* Освобождаем программы, если пользователь не снял их перед rmmod */
    prog = rtnl_dereference(((struct my_xdp_priv *)netdev_priv(dev_xdp0))->xdp_prog);
    if (prog)
        bpf_prog_put(prog);

    prog = rtnl_dereference(((struct my_xdp_priv *)netdev_priv(dev_xdp1))->xdp_prog);
    if (prog)
        bpf_prog_put(prog);

    free_netdev(dev_xdp1);
    free_netdev(dev_xdp0);
    pr_info("%s: unloaded\n", DRV_NAME);
}

module_init(my_xdp_init);
module_exit(my_xdp_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Linux Kernel Driver Course");
MODULE_DESCRIPTION("Educational Virtual NIC Driver with page_pool and Native XDP");