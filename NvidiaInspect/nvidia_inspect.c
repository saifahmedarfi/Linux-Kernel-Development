
#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/pci.h>
#include <linux/pci_regs.h>
#include <linux/proc_fs.h>
#include <linux/seq_file.h>

#ifndef PCI_VENDOR_ID_NVIDIA
#define PCI_VENDOR_ID_NVIDIA 0x10de
#endif

#define PROC_NAME "nvidia_inspect"

MODULE_LICENSE("GPL");
MODULE_AUTHOR("galib");
MODULE_DESCRIPTION("Read-only NVIDIA PCI inspector + gated controlled write");
MODULE_VERSION("0.2");

static bool allow_write;
module_param(allow_write, bool, 0444);
MODULE_PARM_DESC(allow_write, "Perform the read/modify/write/verify/restore demo");

static bool force_write;
module_param(force_write, bool, 0444);
MODULE_PARM_DESC(force_write, "Permit the write demo even if a driver owns the device (DANGEROUS)");

static struct pci_dev *g_nv;   /* holds a counted ref for the module lifetime */

/* Result of the one-shot write demonstration, surfaced in /proc. */
static struct {
	bool attempted;
	bool refused;
	const char *refuse_reason;
	bool verified;
	bool restored;
	u16 original;
	u16 modified;
	u16 readback;
	u16 final;
} wr;

/* ---- live reporters: all take a seq_file, all read-only ----------------- */

static void report_ids(struct seq_file *m, struct pci_dev *pdev)
{
	u16 subvendor = 0, subdevice = 0;

	pci_read_config_word(pdev, PCI_SUBSYSTEM_VENDOR_ID, &subvendor);
	pci_read_config_word(pdev, PCI_SUBSYSTEM_ID, &subdevice);

	seq_puts(m, "--- Identity ---\n");
	seq_printf(m, "  Location            : %04x:%02x:%02x.%d\n",
		   pci_domain_nr(pdev->bus), pdev->bus->number,
		   PCI_SLOT(pdev->devfn), PCI_FUNC(pdev->devfn));
	seq_printf(m, "  Vendor:Device       : %04x:%04x\n", pdev->vendor, pdev->device);
	seq_printf(m, "  Subsystem           : %04x:%04x\n", subvendor, subdevice);
	seq_printf(m, "  Revision            : 0x%02x\n", pdev->revision);
	seq_printf(m, "  Class               : 0x%06x\n", pdev->class);
	seq_printf(m, "  IRQ                 : %d\n", pdev->irq);
	seq_printf(m, "  Bound driver        : %s\n",
		   pdev->driver ? pdev->driver->name : "(none)");
}

static void report_command_status(struct seq_file *m, struct pci_dev *pdev)
{
	u16 cmd = 0, status = 0;

	pci_read_config_word(pdev, PCI_COMMAND, &cmd);
	pci_read_config_word(pdev, PCI_STATUS, &status);

	seq_printf(m, "--- Command (0x%04x) ---\n", cmd);
	seq_printf(m, "  I/O Space           : %s\n", cmd & PCI_COMMAND_IO           ? "on" : "off");
	seq_printf(m, "  Memory Space        : %s\n", cmd & PCI_COMMAND_MEMORY       ? "on" : "off");
	seq_printf(m, "  Bus Master          : %s\n", cmd & PCI_COMMAND_MASTER       ? "on" : "off");
	seq_printf(m, "  INTx Disable        : %s\n", cmd & PCI_COMMAND_INTX_DISABLE ? "on" : "off");

	seq_printf(m, "--- Status (0x%04x) ---\n", status);
	seq_printf(m, "  Interrupt Status    : %s\n", status & PCI_STATUS_INTERRUPT ? "asserted" : "clear");
	seq_printf(m, "  Capabilities List   : %s\n", status & PCI_STATUS_CAP_LIST  ? "yes" : "no");
	seq_printf(m, "  66MHz Capable       : %s\n", status & PCI_STATUS_66MHZ     ? "yes" : "no");
}

static void report_bars(struct seq_file *m, struct pci_dev *pdev)
{
	int i;

	seq_puts(m, "--- BARs ---\n");
	for (i = 0; i < PCI_STD_NUM_BARS; i++) {
		resource_size_t start = pci_resource_start(pdev, i);
		resource_size_t len   = pci_resource_len(pdev, i);
		unsigned long   flags = pci_resource_flags(pdev, i);

		if (!len)
			continue;

		seq_printf(m, "  BAR%d: 0x%016llx  size=%llu KiB  [%s%s%s]\n",
			   i,
			   (unsigned long long)start,
			   (unsigned long long)len >> 10,
			   flags & IORESOURCE_MEM      ? "mem "      : "",
			   flags & IORESOURCE_IO       ? "io "       : "",
			   flags & IORESOURCE_PREFETCH ? "prefetch " : "");
	}
}

static const char *cap_name(u8 id)
{
	switch (id) {
	case PCI_CAP_ID_PM:   return "Power Management";
	case PCI_CAP_ID_MSI:  return "MSI";
	case PCI_CAP_ID_MSIX: return "MSI-X";
	case PCI_CAP_ID_EXP:  return "PCI Express";
	case PCI_CAP_ID_VNDR: return "Vendor-specific";
	case PCI_CAP_ID_AGP:  return "AGP";
	default:              return "other";
	}
}

static void report_capabilities(struct seq_file *m, struct pci_dev *pdev)
{
	u16 status = 0;
	u8 pos = 0;

	pci_read_config_word(pdev, PCI_STATUS, &status);
	if (!(status & PCI_STATUS_CAP_LIST)) {
		seq_puts(m, "--- Capabilities: none ---\n");
		return;
	}

	seq_puts(m, "--- Capabilities ---\n");

	/* Walk the linked list by hand: cap-list byte points to the first node;
	 * each node's byte+1 is the offset of the next. Mask low 2 bits (reserved).
	 */
	pci_read_config_byte(pdev, PCI_CAPABILITY_LIST, &pos);
	pos &= ~3;
	while (pos) {
		u8 id = 0, next = 0;

		pci_read_config_byte(pdev, pos,     &id);
		pci_read_config_byte(pdev, pos + 1, &next);
		if (id == 0xff)
			break;
		seq_printf(m, "  [0x%02x] id=0x%02x  %s\n", pos, id, cap_name(id));
		pos = next & ~3;
	}
}

static void report_pcie_link(struct seq_file *m, struct pci_dev *pdev)
{
	u16 linksta = 0;
	int width;
	const char *speed;

	if (!pci_is_pcie(pdev)) {
		seq_puts(m, "--- PCIe Link: device is not PCIe ---\n");
		return;
	}

	pcie_capability_read_word(pdev, PCI_EXP_LNKSTA, &linksta);
	width = (linksta & PCI_EXP_LNKSTA_NLW) >> PCI_EXP_LNKSTA_NLW_SHIFT;

	switch (linksta & PCI_EXP_LNKSTA_CLS) {
	case PCI_EXP_LNKSTA_CLS_2_5GB:  speed = "2.5 GT/s (Gen1)"; break;
	case PCI_EXP_LNKSTA_CLS_5_0GB:  speed = "5.0 GT/s (Gen2)"; break;
	case PCI_EXP_LNKSTA_CLS_8_0GB:  speed = "8.0 GT/s (Gen3)"; break;
	case PCI_EXP_LNKSTA_CLS_16_0GB: speed = "16 GT/s (Gen4)";  break;
	default:                        speed = "unknown";         break;
	}

	seq_puts(m, "--- PCIe Link ---\n");
	seq_printf(m, "  Negotiated width    : x%d\n", width);
	seq_printf(m, "  Negotiated speed    : %s\n", speed);
}

static void report_write_demo(struct seq_file *m)
{
	seq_puts(m, "--- Controlled Write Demo ---\n");

	if (!wr.attempted) {
		seq_puts(m, "  Not attempted (allow_write=0)\n");
		return;
	}
	if (wr.refused) {
		seq_printf(m, "  REFUSED: %s\n", wr.refuse_reason);
		return;
	}

	seq_printf(m, "  Original command    : 0x%04x\n", wr.original);
	seq_printf(m, "  Modified (wrote)    : 0x%04x\n", wr.modified);
	seq_printf(m, "  Read back           : 0x%04x  (%s)\n",
		   wr.readback, wr.verified ? "verified" : "MISMATCH");
	seq_printf(m, "  Restored to         : 0x%04x  (%s)\n",
		   wr.final, wr.restored ? "ok" : "RESTORE FAILED");
}

/* ---- write demonstration (one-shot, at load) ---------------------------- */

static void do_write_demo(struct pci_dev *pdev)
{
	u16 original, modified, readback, final;

	wr.attempted = true;

	if (pdev->driver && !force_write) {
		wr.refused = true;
		wr.refuse_reason =
			"device is bound to a driver; pass force_write=1 to override (unsafe)";
		pr_warn("nvidia_inspect: write demo refused — device bound to %s\n",
			pdev->driver->name);
		return;
	}

	pci_read_config_word(pdev, PCI_COMMAND, &original);
	modified = original | PCI_COMMAND_MASTER;

	/* read -> modify -> write */
	pci_write_config_word(pdev, PCI_COMMAND, modified);

	/* verify */
	pci_read_config_word(pdev, PCI_COMMAND, &readback);
	wr.verified = ((readback & PCI_COMMAND_MASTER) != 0);

	/* restore original word — leave no persistent change */
	pci_write_config_word(pdev, PCI_COMMAND, original);
	pci_read_config_word(pdev, PCI_COMMAND, &final);
	wr.restored = (final == original);

	wr.original = original;
	wr.modified = modified;
	wr.readback = readback;
	wr.final    = final;

	pr_info("nvidia_inspect: write demo  0x%04x -> 0x%04x (rb 0x%04x) -> 0x%04x\n",
		original, modified, readback, final);
}

/* ---- /proc plumbing ----------------------------------------------------- */

static int nvidia_inspect_show(struct seq_file *m, void *v)
{
	if (!g_nv) {
		seq_puts(m, "no NVIDIA display device\n");
		return 0;
	}
	report_ids(m, g_nv);
	report_command_status(m, g_nv);
	report_bars(m, g_nv);
	report_capabilities(m, g_nv);
	report_pcie_link(m, g_nv);
	report_write_demo(m);
	return 0;
}

static int nvidia_inspect_open(struct inode *inode, struct file *file)
{
	return single_open(file, nvidia_inspect_show, NULL);
}

/* proc_ops, not file_operations — the /proc interface split in kernel 5.6. */
static const struct proc_ops nvidia_inspect_pops = {
	.proc_open    = nvidia_inspect_open,
	.proc_read    = seq_read,
	.proc_lseek   = seq_lseek,
	.proc_release = single_release,
};

/* ---- lifecycle ---------------------------------------------------------- */

static int __init nvidia_inspect_init(void)
{
	struct pci_dev *pdev = NULL;


	//
	while ((pdev = pci_get_device(PCI_VENDOR_ID_NVIDIA, PCI_ANY_ID, pdev))) {
		if ((pdev->class >> 16) == PCI_BASE_CLASS_DISPLAY) {
			g_nv = pdev;   /* keep this ref; don't put it inside the loop */
			break;
		}
	}

	if (!g_nv) {
		pr_warn("nvidia_inspect: no NVIDIA display device found\n");
		return -ENODEV;
	}

	if (allow_write)
		do_write_demo(g_nv);

	if (!proc_create(PROC_NAME, 0444, NULL, &nvidia_inspect_pops)) {
		pci_dev_put(g_nv);
		g_nv = NULL;
		return -ENOMEM;
	}

	pr_info("nvidia_inspect: loaded — read /proc/%s\n", PROC_NAME);
	return 0;
}

static void __exit nvidia_inspect_exit(void)
{
	remove_proc_entry(PROC_NAME, NULL);
	if (g_nv)
		pci_dev_put(g_nv);   /* release the ref pci_get_device took */
	pr_info("nvidia_inspect: unloaded\n");
}

module_init(nvidia_inspect_init);
module_exit(nvidia_inspect_exit);