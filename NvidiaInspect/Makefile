obj-m := nvidia_inspect.o

KDIR := /lib/modules/$(shell uname -r)/build
PWD  := $(shell pwd)

all:
	$(MAKE) -C $(KDIR) M=$(PWD) modules

clean:
	$(MAKE) -C $(KDIR) M=$(PWD) clean

load: all
	sudo insmod nvidia_inspect.ko

load-write: all
	sudo insmod nvidia_inspect.ko allow_write=1

load-write-force: all
	sudo insmod nvidia_inspect.ko allow_write=1 force_write=1

unload:
	sudo rmmod nvidia_inspect

show:
	cat /proc/nvidia_inspect

log:
	sudo dmesg | tail -40