/* SPDX-License-Identifier: GPL-2.0-only */

#include <acpi/acpi_device.h>
#include <baseboard/variants.h>
#include <device/device.h>
#include <drivers/i2c/hid/chip.h>
#include <drivers/intel/touch/chip.h>
#include <fw_config.h>
#include <soc/gpio_soc_defs.h>
#include <static.h>
#include <variant/variant.h>

void variant_update_soc_chip_config(struct soc_intel_pantherlake_config *config)
{
	/*
	 * Disable touchpad/touchscreen if not enabled.
	 */
	if (fw_config_is_provisioned()) {
		if (!fw_config_probe(FW_CONFIG(TRACKPAD, TRACKPAD_PCT4802QR))) {
			DEV_PTR(thc0_touchpad)->enabled = 0;
			DEV_PTR(i2c4_touchpad)->enabled = 0;
		}
		if (!fw_config_probe(FW_CONFIG(TOUCHSCREEN, TOUCHSCREEN_ILI2901A))) {
			DEV_PTR(thc1_touchscreen)->enabled = 0;
			DEV_PTR(i2c5_touchscreen)->enabled = 0;
		}
	}

	const bool tp_thc = is_dev_enabled(DEV_PTR(thc0_touchpad));
	const bool ts_thc = is_dev_enabled(DEV_PTR(thc1_touchscreen));
	const bool tp_lpss = is_dev_enabled(DEV_PTR(i2c4_touchpad));
	const bool ts_lpss = is_dev_enabled(DEV_PTR(i2c5_touchscreen));

	if (!tp_thc)
		config->thc_wake_on_touch[0] = false;
	if (!ts_thc) {
		DEV_PTR(thc1)->enabled = 0;
		config->thc_wake_on_touch[1] = false;
	}
	if (!tp_thc && !ts_thc)
		DEV_PTR(thc0)->enabled = 0;

	if (!ts_lpss)
		DEV_PTR(i2c5)->enabled = 0;
	if (!tp_lpss && !ts_lpss)
		DEV_PTR(i2c4)->enabled = 0;
}

static void update_touchscreen_power_gpio(void)
{
	const struct acpi_gpio enable_gpio = hekla_touch_power_uses_f08()
		? (struct acpi_gpio)ACPI_GPIO_OUTPUT_ACTIVE_HIGH(GPP_F08)
		: (struct acpi_gpio)ACPI_GPIO_OUTPUT_ACTIVE_HIGH(GPP_F22);

	if (is_dev_enabled(DEV_PTR(thc1_touchscreen))) {
		struct drivers_intel_touch_config *thc_config =
			config_of(DEV_PTR(thc1_touchscreen));
		thc_config->enable_gpio = enable_gpio;
	}
	if (is_dev_enabled(DEV_PTR(i2c5_touchscreen))) {
		struct drivers_i2c_hid_config *i2c_config =
			config_of(DEV_PTR(i2c5_touchscreen));
		i2c_config->generic.enable_gpio = enable_gpio;
	}
}

void variant_devtree_update(void)
{
	update_touchscreen_power_gpio();
}
