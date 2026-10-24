/* SPDX-License-Identifier: GPL-2.0-only */

#ifndef AMD_TURIN_POC_ACPI_H
#define AMD_TURIN_POC_ACPI_H

struct device;

void turin_pci_domain_fill_ssdt(const struct device *domain);

#endif
