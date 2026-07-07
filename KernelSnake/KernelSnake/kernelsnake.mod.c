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
	{ 0xcb8b6ec6, "kfree" },
	{ 0x2352b148, "timer_delete_sync" },
	{ 0xd272d446, "__fentry__" },
	{ 0xd272d446, "dump_stack" },
	{ 0xe8213e80, "_printk" },
	{ 0x5629a063, "strncasecmp" },
	{ 0xbd03ed67, "__ref_stack_chk_guard" },
	{ 0xd272d446, "__stack_chk_fail" },
	{ 0xf64ac983, "__copy_overflow" },
	{ 0x90a48d82, "__ubsan_handle_out_of_bounds" },
	{ 0x32feeafc, "mod_timer" },
	{ 0x4b1d1105, "device_create" },
	{ 0x27c34b45, "class_create" },
	{ 0xbd03ed67, "random_kmalloc_seed" },
	{ 0x9aa6980d, "mutex_lock" },
	{ 0x0d844e2d, "default_llseek" },
	{ 0xd272d446, "__x86_return_thunk" },
	{ 0x092a35a2, "_copy_to_user" },
	{ 0x058c185a, "jiffies" },
	{ 0x9aa6980d, "mutex_unlock" },
	{ 0x01cc6b27, "__register_chrdev" },
	{ 0x04b38a18, "device_destroy" },
	{ 0x30eb81ed, "__dynamic_pr_debug" },
	{ 0x7a5d3ece, "__kmalloc_cache_noprof" },
	{ 0x5cb46e6d, "validate_usercopy_range" },
	{ 0x02f9bbf0, "timer_init_key" },
	{ 0xe4de56b4, "__ubsan_handle_load_invalid_value" },
	{ 0x5f878bdd, "kmalloc_caches" },
	{ 0x9aa6980d, "mutex_init_generic" },
	{ 0x52b15b3b, "__unregister_chrdev" },
	{ 0xa61fd7aa, "__check_object_size" },
	{ 0x092a35a2, "_copy_from_user" },
	{ 0x67b6092a, "class_destroy" },
	{ 0x40a621c5, "scnprintf" },
	{ 0xb0c84d61, "module_layout" },
};

static const u32 ____version_ext_crcs[]
__used __section("__version_ext_crcs") = {
	0xcb8b6ec6,
	0x2352b148,
	0xd272d446,
	0xd272d446,
	0xe8213e80,
	0x5629a063,
	0xbd03ed67,
	0xd272d446,
	0xf64ac983,
	0x90a48d82,
	0x32feeafc,
	0x4b1d1105,
	0x27c34b45,
	0xbd03ed67,
	0x9aa6980d,
	0x0d844e2d,
	0xd272d446,
	0x092a35a2,
	0x058c185a,
	0x9aa6980d,
	0x01cc6b27,
	0x04b38a18,
	0x30eb81ed,
	0x7a5d3ece,
	0x5cb46e6d,
	0x02f9bbf0,
	0xe4de56b4,
	0x5f878bdd,
	0x9aa6980d,
	0x52b15b3b,
	0xa61fd7aa,
	0x092a35a2,
	0x67b6092a,
	0x40a621c5,
	0xb0c84d61,
};
static const char ____version_ext_names[]
__used __section("__version_ext_names") =
	"kfree\0"
	"timer_delete_sync\0"
	"__fentry__\0"
	"dump_stack\0"
	"_printk\0"
	"strncasecmp\0"
	"__ref_stack_chk_guard\0"
	"__stack_chk_fail\0"
	"__copy_overflow\0"
	"__ubsan_handle_out_of_bounds\0"
	"mod_timer\0"
	"device_create\0"
	"class_create\0"
	"random_kmalloc_seed\0"
	"mutex_lock\0"
	"default_llseek\0"
	"__x86_return_thunk\0"
	"_copy_to_user\0"
	"jiffies\0"
	"mutex_unlock\0"
	"__register_chrdev\0"
	"device_destroy\0"
	"__dynamic_pr_debug\0"
	"__kmalloc_cache_noprof\0"
	"validate_usercopy_range\0"
	"timer_init_key\0"
	"__ubsan_handle_load_invalid_value\0"
	"kmalloc_caches\0"
	"mutex_init_generic\0"
	"__unregister_chrdev\0"
	"__check_object_size\0"
	"_copy_from_user\0"
	"class_destroy\0"
	"scnprintf\0"
	"module_layout\0"
;

MODULE_INFO(depends, "");


MODULE_INFO(srcversion, "F515B1D1F7C85BA151970AC");
