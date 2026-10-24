/* SPDX-License-Identifier: GPL-2.0-only */

#include <acpi/acpi.h>
#include <acpi/acpi_device.h>
#include <acpi/acpigen.h>
#include <amdblocks/acpi.h>
#include <amdblocks/data_fabric.h>
#include <console/console.h>
#include <device/device.h>
#include <soc/acpi.h>

void turin_pci_domain_fill_ssdt(const struct device *domain)
{
	const char *path = acpi_device_path(domain);
	if (!path) {
		printk(BIOS_ERR, "Turin: root bridge %u has no ACPI path\n",
		       dev_get_domain_id(domain));
		return;
	}
	amd_pci_domain_fill_ssdt(domain);
	acpigen_write_scope(path);
	acpigen_write_store_int_to_namestr(ACPI_STATUS_DEVICE_ALL_ON, "RBEN");
	acpigen_pop_len();
}
