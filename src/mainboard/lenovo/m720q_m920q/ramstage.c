/* SPDX-License-Identifier: GPL-2.0-only */

#include <mainboard/gpio.h>
#include <option.h>
#include <soc/gpio.h>
#include <soc/ramstage.h>
#include <static.h>

static void mainboard_init(void *chip_info)
{
	config_t *config = config_of_soc();

	/* Keeps the PHY powered in Sx and lets it wake the system from S5 */
	config->WolEnableOverride = get_uint_option("wake_on_lan", 0);
}

static void mainboard_enable(struct device *dev)
{
	mainboard_configure_gpios();
}

struct chip_operations mainboard_ops = {
	.init = mainboard_init,
	.enable_dev = mainboard_enable,
};
