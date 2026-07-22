// SPDX-License-Identifier: GPL-2.0
/*
 * NVIDIA Explorer — read-only, provenance-tagged GPU inspector.
 * Path: Turing/Ampere, NVIDIA driver BOUND, CUDA/NVML feeder in userspace.
 *
 * CRASH-SAFETY INVARIANTS (enforced throughout):
 *   1. Config-space reads only. No ioremap, no readl/writel on GPU BARs.
 *   2. No pci_enable_device / pci_request_regions — the bound driver owns them.
 *   3. No writes to the device, ever.
 *   4. Every allocation has a matching cleanup on every error path.
 *   5. The /proc feed is write-only from userspace and length-checked.
 */
#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/pci.h>
#include <linux/proc_fs.h>
#include <linux/seq_file.h>
#include <linux/uaccess.h>
#include <linux/mutex.h>
#include <linux/string.h>

#include "nvidia_explorer.h"
#include "pci_helpers.h"
#include "report.h"

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Saif");
MODULE_DESCRIPTION("Read-only, provenance-tagged NVIDIA GPU inspector (config-space + CUDA/NVML)");
MODULE_VERSION("1.0");

/* ---- shared state ------------------------------------------------------ */
struct runtime_cache rt;
DEFINE_MUTEX(rt_lock);

const char *src_str(enum src s)
{
	switch (s) {
	case SRC_OBSERVED: return "OBSERVED ";
	case SRC_DATABASE: return "DATABASE ";
	case SRC_DRIVER:   return "DRIVER   ";
	default:           return "UNAVAIL  ";
	}
}

/* ---- feed parsing helpers (all bounded, no device interaction) --------- */
static void fg_int(const char *b, const char *k, int *o)
{
	const char *p = strstr(b, k);
	if (p) *o = (int)simple_strtol(p + strlen(k), NULL, 10);
}
static void fg_long(const char *b, const char *k, long *o)
{
	const char *p = strstr(b, k);
	if (p) *o = simple_strtol(p + strlen(k), NULL, 10);
}
static void fg_str(const char *b, const char *k, char *o, size_t n)
{
	const char *p = strstr(b, k);
	size_t i = 0;
	if (!p) return;
	p += strlen(k);
	while (*p && *p != ' ' && *p != '\n' && i < n - 1)
		o[i++] = *p++;
	o[i] = '\0';
}

static ssize_t feed_write(struct file *f, const char __user *ubuf,
			  size_t len, loff_t *off)
{
	char *kbuf;
	if (len == 0 || len >= FEED_MAX)          /* reject oversize/empty */
		return -EINVAL;
	kbuf = kzalloc(len + 1, GFP_KERNEL);       /* checked alloc */
	if (!kbuf)
		return -ENOMEM;
	if (copy_from_user(kbuf, ubuf, len)) {     /* safe user copy */
		kfree(kbuf);
		return -EFAULT;
	}
	kbuf[len] = '\0';

	mutex_lock(&rt_lock);
	fg_int (kbuf, "sm=",           &rt.sm);
	fg_int (kbuf, "busw=",         &rt.busw);
	fg_int (kbuf, "memclk_khz=",   &rt.memclk_khz);
	fg_int (kbuf, "l2_bytes=",     &rt.l2_bytes);
	fg_int (kbuf, "regs_sm=",      &rt.regs_sm);
	fg_long(kbuf, "shmem_sm=",     &rt.shmem_sm);
	fg_int (kbuf, "warp=",         &rt.warp);
	fg_int (kbuf, "ecc=",          &rt.ecc);
	fg_int (kbuf, "async_engines=",&rt.async_engines);
	fg_int (kbuf, "cc_major=",     &rt.cc_major);
	fg_int (kbuf, "cc_minor=",     &rt.cc_minor);
	fg_int (kbuf, "vram_mb=",      &rt.vram_mb);
	fg_int (kbuf, "cuda_cores=",   &rt.cuda_cores);
	fg_int (kbuf, "tensor_cores=", &rt.tensor_cores);
	fg_int (kbuf, "rt_cores=",     &rt.rt_cores);
	fg_int (kbuf, "bw_gbps=",      &rt.bw_gbps);
	fg_str (kbuf, "name=",         rt.name, sizeof(rt.name));
	fg_long(kbuf, "temp=",         &rt.temp_c);
	fg_long(kbuf, "power_mw=",     &rt.power_mw);
	fg_long(kbuf, "plimit_mw=",    &rt.plimit_mw);
	fg_long(kbuf, "core_mhz=",     &rt.core_mhz);
	fg_long(kbuf, "sm_mhz=",       &rt.sm_mhz);
	fg_long(kbuf, "mem_mhz=",      &rt.mem_mhz);
	fg_long(kbuf, "fan=",          &rt.fan_pct);
	fg_long(kbuf, "gpu_util=",     &rt.gpu_util);
	fg_long(kbuf, "mem_util=",     &rt.mem_util);
	fg_str (kbuf, "driver=",       rt.driver_ver, sizeof(rt.driver_ver));
	fg_str (kbuf, "vbios=",        rt.vbios, sizeof(rt.vbios));
	{ const char *p = strstr(kbuf, "throttle=");
	  if (p) kstrtoull(p + 9, 0, &rt.throttle); }
	rt.valid = true;
	mutex_unlock(&rt_lock);

	kfree(kbuf);
	return len;
}

/* small helper: DATABASE/DRIVER numeric, or UNAVAILABLE when unpopulated */
static void field_u32(struct seq_file *m, enum src s, const char *label,
		      long v, const char *unit)
{
	if (v)
		seq_printf(m, "  [%s] %-18s %ld %s\n", src_str(s), label, v, unit);
	else
		seq_printf(m, "  [%s] %-18s (not populated)\n",
			   src_str(SRC_UNAVAILABLE), label);
}

/* ===================================================================== */
/* OBSERVED sections — pure config-space, cannot affect the device        */
/* ===================================================================== */
void sec_identity(struct seq_file *m, struct pci_dev *p)
{
	seq_puts(m, "\nIdentity\n");
	seq_printf(m, "  [%s] vendor:device    %04x:%04x  rev %02x\n",
		   src_str(SRC_OBSERVED), p->vendor, p->device, p->revision);
	seq_printf(m, "  [%s] subsystem        %04x:%04x\n",
		   src_str(SRC_OBSERVED), p->subsystem_vendor, p->subsystem_device);
	seq_printf(m, "  [%s] class            %06x\n",
		   src_str(SRC_OBSERVED), p->class);
}

void sec_pci(struct seq_file *m, struct pci_dev *p)
{
	u16 cmd = 0, sts = 0;
	pci_read_config_word(p, PCI_COMMAND, &cmd);
	pci_read_config_word(p, PCI_STATUS,  &sts);
	seq_puts(m, "\nPCI\n");
	seq_printf(m, "  [%s] location         %s\n", src_str(SRC_OBSERVED), pci_name(p));
	seq_printf(m, "  [%s] command          %04x (%s%s%s)\n", src_str(SRC_OBSERVED), cmd,
		   cmd & PCI_COMMAND_MEMORY ? "mem " : "",
		   cmd & PCI_COMMAND_MASTER ? "bmdma " : "",
		   cmd & PCI_COMMAND_IO ? "io " : "");
	seq_printf(m, "  [%s] status           %04x\n", src_str(SRC_OBSERVED), sts);
	seq_printf(m, "  [%s] irq              %u\n", src_str(SRC_OBSERVED), p->irq);
}

void sec_bars(struct seq_file *m, struct pci_dev *p)
{
	int i;
	seq_puts(m, "\nBARs (metadata only — not mapped)\n");
	for (i = 0; i < PCI_STD_NUM_BARS; i++) {
		resource_size_t len = pci_resource_len(p, i);
		unsigned long fl;
		if (!len)
			continue;
		fl = pci_resource_flags(p, i);
		seq_printf(m, "  [%s] BAR%d  %pa  size %llu  %s%s\n",
			   src_str(SRC_OBSERVED), i, &p->resource[i].start,
			   (u64)len,
			   fl & IORESOURCE_MEM ? "MMIO " : "IO ",
			   fl & IORESOURCE_PREFETCH ? "prefetch" : "");
	}
}

void sec_caps(struct seq_file *m, struct pci_dev *p)
{
	u8 pos = 0; u16 epos;
	seq_puts(m, "\nCapabilities\n");
	pci_read_config_byte(p, PCI_CAPABILITY_LIST, &pos);
	while (pos) {
		u8 id = 0, next = 0;
		pci_read_config_byte(p, pos, &id);
		pci_read_config_byte(p, pos + 1, &next);
		seq_printf(m, "  [%s] @%02x  ", src_str(SRC_OBSERVED), pos);
		switch (id) {
		case PCI_CAP_ID_PM:   seq_puts(m, "Power Management\n"); break;
		case PCI_CAP_ID_MSI:  seq_puts(m, "MSI\n");              break;
		case PCI_CAP_ID_MSIX: seq_puts(m, "MSI-X\n");            break;
		case PCI_CAP_ID_EXP:  seq_puts(m, "PCI Express\n");      break;
		case PCI_CAP_ID_VNDR: seq_puts(m, "Vendor-Specific\n");  break;
		default: seq_printf(m, "cap %02x\n", id);                break;
		}
		if (next <= pos) break;   /* guard against malformed loops */
		pos = next;
	}
	epos = 0x100;
	while (epos) {
		u32 hdr = 0;
		pci_read_config_dword(p, epos, &hdr);
		if (!hdr || hdr == 0xffffffff)
			break;
		seq_printf(m, "  [%s] ext @%03x  id %04x\n",
			   src_str(SRC_OBSERVED), epos, hdr & 0xffff);
		epos = (hdr >> 20) & 0xffc;
	}
}

void sec_link(struct seq_file *m, struct pci_dev *p)
{
	u16 lnksta = 0, spd, wid;
	static const char * const g[] = { "", "2.5GT/s", "5GT/s", "8GT/s",
					  "16GT/s", "32GT/s" };
	seq_puts(m, "\nPCIe Link\n");
	if (pcie_capability_read_word(p, PCI_EXP_LNKSTA, &lnksta)) {
		seq_printf(m, "  [%s] no PCIe capability\n", src_str(SRC_UNAVAILABLE));
		return;
	}
	spd = lnksta & PCI_EXP_LNKSTA_CLS;
	wid = (lnksta & PCI_EXP_LNKSTA_NLW) >> PCI_EXP_LNKSTA_NLW_SHIFT;
	seq_printf(m, "  [%s] negotiated       %s  x%u\n", src_str(SRC_OBSERVED),
		   spd < ARRAY_SIZE(g) ? g[spd] : "?", wid);
}

/* ===================================================================== */
/* DRIVER sections — fed from userspace CUDA/NVML, per-die accurate       */
/* ===================================================================== */
static const char *arch_name(int maj, int min)
{
	int cc = maj * 10 + min;
	switch (cc) {
	case 61: case 62: return "Pascal";
	case 70: case 72: return "Volta";
	case 75:          return "Turing";
	case 80:          return "Ampere (GA100)";
	case 86: case 87: return "Ampere (GA10x)";
	case 89:          return "Ada Lovelace";
	case 90:          return "Hopper";
	default:          return "unknown";
	}
}

void sec_arch(struct seq_file *m)
{
	seq_puts(m, "\nArchitecture (Phase 6)\n");
	mutex_lock(&rt_lock);
	if (!rt.valid) {
		seq_printf(m, "  [%s] run ./nv_explorer_feed (driver must be bound)\n",
			   src_str(SRC_UNAVAILABLE));
		goto out;
	}
	seq_printf(m, "  [%s] name             %s\n", src_str(SRC_DRIVER), rt.name);
	seq_printf(m, "  [%s] compute cap      %d.%d (%s)\n", src_str(SRC_DRIVER),
		   rt.cc_major, rt.cc_minor, arch_name(rt.cc_major, rt.cc_minor));
	seq_printf(m, "  [%s] SM count         %d (enabled/floorswept)\n",
		   src_str(SRC_DRIVER), rt.sm);
	field_u32(m, SRC_DRIVER, "CUDA cores",   rt.cuda_cores, "");
	field_u32(m, SRC_DRIVER, "Tensor cores", rt.tensor_cores, "");
	seq_printf(m, "  [%s] RT cores         %d (cc-derived, not die-probed)\n",
		   rt.rt_cores ? SRC_DRIVER : SRC_UNAVAILABLE, rt.rt_cores);
	seq_printf(m, "  [%s] warp size        %d\n", src_str(SRC_DRIVER), rt.warp);
	seq_printf(m, "  [%s] regs / SM        %d\n", src_str(SRC_DRIVER), rt.regs_sm);
	seq_printf(m, "  [%s] shared mem / SM  %ld KB\n", src_str(SRC_DRIVER), rt.shmem_sm / 1024);
	seq_printf(m, "  [%s] L2 cache         %d KB\n", src_str(SRC_DRIVER), rt.l2_bytes / 1024);
	seq_printf(m, "  [%s] GPC / TPC        (not exposed by CUDA/NVML)\n",
		   src_str(SRC_UNAVAILABLE));
out:
	mutex_unlock(&rt_lock);
}

void sec_memory(struct seq_file *m)
{
	seq_puts(m, "\nMemory (Phase 7)\n");
	mutex_lock(&rt_lock);
	if (!rt.valid) { seq_printf(m, "  [%s] feeder off\n", src_str(SRC_UNAVAILABLE)); goto out; }
	seq_printf(m, "  [%s] VRAM             %d MB\n", src_str(SRC_DRIVER), rt.vram_mb);
	seq_printf(m, "  [%s] bus width        %d-bit\n", src_str(SRC_DRIVER), rt.busw);
	seq_printf(m, "  [%s] mem controllers  %d\n", src_str(SRC_DRIVER), rt.busw / 32);
	seq_printf(m, "  [%s] bandwidth        %d GB/s\n", src_str(SRC_DRIVER), rt.bw_gbps);
	seq_printf(m, "  [%s] mem clock        %d MHz (nominal)\n", src_str(SRC_DRIVER), rt.memclk_khz / 1000);
	seq_printf(m, "  [%s] ECC              %s\n", src_str(SRC_DRIVER),
		   rt.ecc ? "enabled" : "disabled/absent");
	seq_printf(m, "  [%s] mem type         (GDDR/HBM not in CUDA/NVML)\n",
		   src_str(SRC_UNAVAILABLE));
out:
	mutex_unlock(&rt_lock);
}

void sec_engines(struct seq_file *m)
{
	seq_puts(m, "\nEngines (Phase 8)\n");
	mutex_lock(&rt_lock);
	seq_printf(m, "  [%s] copy/async eng   %d\n",
		   rt.valid ? SRC_DRIVER : SRC_UNAVAILABLE,
		   rt.valid ? rt.async_engines : 0);
	seq_printf(m, "  [%s] NVENC / NVDEC    (Video Codec SDK matrix — static)\n",
		   src_str(SRC_UNAVAILABLE));
	mutex_unlock(&rt_lock);
}

void sec_runtime(struct seq_file *m)
{
	seq_puts(m, "\nRuntime (Phase 9)\n");
	mutex_lock(&rt_lock);
	if (!rt.valid) { seq_printf(m, "  [%s] feeder off\n", src_str(SRC_UNAVAILABLE)); goto out; }
	seq_printf(m, "  [%s] temperature      %ld C\n", src_str(SRC_DRIVER), rt.temp_c);
	seq_printf(m, "  [%s] power / limit    %ld.%03ld / %ld.%03ld W\n", src_str(SRC_DRIVER),
		   rt.power_mw/1000, rt.power_mw%1000, rt.plimit_mw/1000, rt.plimit_mw%1000);
	seq_printf(m, "  [%s] core / SM clock  %ld / %ld MHz\n", src_str(SRC_DRIVER),
		   rt.core_mhz, rt.sm_mhz);
	seq_printf(m, "  [%s] mem clock        %ld MHz\n", src_str(SRC_DRIVER), rt.mem_mhz);
	seq_printf(m, "  [%s] fan              %ld %%\n", src_str(SRC_DRIVER), rt.fan_pct);
	seq_printf(m, "  [%s] GPU / mem util   %ld / %ld %%\n", src_str(SRC_DRIVER),
		   rt.gpu_util, rt.mem_util);
	seq_printf(m, "  [%s] throttle         0x%llx %s\n", src_str(SRC_DRIVER),
		   rt.throttle, rt.throttle ? "(active)" : "(clear)");
	seq_printf(m, "  [%s] voltage          (not exposed by NVML on consumer)\n",
		   src_str(SRC_UNAVAILABLE));
out:
	mutex_unlock(&rt_lock);
}

void sec_driver(struct seq_file *m, struct pci_dev *p)
{
	seq_puts(m, "\nDriver / Firmware (Phase 10)\n");
	seq_printf(m, "  [%s] bound driver     %s\n", src_str(SRC_OBSERVED),
		   p->dev.driver ? p->dev.driver->name : "none");
	mutex_lock(&rt_lock);
	if (rt.valid && rt.driver_ver[0])
		seq_printf(m, "  [%s] driver version   %s\n", src_str(SRC_DRIVER), rt.driver_ver);
	if (rt.valid && rt.vbios[0])
		seq_printf(m, "  [%s] vbios            %s\n", src_str(SRC_DRIVER), rt.vbios);
	mutex_unlock(&rt_lock);
	seq_printf(m, "  [%s] GSP/PMU/RM        (inside running RM — not inspected)\n",
		   src_str(SRC_UNAVAILABLE));
}

/* ===================================================================== */
/* /proc report                                                           */
/* ===================================================================== */
static int report_show(struct seq_file *m, void *v)
{
	struct pci_dev *p = nvx_find_gpu();

	seq_puts(m, "====================================================\n");
	seq_puts(m, "NVIDIA Explorer  (config-space + CUDA/NVML, read-only)\n");
	seq_puts(m, "  OBSERVED=silicon config  DRIVER=CUDA/NVML  UNAVAIL=not reachable\n");
	seq_puts(m, "====================================================\n");

	if (!p) {
		seq_printf(m, "  [%s] no NVIDIA display device found\n",
			   src_str(SRC_UNAVAILABLE));
		return 0;
	}
	sec_identity(m, p);
	sec_pci(m, p);
	sec_bars(m, p);
	sec_caps(m, p);
	sec_link(m, p);
	sec_arch(m);
	sec_memory(m);
	sec_engines(m);
	sec_runtime(m);
	sec_driver(m, p);

	pci_dev_put(p);            /* release the refcount from nvx_find_gpu */
	return 0;
}

static int report_open(struct inode *i, struct file *f)
{
	return single_open(f, report_show, NULL);
}

static const struct proc_ops main_ops = {
	.proc_open    = report_open,
	.proc_read    = seq_read,
	.proc_lseek   = seq_lseek,
	.proc_release = single_release,
};
static const struct proc_ops feed_ops = {
	.proc_write   = feed_write,
	.proc_lseek   = noop_llseek,
};

static struct proc_dir_entry *pe_main, *pe_feed;

static int __init nvx_init(void)
{
	mutex_init(&rt_lock);
	pe_main = proc_create(PROC_MAIN, 0444, NULL, &main_ops);
	if (!pe_main)
		return -ENOMEM;                       /* nothing to unwind yet */
	pe_feed = proc_create(PROC_FEED, 0222, NULL, &feed_ops);
	if (!pe_feed) {
		proc_remove(pe_main);                 /* full unwind on failure */
		return -ENOMEM;
	}
	pr_info(DRV ": loaded. read /proc/%s ; feed /proc/%s\n", PROC_MAIN, PROC_FEED);
	return 0;
}

static void __exit nvx_exit(void)
{
	proc_remove(pe_feed);
	proc_remove(pe_main);
	pr_info(DRV ": unloaded\n");
}

module_init(nvx_init);
module_exit(nvx_exit);