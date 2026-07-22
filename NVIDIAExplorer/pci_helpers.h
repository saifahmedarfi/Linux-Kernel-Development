/* SPDX-License-Identifier: GPL-2.0
 * pci_helpers.h — safe, read-only PCI config-space accessors.
 * Every read is bounds-checked by the PCI core; none can affect device state.
 */
#ifndef NVX_PCI_HELPERS_H
#define NVX_PCI_HELPERS_H

#include <linux/pci.h>

/* Locate the first NVIDIA display/3D device. Caller MUST pci_dev_put().
 * Uses pci_get_device (takes a refcount) — does NOT enable or claim the device. */
static inline struct pci_dev *nvx_find_gpu(void)
{
	struct pci_dev *p = NULL;
	while ((p = pci_get_device(NV_VENDOR, PCI_ANY_ID, p)))
		if ((p->class >> 16) == PCI_BASE_CLASS_DISPLAY)
			return p;
	return NULL;
}

#endif /* NVX_PCI_HELPERS_H */