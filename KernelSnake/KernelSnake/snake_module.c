// SPDX-License-Identifier: GPL-2.0
/*
 * snake_module.c - KernelSnake module entry point.
 *
 * This file owns exactly one thing: wiring the three subsystems
 * (game state, timer, character device) together in the right order
 * on load, and tearing them down in the reverse order on unload. All
 * three subsystems are singletons for this module - one game board,
 * one timer, one /dev node - which is why their storage is static
 * here rather than dynamically allocated.
 */

#include <linux/module.h>
#include <linux/init.h>
#include <linux/printk.h>

#include "snake_game.h"
#include "snake_timer.h"
#include "snake_device.h"

static struct snake_game_state g_game_state;
static struct snake_timer g_timer;
static struct snake_device g_device;

static int __init snake_module_init(void)
{
	int ret;

	pr_info("kernelsnake: loading module\n");

	/* Order matters: bring up game state first (so the device and
	 * timer both have valid state to point at), then the device
	 * (so user space can already open() even before the first tick
	 * fires), and finally the timer (which starts mutating state
	 * that read()/write() may already be touching - safe, because
	 * the mutex inside snake_game_state was initialized in step one).
	 */
	snake_game_init(&g_game_state);

	ret = snake_device_register(&g_device, &g_game_state);
	if (ret) {
		pr_err("kernelsnake: device registration failed: %d\n", ret);
		return ret;
	}

	snake_timer_start(&g_timer, &g_game_state);

	pr_info("kernelsnake: module loaded successfully\n");
	return 0;
}

static void __exit snake_module_exit(void)
{
	pr_info("kernelsnake: unloading module\n");

	/*
	 * Reverse order of init: stop the timer first (and block until
	 * any in-flight callback finishes) so nothing can touch
	 * g_game_state once the device - and therefore all user-space
	 * access paths - are torn down next.
	 */
	snake_timer_stop(&g_timer);
	snake_device_unregister(&g_device);

	pr_info("kernelsnake: module unloaded\n");
}

module_init(snake_module_init);
module_exit(snake_module_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("KernelSnake Project");
MODULE_DESCRIPTION("Terminal Snake game with game logic running in a Linux kernel module");
MODULE_VERSION("1.0");
