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
	{ 0x90ccff7c, "class_destroy" },
	{ 0x6bc3fbc0, "__unregister_chrdev" },
	{ 0x77358855, "iomem_resource" },
	{ 0x1035c7c2, "__release_region" },
	{ 0x3213f038, "mutex_unlock" },
	{ 0x92997ed8, "_printk" },
	{ 0x85bd1608, "__request_region" },
	{ 0xa41e23dc, "__register_chrdev" },
	{ 0xb44462ae, "class_create" },
	{ 0x581f8d89, "device_create" },
	{ 0x98378a1d, "cc_mkdec" },
	{ 0x4aa13d8b, "remap_pfn_range" },
	{ 0x4b05d981, "__pci_register_driver" },
	{ 0x463b3081, "pci_unregister_driver" },
	{ 0xbdfb6dbb, "__fentry__" },
	{ 0x5b8239ca, "__x86_return_thunk" },
	{ 0x4dfa8d4b, "mutex_lock" },
	{ 0x139690f7, "device_destroy" },
	{ 0x23f6bde7, "module_layout" },
};

MODULE_INFO(depends, "");

MODULE_ALIAS("pci:v000017CBd00001103sv*sd*bc*sc*i*");
