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
	{ 0xd9a5ea54, "__init_waitqueue_head" },
	{ 0xe3ec2f2b, "alloc_chrdev_region" },
	{ 0xc10c8e50, "cdev_init" },
	{ 0x9b2295a, "cdev_add" },
	{ 0xe419a717, "class_create" },
	{ 0x419a12a8, "device_create" },
	{ 0x5b8239ca, "__x86_return_thunk" },
	{ 0x4dfa8d4b, "mutex_lock" },
	{ 0x3213f038, "mutex_unlock" },
	{ 0xf9a482f9, "msleep" },
	{ 0xe2964344, "__wake_up" },
	{ 0xb3f7646e, "kthread_should_stop" },
	{ 0xe2c17b5d, "__SCT__might_resched" },
	{ 0xb2fd5ceb, "__put_user_4" },
	{ 0xfe487975, "init_wait_entry" },
	{ 0x1000e51, "schedule" },
	{ 0x8c26d495, "prepare_to_wait_event" },
	{ 0x92540fbf, "finish_wait" },
	{ 0xf0fdf6cb, "__stack_chk_fail" },
	{ 0x19bf4bd1, "kthread_stop" },
	{ 0x6c0079f2, "__put_task_struct" },
	{ 0x296695f, "refcount_warn_saturate" },
	{ 0x40d8423b, "kthread_create_on_node" },
	{ 0xbd9e94d3, "wake_up_process" },
	{ 0x8bed1545, "device_destroy" },
	{ 0x67f67c7b, "class_destroy" },
	{ 0x73e94683, "cdev_del" },
	{ 0x6091b333, "unregister_chrdev_region" },
	{ 0xbdfb6dbb, "__fentry__" },
	{ 0xcefb0c9f, "__mutex_init" },
	{ 0x7fe2a4c3, "module_layout" },
};

MODULE_INFO(depends, "");

