/* SPDX-License-Identifier: GPL-2.0 */
#ifndef NVX_REPORT_H
#define NVX_REPORT_H
#include <linux/seq_file.h>
#include <linux/pci.h>

void sec_identity(struct seq_file *m, struct pci_dev *p);
void sec_pci(struct seq_file *m, struct pci_dev *p);
void sec_bars(struct seq_file *m, struct pci_dev *p);
void sec_caps(struct seq_file *m, struct pci_dev *p);
void sec_link(struct seq_file *m, struct pci_dev *p);
void sec_arch(struct seq_file *m);
void sec_memory(struct seq_file *m);
void sec_engines(struct seq_file *m);
void sec_runtime(struct seq_file *m);
void sec_driver(struct seq_file *m, struct pci_dev *p);

#endif /* NVX_REPORT_H */