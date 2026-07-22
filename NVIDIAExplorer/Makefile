# NVIDIA Explorer — kernel module build.
# Single-file module: obj-m alone is enough; Kbuild finds nvidia_explorer.c
# automatically and compiles the flat-layout headers beside it. Do NOT add a
# nvidia_explorer-y line — that is only for multi-file modules and pointing it
# at a subdirectory is what broke the earlier build.

obj-m := nvidia_explorer.o

KDIR ?= /lib/modules/$(shell uname -r)/build
PWD  := $(shell pwd)

.PHONY: module clean help

# Default target builds the module.
module:
	$(MAKE) -C $(KDIR) M=$(PWD) modules

# Remove all build artifacts (.ko, .o, .mod, .cmd, Module.symvers, etc.)
clean:
	$(MAKE) -C $(KDIR) M=$(PWD) clean

help:
	@echo "make module   - build nvidia_explorer.ko"
	@echo "make clean     - remove build artifacts"