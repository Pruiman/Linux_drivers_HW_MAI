// SPDX-License-Identifier: GPL-2.0
/*
 * xdp_test_prog.c - Тестовая eBPF-программа для проверки драйвера my_xdp_net.ko
 *
 * Реализует сценарии для контрольных тестов Лабораторной работы №1:
 *  - Тест 2 (XDP_PASS + adjust_head): добавление кастомного 8-байтного
 *    заголовка перед Ethernet или модификация/пропуск ICMP (ping).
 *  - Тест 3 (XDP_DROP): фильтрация UDP-пакетов на порт 9999.
 *  - Тест 4 (XDP_REDIRECT): перенаправление UDP-пакетов на порт 8888
 *    в целевой интерфейс, указанный в карте devmap_tx.
 *
 * Сборка:
 *   clang -O2 -g -Wall -target bpf -c xdp_test_prog.c -o xdp_test_prog.o
 */

#include <linux/bpf.h>
#include <linux/if_ether.h>
#include <linux/ip.h>
#include <linux/udp.h>
#include <linux/in.h>
#include <bpf/bpf_helpers.h>
#include <bpf/bpf_endian.h>

#define DROP_UDP_PORT     9999
#define REDIRECT_UDP_PORT 8888
#define ADJUST_HEAD_PORT  7777

/*
 * Карта для Теста 4 (XDP_REDIRECT).
 * Ключ 0 хранит ifindex целевого интерфейса (например, dummy0).
 * Заполняется из user-space через bpftool:
 *   bpftool map update name devmap_tx key hex 00 00 00 00 value hex <ifindex_le32>
 */
struct {
	__uint(type, BPF_MAP_TYPE_DEVMAP);
	__uint(key_size, sizeof(__u32));
	__uint(value_size, sizeof(__u32));
	__uint(max_entries, 4);
} devmap_tx SEC(".maps");

/*
 * Вспомогательная секция 1: Базовый тест XDP_PASS (для проверки Теста 1 и 2)
 */
SEC("xdp_pass")
int xdp_prog_pass_only(struct xdp_md *ctx)
{
	return XDP_PASS;
}

/*
 * Основная секция: Комплексная проверка DROP, REDIRECT и ADJUST_HEAD + PASS
 */
SEC("xdp")
int xdp_prog_lab_test(struct xdp_md *ctx)
{
	void *data_end = (void *)(long)ctx->data_end;
	void *data     = (void *)(long)ctx->data;
	struct ethhdr *eth = data;

	/* 1. Проверка границ L2 (Ethernet) */
	if ((void *)(eth + 1) > data_end)
		return XDP_ABORTED;

	/* Пропускаем не-IPv4 трафик (ARP и т.д.) в стек ядра */
	if (eth->h_proto != bpf_htons(ETH_P_IP))
		return XDP_PASS;

	/* 2. Проверка границ L3 (IPv4) */
	struct iphdr *ip = (void *)(eth + 1);
	if ((void *)(ip + 1) > data_end)
		return XDP_ABORTED;

	/* Валидация длины IP-заголовка (IHL) */
	__u32 ip_hdr_len = ip->ihl * 4;
	if (ip_hdr_len < sizeof(*ip))
		return XDP_ABORTED;

	if ((void *)ip + ip_hdr_len > data_end)
		return XDP_ABORTED;

	/* ICMP (ping) пропускаем в стек без изменений */
	if (ip->protocol == IPPROTO_ICMP)
		return XDP_PASS;

	/* 3. Проверка границ L4 (UDP) */
	if (ip->protocol == IPPROTO_UDP) {
		struct udphdr *udp = (void *)ip + ip_hdr_len;
		if ((void *)(udp + 1) > data_end)
			return XDP_ABORTED;

		__u16 dport = bpf_ntohs(udp->dest);

		/* ТЕСТ 3: Проверка XDP_DROP на порт 9999 */
		if (dport == DROP_UDP_PORT)
			return XDP_DROP;

		/* ТЕСТ 4: Проверка XDP_REDIRECT на порт 8888 в devmap_tx[0] */
		if (dport == REDIRECT_UDP_PORT) {
			__u32 key = 0;
			return bpf_redirect_map(&devmap_tx, key, XDP_ABORTED);
		}

		/*
		 * ТЕСТ 2 (продвинутый): Проверка bpf_xdp_adjust_head + XDP_PASS.
		 * Для UDP-пакетов на порт 7777 сдвигаем начало кадра влево на 8 байт
		 * (используя XDP_PACKET_HEADROOM), копируем Ethernet-заголовок
		 * и записываем 8-байтную метку 0xDEADBEEFCAFEBABE между L2 и L3,
		 * после чего отдаем пакет в стек через XDP_PASS.
		 * В tcpdump должен быть виден кадр увеличенной на 8 байт длины!
		 */
		if (dport == ADJUST_HEAD_PORT) {
			struct ethhdr eth_cpy;
			__builtin_memcpy(&eth_cpy, eth, sizeof(eth_cpy));

			/* Расширяем пакет влево на 8 байт за счет headroom */
			if (bpf_xdp_adjust_head(ctx, -8) < 0)
				return XDP_ABORTED;

			/* После adjust_head все указатели инвалидированы — перечитываем! */
			data     = (void *)(long)ctx->data;
			data_end = (void *)(long)ctx->data_end;

			if (data + sizeof(eth_cpy) + 8 > data_end)
				return XDP_ABORTED;

			/* Восстанавливаем Ethernet-заголовок в новом начале кадра */
			__builtin_memcpy(data, &eth_cpy, sizeof(eth_cpy));

			/* Записываем 8-байтный маркер сразу после Ethernet */
			__u64 *tag = data + sizeof(eth_cpy);
			*tag = bpf_cpu_to_be64(0xDEADBEEFCAFEBABEULL);

			return XDP_PASS;
		}
	}

	return XDP_PASS;
}

char _license[] SEC("license") = "GPL";
