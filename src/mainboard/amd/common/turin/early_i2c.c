/* SPDX-License-Identifier: GPL-2.0-only */

#include <amdblocks/aoac.h>
#include <bootblock_common.h>
#include <gpio.h>
#include <soc/aoac_defs.h>

void bootblock_mainboard_early_init(void)
{
	static const struct soc_amd_gpio i2c_pads[] = {
		PAD_NF(GPIO_19, I2C5_SCL, PULL_NONE),
		PAD_NF(GPIO_20, I2C5_SDA, PULL_NONE),
	};

	/* Turin only powers the console UART before the common I2C early init. */
	power_on_aoac_device(FCH_AOAC_DEV_I2C5);
	wait_for_aoac_enabled(FCH_AOAC_DEV_I2C5);
	gpio_configure_pads(i2c_pads, ARRAY_SIZE(i2c_pads));
}
