# SPDX-License-Identifier: GPL-2.0
#
# Makefile for the KernelSnake kernel module.
#
# This drives Kbuild in the standard "external module" pattern: when
# invoked directly (make), it re-invokes itself inside the running
# kernel's build tree (KDIR) with M= pointing back here.
#
# NOTE ON THE INTERMEDIATE NAME:
# Kbuild's multi-file-module mechanism (FOO-objs := a.o b.o ...) links
# object files into a composite FOO.o/FOO.ko. That composite name may
# NOT match the basename of any of its own constituent source files,
# or the build produces a circular dependency (ld: input file is the
# same as the output file) - and our entry point is required to live
# in snake_module.c. So we build the composite under the intermediate
# name "kernelsnake" and rename the final artifact to snake_module.ko,
# which is the deliverable name required by the project spec.

obj-m += kernelsnake.o

# Multi-object module: link every kernel-side .c file into one .ko.
kernelsnake-objs := snake_module.o snake_game.o snake_timer.o snake_device.o snake_renderer.o

KDIR ?= /lib/modules/$(shell uname -r)/build
PWD  := $(shell pwd)

.PHONY: all clean install load unload

all:
	$(MAKE) -C $(KDIR) M=$(PWD) modules
	mv -f kernelsnake.ko snake_module.ko

clean:
	$(MAKE) -C $(KDIR) M=$(PWD) clean
	rm -f snake_module.ko

# Load the module into the running kernel (requires root).
load: all
	sudo insmod snake_module.ko

# Remove the module from the running kernel (requires root).
unload:
	sudo rmmod snake_module

# Convenience target: build + load in one step.
install: load
