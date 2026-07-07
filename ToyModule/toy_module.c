#include <linux/module.h>   //provides kernel module infrastucture
#include <linux/kernel.h>   //gives acccess to kernel facilities
#include <linux/init.h>     // tells the kernel how to optimize the memory used by initialization and cleanup funciton
#include <linux/timer.h>    // provides kernel timer infrastructure

MODULE_LICENSE("GPL");    // GPL licensed (GNU General Public License)
MODULE_AUTHOR("Mohapurush");    //ownership metadata
MODULE_DESCRIPTION("The judge witnessed my toy module being the toy.");   //descriptive metadata

static struct timer_list toy_timer;    // creates a kernel timer object that will periodically execute a callback function like int in C

static void timer_callback(struct timer_list *timer)    // callback function executed whenever the timer expires for the loop
{
    printk(KERN_INFO "Know Thyself!\n");    // prints a message into the kernel log every time the timer fires

    mod_timer(&toy_timer, jiffies + msecs_to_jiffies(1200));    // rearms the timer to execute again after 3000 milliseconds (3 seconds)
}

static int __init toy_module_init(void)      //kernel executes the module (entry point)
{
    printk(KERN_INFO "The judge witnessed my toy being the toy\n");      //kernel log buffer- ring buffer in the RAM where Linux kernel stores its system messages

    timer_setup(&toy_timer, timer_callback, 0);    // initializes the timer object and registers the callback function

    mod_timer(&toy_timer, jiffies + msecs_to_jiffies(2000));    // starts the timer and schedules its first execution after 2 seconds

    return 0;    // tells the kernel that the module initialized successfully
}

static void __exit toy_module_exit(void)    // runs when i remove the module- stops timers, free memory, clean up resources
{
    timer_delete_sync(&toy_timer);// safely stops and removes the timer before unloading the module

    printk(KERN_INFO "The judge will keep witnessing and will never be free.\n");     //
}

module_init(toy_module_init);    // it tells linux when insmod happens
module_exit(toy_module_exit);    // it tells linux when rmmod happens