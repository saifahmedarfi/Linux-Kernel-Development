#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/init.h>

#include "gpu_detect.h"

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Mohapurush");
MODULE_DESCRIPTION("PCI GPU Detection Kernel Module");

static int __init gpu_module_init(void)
{
    printk(KERN_INFO "\n");
    printk(KERN_INFO "============================================================\n");
    printk(KERN_INFO "        GPU Detection Kernel Module Loaded\n");
    printk(KERN_INFO "============================================================\n");

    printk(KERN_INFO "\n");
    printk(KERN_INFO "********************* PHASE 1 *******************************\n");
    printk(KERN_INFO "Linux Kernel Module Initialization\n");
    printk(KERN_INFO "Module successfully inserted into the Linux Kernel.\n");
    printk(KERN_INFO "Beginning GPU Detection...\n");
    printk(KERN_INFO "*************************************************************\n");

    detect_gpu();

    printk(KERN_INFO "\n");
    printk(KERN_INFO "============================================================\n");
    printk(KERN_INFO "GPU Analysis Completed Successfully.\n");
    printk(KERN_INFO "============================================================\n");

    return 0;
}

static void __exit gpu_module_exit(void)
{
    printk(KERN_INFO "\n");
    printk(KERN_INFO "============================================================\n");
    printk(KERN_INFO "GPU Detection Module Removed\n");
    printk(KERN_INFO "Kernel Resources Released Successfully.\n");
    printk(KERN_INFO "============================================================\n");
}

module_init(gpu_module_init);
module_exit(gpu_module_exit);