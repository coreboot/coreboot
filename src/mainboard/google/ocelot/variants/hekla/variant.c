/* SPDX-License-Identifier: GPL-2.0-only */

#include <baseboard/variants.h>
#include <device/device.h>
#include <fw_config.h>
#include <static.h>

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
