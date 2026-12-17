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
	{ 0x15ba50a6, "jiffies" },
	{ 0x8c03e031, "consume_skb" },
	{ 0x2d85dc50, "sysfs_remove_group" },
	{ 0xb92dfc14, "unregister_netdev" },
	{ 0x8d628756, "free_netdev" },
	{ 0xedc03953, "iounmap" },
	{ 0xe783e261, "sysfs_emit" },
	{ 0xde80cd09, "ioremap" },
	{ 0xb19b445, "ioread8" },
	{ 0x166063c7, "alloc_etherdev_mqs" },
	{ 0x17eb3724, "dev_addr_mod" },
	{ 0xd5b7c621, "register_netdev" },
	{ 0xe7cc3df0, "sysfs_create_group" },
	{ 0xf0fdf6cb, "__stack_chk_fail" },
	{ 0x1f7a02f0, "pci_unregister_driver" },
	{ 0xd425ad37, "__pci_register_driver" },
	{ 0xbdfb6dbb, "__fentry__" },
	{ 0x92997ed8, "_printk" },
	{ 0x5b8239ca, "__x86_return_thunk" },
	{ 0x7fe2a4c3, "module_layout" },
};

MODULE_INFO(depends, "");

MODULE_ALIAS("pci:v000017CBd00001103sv*sd*bc*sc*i*");
