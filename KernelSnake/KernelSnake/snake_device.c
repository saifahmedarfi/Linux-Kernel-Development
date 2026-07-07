// SPDX-License-Identifier: GPL-2.0
/*
 * snake_device.c - /dev/kernelsnake character device.
 *
 * read()  -> snapshot of the board + score + status as ASCII text.
 * write() -> a direction command (UP/DOWN/LEFT/RIGHT or WASD).
 *
 * Every byte that crosses the user/kernel boundary goes through
 * copy_to_user()/copy_from_user(); we never dereference a user pointer
 * directly, and we never trust write() input length without clamping it.
 *
 * Registration uses register_chrdev(), the classic single-call API for
 * a driver that only ever exposes one minor number. class_create() /
 * device_create() are layered on top purely so /dev/kernelsnake appears
 * automatically instead of requiring a manual mknod.
 */

#include <linux/module.h>
#include <linux/fs.h>
#include <linux/device.h>
#include <linux/uaccess.h>
#include <linux/slab.h>
#include <linux/errno.h>
#include <linux/printk.h>

#include "snake_device.h"
#include "snake_game.h"
#include "snake_renderer.h"

/* Longest command we accept, plus room for a trailing newline/NUL. */
#define SNAKE_CMD_MAX_LEN 16

/*
 * We only ever register one instance of this driver, so a single
 * static back-pointer for open() to reach the owning snake_device is
 * simpler and clearer than threading extra state through cdev/inode
 * lookups for what is deliberately a singleton device.
 */
static struct snake_device *snake_dev_instance;

static int snake_open(struct inode *inode, struct file *file)
{
	file->private_data = snake_dev_instance;
	pr_debug("kernelsnake: device opened\n");
	return 0;
}

static int snake_release(struct inode *inode, struct file *file)
{
	pr_debug("kernelsnake: device closed\n");
	return 0;
}

/*
 * snake_read() - render the current board and copy it to user space.
 *
 * Every read() returns the *entire* current snapshot starting at
 * offset 0 of that read() call, matching the spec's "reading
 * /dev/kernelsnake must return the entire board". We track *ppos only
 * within a single read() invocation's transfer, and reset the logical
 * position on each fresh open()/read() cycle so repeated reads (as the
 * ncurses client does every tick) each get a full new frame rather
 * than behaving like a growing file.
 */
static ssize_t snake_read(struct file *file, char __user *ubuf, size_t count, loff_t *ppos)
{
	struct snake_device *dev = file->private_data;
	char *kbuf;
	ssize_t rendered;
	ssize_t ret;

	if (*ppos != 0)
		return 0; /* Signal EOF for a second read() within the same fd offset. */

	kbuf = kzalloc(SNAKE_RENDER_BUF_SIZE, GFP_KERNEL);
	if (!kbuf)
		return -ENOMEM;

	rendered = snake_game_render(dev->game, kbuf, SNAKE_RENDER_BUF_SIZE);
	if (rendered < 0) {
		ret = rendered;
		goto out_free;
	}

	if ((size_t)rendered > count) {
		/* Caller's buffer is smaller than one full frame; truncating
		 * would hand back a corrupt board, so fail loudly instead.
		 */
		ret = -EMSGSIZE;
		goto out_free;
	}

	if (copy_to_user(ubuf, kbuf, rendered)) {
		ret = -EFAULT;
		goto out_free;
	}

	*ppos += rendered;
	ret = rendered;

out_free:
	kfree(kbuf);
	return ret;
}

/*
 * snake_write() - accept a direction command from user space.
 *
 * We clamp @count defensively before touching it, copy into a
 * NUL-terminated kernel buffer, strip any trailing newline (so
 * `echo LEFT > /dev/kernelsnake` -- which appends '\n' -- works), and
 * hand the token to the game layer for validation.
 */
static ssize_t snake_write(struct file *file, const char __user *ubuf, size_t count, loff_t *ppos)
{
	struct snake_device *dev = file->private_data;
	char kbuf[SNAKE_CMD_MAX_LEN];
	size_t len = count;

	if (len == 0)
		return 0;
	if (len >= sizeof(kbuf))
		len = sizeof(kbuf) - 1;

	if (copy_from_user(kbuf, ubuf, len))
		return -EFAULT;

	kbuf[len] = '\0';

	while (len > 0 && (kbuf[len - 1] == '\n' || kbuf[len - 1] == '\r')) {
		kbuf[len - 1] = '\0';
		len--;
	}

	if (len == 0)
		return -EINVAL;

	if (!snake_game_set_direction(dev->game, kbuf)) {
		pr_warn("kernelsnake: rejected unknown command '%s'\n", kbuf);
		return -EINVAL;
	}

	/* Report the full original count consumed, per write() convention,
	 * even though we internally clamped/trimmed it.
	 */
	return count;
}

static const struct file_operations snake_fops = {
	.owner   = THIS_MODULE,
	.open    = snake_open,
	.release = snake_release,
	.read    = snake_read,
	.write   = snake_write,
	.llseek  = default_llseek,
};

int snake_device_register(struct snake_device *dev, struct snake_game_state *game)
{
	int ret;

	dev->game = game;
	snake_dev_instance = dev;

	/* major = 0 requests dynamic allocation, avoiding collisions with
	 * whatever major numbers happen to be taken on the target system.
	 */
	ret = register_chrdev(0, SNAKE_DEVICE_NAME, &snake_fops);
	if (ret < 0) {
		pr_err("kernelsnake: register_chrdev failed: %d\n", ret);
		return ret;
	}
	dev->major = ret;

	dev->class = class_create(SNAKE_CLASS_NAME);
	if (IS_ERR(dev->class)) {
		ret = PTR_ERR(dev->class);
		pr_err("kernelsnake: class_create failed: %d\n", ret);
		goto err_unregister_chrdev;
	}

	dev->device = device_create(dev->class, NULL, MKDEV(dev->major, 0),
				     NULL, SNAKE_DEVICE_NAME);
	if (IS_ERR(dev->device)) {
		ret = PTR_ERR(dev->device);
		pr_err("kernelsnake: device_create failed: %d\n", ret);
		goto err_class_destroy;
	}

	pr_info("kernelsnake: registered /dev/%s (major %d)\n", SNAKE_DEVICE_NAME, dev->major);
	return 0;

err_class_destroy:
	class_destroy(dev->class);
err_unregister_chrdev:
	unregister_chrdev(dev->major, SNAKE_DEVICE_NAME);
	return ret;
}

void snake_device_unregister(struct snake_device *dev)
{
	if (dev->device)
		device_destroy(dev->class, MKDEV(dev->major, 0));
	if (dev->class)
		class_destroy(dev->class);
	unregister_chrdev(dev->major, SNAKE_DEVICE_NAME);

	snake_dev_instance = NULL;
	pr_info("kernelsnake: unregistered /dev/%s\n", SNAKE_DEVICE_NAME);
}
