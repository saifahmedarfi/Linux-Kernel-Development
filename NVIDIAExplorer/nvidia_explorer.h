/* SPDX-License-Identifier: GPL-2.0
 * nvidia_explorer.h — shared types for the NVIDIA Explorer module.
 *
 * SAFETY MODEL (read this before editing):
 *   - The module reads PCI CONFIG SPACE only. Config-space reads go through the
 *     PCI subsystem and cannot hang or corrupt the device.
 *   - The module NEVER maps GPU BARs, NEVER does MMIO, NEVER writes to the GPU,
 *     and NEVER calls pci_enable_device()/pci_request_regions() on a device the
 *     NVIDIA driver already owns. This is what keeps it crash-safe on a live,
 *     driver-bound card.
 *   - All architectural + telemetry data arrives from userspace (CUDA/NVML) via
 *     a write-only /proc channel. A bad query there fails in userspace, not here.
 */
#ifndef NVIDIA_EXPLORER_H
#define NVIDIA_EXPLORER_H

#include <linux/types.h>
#include <linux/mutex.h>

#define DRV        "nvidia_explorer"
#define NV_VENDOR  0x10de
#define PROC_MAIN  "nvidia_explorer"
#define PROC_FEED  "nvidia_explorer_feed"
#define FEED_MAX   1024

/* Provenance tag for every reported field — the project's core idea. */
enum src { SRC_OBSERVED, SRC_DATABASE, SRC_DRIVER, SRC_UNAVAILABLE };
const char *src_str(enum src s);

/* Data pushed in by the userspace feeder. Everything here is SRC_DRIVER:
 * queried from the bound NVIDIA stack, per-die accurate, not read from silicon. */
struct runtime_cache {
	bool valid;
	/* structural (CUDA cudaDeviceProp — reflects floorsweeping) */
	int  sm, busw, memclk_khz, l2_bytes, regs_sm, warp, ecc, async_engines;
	long shmem_sm;
	int  cc_major, cc_minor, vram_mb;
	int  cuda_cores, tensor_cores, rt_cores, bw_gbps;
	char name[64];
	/* live telemetry (NVML) */
	long temp_c, power_mw, plimit_mw, core_mhz, sm_mhz, mem_mhz;
	long fan_pct, gpu_util, mem_util;
	unsigned long long throttle;
	char driver_ver[48], vbios[48];
};

extern struct runtime_cache rt;
extern struct mutex rt_lock;

#endif /* NVIDIA_EXPLORER_H */