/* SPDX-License-Identifier: GPL-2.0-only */

#include <amdblocks/acpi.h>
#include <amdblocks/data_fabric.h>
#include <cpu/x86/mtrr.h>
#include <device/device.h>
#include <drivers/amd/opensil/opensil.h>
#include <soc/southbridge.h>
#include <soc/fabric.h>
#include <soc/cpu.h>

static void soc_init(void *chip_info)
{
	default_dev_ops_root.write_acpi_tables = soc_acpi_write_tables;

	display_mtrrs();

	amd_opensil_silicon_init();
	if (turin_fabric_init() != CB_SUCCESS)
		printk(BIOS_EMERG, "Turin: PCI roots unavailable after fabric discovery\n");

	if (turin_cpu_topology_init() != CB_SUCCESS)
		printk(turin_get_socket_count() > 1 ? BIOS_ERR : BIOS_WARNING,
		       "Turin: CPU topology unavailable; CPU count limited to the boot socket\n");

	data_fabric_print_mmio_conf();

	fch_init(chip_info);
}

static void soc_final(void *chip_info)
{
}

struct chip_operations soc_amd_turin_poc_ops = {
	.name = "AMD Turin SoC Proof of Concept",
	.init = soc_init,
	.final = soc_final,
};
