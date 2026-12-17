#include <linux/module.h>
#include <linux/netdevice.h>
#include <linux/kernel.h>
#include <linux/etherdevice.h>

struct net_device* demo_nic;

int demo_nic_open(struct net_device *dev) {
  netif_start_queue(dev);
  pr_info("demo_nic open, MAC %pM\n", dev->dev_addr);
  return 0;
}

int demo_nic_release(struct net_device *dev) {
  pr_info("demo_nic release\n");
  netif_stop_queue(dev);
  return 0;
}

netdev_tx_t demo_nic_xmit(struct sk_buff *skb, struct net_device *dev) {
  pr_info("demo_nic xmit: packet received, len = %u\n", skb->len);

  dev->stats.tx_bytes += skb->len;
  dev->stats.tx_packets++;

  dev_kfree_skb(skb);
  return NETDEV_TX_OK;
}

const struct net_device_ops demo_nic_netdev_ops = {
     .ndo_open = demo_nic_open,
     .ndo_stop = demo_nic_release,
     .ndo_start_xmit = demo_nic_xmit,
};

int init_module(void) {
  int result;

  demo_nic = alloc_etherdev(0);
  if (!demo_nic)
    return -ENOMEM;
  demo_nic->netdev_ops = &demo_nic_netdev_ops;
  eth_hw_addr_random(demo_nic);
  if((result = register_netdev(demo_nic))) {
    pr_info("demo_nic: Error %d initalizing card ...", result);
    free_netdev(demo_nic);
    return result;
  }
  pr_info("demo_nic registered, MAC %pM\n", demo_nic->dev_addr);
  return 0;
}

void cleanup_module (void)
{
  pr_info("Cleaning Up the Module\n");
  unregister_netdev (demo_nic);
  free_netdev(demo_nic);
}

MODULE_LICENSE("GPL");
