/* SPDX-License-Identifier: GPL-2.0-only */

#include <amdblocks/acpi.h>
#include <amdblocks/amd_pci_util.h>
#include <commonlib/helpers.h>
#include <device/device.h>
#include <ec/acpi/ec.h>
#include <types.h>
#include <soc/amd/glinda/chip.h>
#include <static.h>
#include <stdio.h>
#include "gpio.h"
#include "ec.h"

/* TODO: Update for birmanplus */
#if !CONFIG(SOC_AMD_COMMON_BLOCK_SIMNOW_BUILD)
/* No EC access in SIMNOW builds */

const char *smbios_mainboard_version(void)
{
	static char version_str[12] = { 0 };
	ec_set_ports(BIRMAN_EC_CMD, BIRMAN_EC_DATA);

	/* EC reads board info from I2C EEPROM */
	snprintf(version_str, sizeof(version_str), "Revision %c",
		 (ec_read(EC_BOARD_ID0) & 0xF) + 'A');

	return version_str;
}

const char *smbios_system_sku(void)
{
	static char sku_str[4]; /* {0..255} */
	ec_set_ports(BIRMAN_EC_CMD, BIRMAN_EC_DATA);

	/* EC reads board info from I2C EEPROM */
	snprintf(sku_str, sizeof(sku_str), "%u", ec_read(EC_BOARD_ID1));

	return sku_str;
}
#endif

/* The IRQ mapping in fch_irq_map ends up getting written to the indirect address space that is
   accessed via I/O ports 0xc00/0xc01. */

/*
 * This controls the device -> IRQ routing.
 *
 * Hardcoded IRQs:
 *  0: timer < soc/amd/common/acpi/lpc.asl
 *  1: i8042 - Keyboard
 *  2: cascade
 *  8: rtc0 <- soc/amd/common/acpi/lpc.asl
 *  9: acpi <- soc/amd/common/acpi/lpc.asl
 */
static const struct fch_irq_routing fch_irq_map[] = {
	{ PIRQ_A,	12,		PIRQ_NC },
	{ PIRQ_B,	14,		PIRQ_NC },
	{ PIRQ_C,	15,		PIRQ_NC },
	{ PIRQ_D,	12,		PIRQ_NC },
	{ PIRQ_E,	14,		PIRQ_NC },
	{ PIRQ_F,	15,		PIRQ_NC },
	{ PIRQ_G,	12,		PIRQ_NC },
	{ PIRQ_H,	14,		PIRQ_NC },

	{ PIRQ_SCI,	ACPI_SCI_IRQ,	ACPI_SCI_IRQ },
	{ PIRQ_SDIO,	PIRQ_NC,	PIRQ_NC },
	{ PIRQ_GPIO,	11,		11 },
	{ PIRQ_I2C0,	10,		10 },
	{ PIRQ_I2C1,	 7,		 7 },
	{ PIRQ_I2C2,	 6,		 6 },
	{ PIRQ_I2C3,	 5,		 5 },
	{ PIRQ_UART0,	 4,		 4 },
	{ PIRQ_UART1,	 3,		 3 },

	/* The MISC registers are not interrupt numbers */
	{ PIRQ_MISC,	0xfa,		0x00 },
	{ PIRQ_MISC0,	0x91,		0x00 },
	{ PIRQ_HPET_L,	0x00,		0x00 },
	{ PIRQ_HPET_H,	0x00,		0x00 },
};

const struct fch_irq_routing *mb_get_fch_irq_mapping(size_t *length)
{
	*length = ARRAY_SIZE(fch_irq_map);
	return fch_irq_map;
}

static void mainboard_configure_ec(void)
{
	struct soc_amd_glinda_config *cfg = config_of_soc();

	ec_set_ports(BIRMAN_EC_CMD, BIRMAN_EC_DATA);

	/* Print EC firmware version */
	printk(BIOS_INFO, "EC version: %c.%c.%c\n", ec_read(EC_VERSION_0),
	       ec_read(EC_VERSION_1), ec_read(EC_VERSION_2));

	/* Modern Standby enable, D3 cold enable */
	u8 mask = EC_MODERN_STANDBY_SSD0_D3_EN |
		  EC_MODERN_STANDBY_SSD1_D3_EN;

	if (cfg && cfg->s0ix_enable)
		mask |= EC_MODERN_STANDBY_S0ix;

	u8 tmp = ec_read(EC_MODERN_STANDBY);
	if ((tmp & mask) != mask)
		ec_write(EC_MODERN_STANDBY, tmp | mask);
}

static void mainboard_init(void *chip_info)
{
	if (!CONFIG(SOC_AMD_COMMON_BLOCK_SIMNOW_BUILD))
		mainboard_configure_ec();
	mainboard_program_gpios();
}

struct chip_operations mainboard_ops = {
	.init = mainboard_init,
};
