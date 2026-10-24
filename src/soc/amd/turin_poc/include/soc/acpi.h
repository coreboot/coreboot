/* SPDX-License-Identifier: GPL-2.0-only */

#ifndef AMD_TURIN_POC_ACPI_H
#define AMD_TURIN_POC_ACPI_H

#include <types.h>

struct device;
struct acpi_rsdp;

/* Replace the NUMA snapshot from final fabric data and started CPU topology. */
enum cb_err turin_numa_init(void);

/* Invalid or unavailable topology leaves both optional tables unpublished. */
unsigned long turin_acpi_write_numa_tables(unsigned long current, struct acpi_rsdp *rsdp);

void turin_pci_domain_fill_ssdt(const struct device *domain);

#endif
