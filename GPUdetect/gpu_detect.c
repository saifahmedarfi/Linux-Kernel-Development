#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/pci.h>

#include "gpu_detect.h"

void detect_gpu(void)
{
    struct pci_dev *pdev = NULL;

    printk(KERN_INFO "\n");
    printk(KERN_INFO "********************* PHASE 2 *******************************\n");
    printk(KERN_INFO "PCI GPU Detection Started\n");
    printk(KERN_INFO "*************************************************************\n");

    while ((pdev = pci_get_class(PCI_CLASS_DISPLAY_VGA << 8, pdev)))
    {
        u16 command;
        u16 status;
        u8 revision;
        u32 bar0;

        printk(KERN_INFO "\n");
        printk(KERN_INFO "GPU Found!\n");
        printk(KERN_INFO "------------------------------------------------------------\n");

        printk(KERN_INFO "Vendor ID : 0x%04x\n", pdev->vendor);
        printk(KERN_INFO "Device ID : 0x%04x\n", pdev->device);

        switch (pdev->vendor)
        {
            case 0x10DE:
                printk(KERN_INFO "Vendor    : NVIDIA\n");
                break;

            case 0x1002:
                printk(KERN_INFO "Vendor    : AMD\n");
                break;

            case 0x8086:
                printk(KERN_INFO "Vendor    : Intel\n");
                break;

            default:
                printk(KERN_INFO "Vendor    : Unknown\n");
                break;
        }

        /*
         * ===================== PHASE 3 ==========================
         */

        printk(KERN_INFO "\n");
        printk(KERN_INFO "********************* PHASE 3 *******************************\n");
        printk(KERN_INFO "Reading PCI Configuration Space\n");
        printk(KERN_INFO "*************************************************************\n");

        pci_read_config_word(pdev, PCI_COMMAND, &command);
        pci_read_config_word(pdev, PCI_STATUS, &status);
        pci_read_config_byte(pdev, PCI_REVISION_ID, &revision);
        pci_read_config_dword(pdev, PCI_BASE_ADDRESS_0, &bar0);

        printk(KERN_INFO "PCI Command Register : 0x%04x\n", command);
        printk(KERN_INFO "PCI Status Register  : 0x%04x\n", status);
        printk(KERN_INFO "Revision ID          : 0x%02x\n", revision);
        printk(KERN_INFO "BAR0                 : 0x%08x\n", bar0);

        /*
         * ===================== PHASE 4 ==========================
         */

        printk(KERN_INFO "\n");
        printk(KERN_INFO "********************* PHASE 4 *******************************\n");
        printk(KERN_INFO "Decoding PCI Command Register Flags\n");
        printk(KERN_INFO "*************************************************************\n");

        printk(KERN_INFO "I/O Space               : %s",
               (command & PCI_COMMAND_IO) ?
               "ENABLED" : "DISABLED");

        printk(KERN_CONT "\n");

        printk(KERN_INFO "Memory Space            : %s",
               (command & PCI_COMMAND_MEMORY) ?
               "ENABLED" : "DISABLED");

        printk(KERN_CONT "\n");

        printk(KERN_INFO "Bus Master              : %s",
               (command & PCI_COMMAND_MASTER) ?
               "ENABLED" : "DISABLED");

        printk(KERN_CONT "\n");

        printk(KERN_INFO "Special Cycles          : %s",
               (command & PCI_COMMAND_SPECIAL) ?
               "ENABLED" : "DISABLED");

        printk(KERN_CONT "\n");

        printk(KERN_INFO "Memory Write Invalidate : %s",
               (command & PCI_COMMAND_INVALIDATE) ?
               "ENABLED" : "DISABLED");

        printk(KERN_CONT "\n");

        printk(KERN_INFO "VGA Palette Snoop       : %s",
               (command & PCI_COMMAND_VGA_PALETTE) ?
               "ENABLED" : "DISABLED");

        printk(KERN_CONT "\n");

        printk(KERN_INFO "Parity Error Response   : %s",
               (command & PCI_COMMAND_PARITY) ?
               "ENABLED" : "DISABLED");

        printk(KERN_CONT "\n");

        printk(KERN_INFO "SERR# Enable            : %s",
               (command & PCI_COMMAND_SERR) ?
               "ENABLED" : "DISABLED");

        printk(KERN_CONT "\n");

        printk(KERN_INFO "Fast Back-to-Back       : %s",
               (command & PCI_COMMAND_FAST_BACK) ?
               "ENABLED" : "DISABLED");

        printk(KERN_CONT "\n");

        printk(KERN_INFO "Interrupt Disable       : %s",
               (command & PCI_COMMAND_INTX_DISABLE) ?
               "ENABLED" : "DISABLED");

        printk(KERN_CONT "\n");

/*
 * ===================== COMPLETE SUMMARY ==========================
 */

printk(KERN_INFO "\n");
printk(KERN_INFO "********************* GPU SUMMARY ***************************\n");

printk(KERN_INFO "GPU Vendor             : ");

switch (pdev->vendor)
{
    case 0x10DE:
        printk(KERN_CONT "NVIDIA\n");
        break;

    case 0x1002:
        printk(KERN_CONT "AMD\n");
        break;

    case 0x8086:
        printk(KERN_CONT "Intel\n");
        break;

    default:
        printk(KERN_CONT "Unknown\n");
        break;
}

printk(KERN_INFO "Vendor ID              : 0x%04x\n", pdev->vendor);
printk(KERN_INFO "Device ID              : 0x%04x\n", pdev->device);

printk(KERN_INFO "\n");

printk(KERN_INFO "PCI Command Register   : 0x%04x\n", command);
printk(KERN_INFO "PCI Status Register    : 0x%04x\n", status);
printk(KERN_INFO "Revision ID            : 0x%02x\n", revision);
printk(KERN_INFO "BAR0                   : 0x%08x\n", bar0);

printk(KERN_INFO "\n");

printk(KERN_INFO "I/O Space              : %s\n",
       (command & PCI_COMMAND_IO) ? "ENABLED" : "DISABLED");

printk(KERN_INFO "Memory Space           : %s\n",
       (command & PCI_COMMAND_MEMORY) ? "ENABLED" : "DISABLED");

printk(KERN_INFO "Bus Master             : %s\n",
       (command & PCI_COMMAND_MASTER) ? "ENABLED" : "DISABLED");

printk(KERN_INFO "Special Cycles         : %s\n",
       (command & PCI_COMMAND_SPECIAL) ? "ENABLED" : "DISABLED");

printk(KERN_INFO "Memory Write Invalidate: %s\n",
       (command & PCI_COMMAND_INVALIDATE) ? "ENABLED" : "DISABLED");

printk(KERN_INFO "VGA Palette Snoop      : %s\n",
       (command & PCI_COMMAND_VGA_PALETTE) ? "ENABLED" : "DISABLED");

printk(KERN_INFO "Parity Error Response  : %s\n",
       (command & PCI_COMMAND_PARITY) ? "ENABLED" : "DISABLED");

printk(KERN_INFO "SERR# Enable           : %s\n",
       (command & PCI_COMMAND_SERR) ? "ENABLED" : "DISABLED");

printk(KERN_INFO "Fast Back-to-Back      : %s\n",
       (command & PCI_COMMAND_FAST_BACK) ? "ENABLED" : "DISABLED");

printk(KERN_INFO "Interrupt Disable      : %s\n",
       (command & PCI_COMMAND_INTX_DISABLE) ? "ENABLED" : "DISABLED");

printk(KERN_INFO "\n");

printk(KERN_INFO "GPU Status             : READY\n");
printk(KERN_INFO "*************************************************************\n");

    } 

printk(KERN_INFO "\n");
printk(KERN_INFO "============================================================\n");
printk(KERN_INFO "GPU Detection Completed Successfully.\n");
printk(KERN_INFO "============================================================\n");}