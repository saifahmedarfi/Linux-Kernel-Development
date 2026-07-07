/* SPDX-License-Identifier: GPL-2.0 */
/*
 * snake_device.h - Character device front-end for KernelSnake.
 *
 * Owns registration of /dev/kernelsnake and the open/read/write/release
 * file_operations, using the classic register_chrdev() single-device
 * API. Contains no game rules itself: every operation is a thin
 * translation between user-space bytes and calls into snake_game.c /
 * snake_renderer.c.
 */

#ifndef _SNAKE_DEVICE_H
#define _SNAKE_DEVICE_H

#include <linux/fs.h>
#include <linux/device.h>

struct snake_game_state;

#define SNAKE_DEVICE_NAME "kernelsnake"
#define SNAKE_CLASS_NAME  "kernelsnake_class"

/*
 * struct snake_device - registration bookkeeping for the chardev.
 * @major:  major number returned by register_chrdev() (0 = dynamic alloc).
 * @class:  device class, used only so we can auto-create the /dev node.
 * @device: the /dev/kernelsnake device node itself.
 * @game:   back-pointer to the single global game state instance.
 */
struct snake_device {
	int major;
	struct class *class;
	struct device *device;
	struct snake_game_state *game;
};

/* Registers the chardev, creates the class and /dev node. Returns 0 or -errno. */
int snake_device_register(struct snake_device *dev, struct snake_game_state *game);

/* Tears down the /dev node, class, and chardev registration, in reverse order. */
void snake_device_unregister(struct snake_device *dev);

#endif /* _SNAKE_DEVICE_H */
