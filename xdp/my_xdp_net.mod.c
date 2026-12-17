#include <linux/module.h>
#include <linux/export-internal.h>
#include <linux/compiler.h>

MODULE_INFO(name, KBUILD_MODNAME);

__visible struct module __this_module
__section(".gnu.linkonce.this_module") = {
	.name = KBUILD_MODNAME,
	.init = init_module,
#ifdef CONFIG_MODULE_UNLOAD
	.exit = cleanup_module,
#endif
	.arch = MODULE_ARCH_INIT,
};



static const struct modversion_info ____versions[]
__used __section("__versions") = {
	{ 0x5bfcd968, "napi_build_skb" },
	{ 0x912f0c13, "skb_put" },
	{ 0x4ec29fd7, "eth_type_trans" },
	{ 0x187f5733, "napi_gro_receive" },
	{ 0x31f2a14c, "__kvmalloc_node_noprof" },
	{ 0xfa7d9d06, "netif_napi_add_weight" },
	{ 0x6b2f1f4a, "page_pool_create" },
	{ 0x1e15a0bc, "__xdp_rxq_info_reg" },
	{ 0xbcd7073e, "xdp_rxq_info_reg_mem_model" },
	{ 0x7a902975, "napi_enable" },
	{ 0x5881617f, "xdp_rxq_info_unreg" },
	{ 0x2410dbcd, "page_pool_destroy" },
	{ 0x4166dc31, "__netif_napi_del" },
	{ 0x609f1c7e, "synchronize_net" },
	{ 0x7aa1756e, "kvfree" },
	{ 0xf0fdf6cb, "__stack_chk_fail" },
	{ 0xa092ec9c, "ether_setup" },
	{ 0x41ed3709, "get_random_bytes" },
	{ 0xa0e614be, "dev_addr_mod" },
	{ 0x5055d0a7, "xdp_set_features_flag" },
	{ 0x15ba50a6, "jiffies" },
	{ 0xa07d9de9, "napi_disable" },
	{ 0x37a0cba, "kfree" },
	{ 0xba8fbd64, "_raw_spin_lock" },
	{ 0xb5b54b34, "_raw_spin_unlock" },
	{ 0x1b8d3e32, "page_pool_put_unrefed_netmem" },
	{ 0xac1c89f5, "xdp_rxq_info_is_reg" },
	{ 0x8d522714, "__rcu_read_lock" },
	{ 0xf84bd6ee, "bpf_stats_enabled_key" },
	{ 0x3b814ca, "bpf_dispatcher_xdp_func" },
	{ 0x146cc88f, "bpf_master_redirect_enabled_key" },
	{ 0x2469810f, "__rcu_read_unlock" },
	{ 0x7e7d1a2e, "napi_complete_done" },
	{ 0x457380f9, "bpf_warn_invalid_xdp_action" },
	{ 0xe94986d6, "sched_clock" },
	{ 0x53569707, "this_cpu_off" },
	{ 0x79844034, "xdp_do_redirect" },
	{ 0x607c9eba, "__tracepoint_xdp_exception" },
	{ 0xb60b30cf, "pcpu_hot" },
	{ 0x5a5a2271, "__cpu_online_mask" },
	{ 0x8fa9d9e8, "__SCT__tp_func_xdp_exception" },
	{ 0x688e72e1, "__SCT__preempt_schedule_notrace" },
	{ 0x2117cc8d, "xdp_master_redirect" },
	{ 0xb9681621, "xdp_do_flush" },
	{ 0xb0b2fffc, "napi_schedule_prep" },
	{ 0xb4c2a6ea, "__napi_schedule" },
	{ 0xf4d60871, "page_pool_alloc_pages" },
	{ 0x360a9211, "skb_copy_bits" },
	{ 0xe2be176a, "kmalloc_caches" },
	{ 0x7e76cecb, "__kmalloc_cache_noprof" },
	{ 0xda2dc94c, "consume_skb" },
	{ 0xc003fcde, "__SCK__tp_func_xdp_exception" },
	{ 0xbdfb6dbb, "__fentry__" },
	{ 0x5b8239ca, "__x86_return_thunk" },
	{ 0xb5d6204a, "alloc_netdev_mqs" },
	{ 0x378b6c43, "free_netdev" },
	{ 0xa0af5bab, "register_netdev" },
	{ 0x799e727d, "unregister_netdev" },
	{ 0x92997ed8, "_printk" },
	{ 0xc32124d4, "bpf_prog_put" },
	{ 0xe6d2458e, "do_trace_netlink_extack" },
	{ 0x97651e6c, "vmemmap_base" },
	{ 0x7cd8d75e, "page_offset_base" },
	{ 0x23f6bde7, "module_layout" },
};

MODULE_INFO(depends, "");

