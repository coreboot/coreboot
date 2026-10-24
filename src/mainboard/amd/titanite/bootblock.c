/* SPDX-License-Identifier: GPL-2.0-only */

#include <amdblocks/lpc.h>
#include <bootblock_common.h>
#include <gpio.h>

static const struct soc_amd_gpio gpio_table[] = {
	PAD_NF(GPIO_4, SATA_ACT_L, PULL_NONE),
	PAD_NF(GPIO_76, SPI_TPM_CS_L, PULL_NONE),
	PAD_NF(GPIO_129, KBRST_L, PULL_NONE),
};

void bootblock_mainboard_init(void)
{
	gpio_configure_pads(gpio_table, ARRAY_SIZE(gpio_table));
	lpc_tpm_decode_spi();
}
