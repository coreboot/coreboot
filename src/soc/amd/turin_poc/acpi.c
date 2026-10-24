/* SPDX-License-Identifier: GPL-2.0-only */

/* ACPI - create the Fixed ACPI Description Tables (FADT) */

#include <acpi/acpi.h>
#include <amdblocks/acpi.h>
#include <amdblocks/acpimmio.h>
#include <amdblocks/chip.h>
#include <amdblocks/cppc.h>
#include <amdblocks/cpu.h>
#include <device/device.h>
#include <drivers/amd/opensil/opensil.h>
#include <soc/acpi.h>
#include <xPRF-api.h>

void acpi_fill_fadt(acpi_fadt_t *fadt)
{
	const struct soc_amd_common_config *cfg = soc_get_common_config();

	/* Fill in pm1_evt, pm1_cnt, pm_tmr, gpe0_blk from openSIL input structure */
	amd_opensil_fill_fadt_io_ports(fadt);

	fadt->pm1_evt_len = 4;	/* 32 bits */
	fadt->pm1_cnt_len = 2;	/* 16 bits */
	fadt->pm_tmr_len = 4;	/* 32 bits */
	fadt->gpe0_blk_len = 8;	/* 64 bits */

	fill_fadt_extended_pm_io(fadt);

	fadt->iapc_boot_arch = cfg->fadt_boot_arch;
	fadt->flags |= cfg->fadt_flags; /* additional board-specific flags */

	/* Below values as per doc #58088 */
	fadt->flags |=	ACPI_FADT_WBINVD | /* See table 5-34 ACPI 6.3 spec */
			ACPI_FADT_C1_SUPPORTED |
			ACPI_FADT_C2_MP_SUPPORTED |
			ACPI_FADT_SLEEP_BUTTON |
			ACPI_FADT_32BIT_TIMER |
			ACPI_FADT_RESET_REGISTER |
			ACPI_FADT_REMOTE_POWER_ON;


	fadt->x_firmware_ctl_l = 0;	/* set to 0 if firmware_ctrl is used */
	fadt->x_firmware_ctl_h = 0;

	fadt->p_lvl2_lat = 0x64;

	fadt->duty_offset = 1;
	fadt->duty_width = 3;

	fadt->flush_size = 0x400;
	fadt->flush_stride = 0x10;

	fadt->preferred_pm_profile = PM_ENTERPRISE_SERVER;
}

unsigned long soc_acpi_write_tables(const struct device *device, unsigned long current,
				    struct acpi_rsdp *rsdp)
{
	/* IVRS */
	printk(BIOS_DEBUG, "ACPI:   * IVRS\n");
	current = acpi_add_ivrs_table(current, rsdp);
	current = turin_acpi_write_numa_tables(current, rsdp);

	return current;
}

/* There are only the following 2 C-states reported by the reference firmware */
const acpi_cstate_t cstate_cfg_table[] = {
	[0] = {
		.ctype = 1,
		.latency = 1,
		.power = 0,
	},
	[1] = {
		.ctype = 2,
		.latency = 0x64,
		.power = 0,
	},
};

const acpi_cstate_t *get_cstate_config_data(size_t *size)
{
	*size = ARRAY_SIZE(cstate_cfg_table);
	return cstate_cfg_table;
}

enum cb_err get_ccx_cppc_min_frequency(uint32_t *freq)
{
	if (xPrfGetCppcMinFrequency(freq) != SilPass)
		return CB_ERR;

	return CB_SUCCESS;
}

enum cb_err get_ccx_cppc_nom_frequency(uint32_t *freq)
{
	if (xPrfGetCppcNomFrequency(freq) != SilPass)
		return CB_ERR;

	return CB_SUCCESS;
}
