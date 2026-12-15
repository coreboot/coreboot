/* SPDX-License-Identifier: GPL-2.0-only */

#include <baseboard/variants.h>
#include <device/device.h>
#include <fw_config.h>
#include <static.h>

void variant_update_soc_chip_config(struct soc_intel_pantherlake_config *config)
{
	/*
	 * Disable touchpad/touchscreen devices not selected by the fw_config.
	 * Devicetree probes are OR'ed and hence cannot express the required
	 * TRACKPAD x TRACKPAD_SOC_INTERFACE combination, so gate the touchpad
	 * devices by both fields here.
	 *
	 * TRACKPAD_UNKNOWN is treated as ELAN, the default touchpad; since
	 * TRACKPAD_SOC_INTERFACE defaults to THC, an all-default CBI lands on
	 * ELAN over THC. Unprovisioned CBI is covered by the devicetree
	 * "probe unprovisioned" fallback instead.
	 */
	if (fw_config_is_provisioned()) {
		const bool elan = fw_config_probe(FW_CONFIG(TRACKPAD, TRACKPAD_ELAN)) ||
				  fw_config_probe(FW_CONFIG(TRACKPAD, TRACKPAD_UNKNOWN));
		const bool focal = fw_config_probe(FW_CONFIG(TRACKPAD, TRACKPAD_FOCAL));
		const bool thc_sel = fw_config_probe(FW_CONFIG(TRACKPAD_SOC_INTERFACE,
							TRACKPAD_SOC_INTERFACE_I2C_THC));
		const bool lpss_sel = fw_config_probe(FW_CONFIG(TRACKPAD_SOC_INTERFACE,
							TRACKPAD_SOC_INTERFACE_I2C_LPSS));

		if (!elan || !thc_sel)
			DEV_PTR(thc0_touchpad_elan)->enabled = 0;
		if (!focal || !thc_sel)
			DEV_PTR(thc0_touchpad_focal)->enabled = 0;
		if (!elan || !lpss_sel)
			DEV_PTR(i2c4_touchpad)->enabled = 0;
		if (!focal || !lpss_sel)
			DEV_PTR(i2c4_touchpad_focal)->enabled = 0;

		if (!fw_config_probe(FW_CONFIG(TOUCHSCREEN, TOUCHSCREEN_PARADE))) {
			DEV_PTR(thc1_touchscreen)->enabled = 0;
			DEV_PTR(i2c5_touchscreen)->enabled = 0;
		}
	}

	const bool tp_thc = is_dev_enabled(DEV_PTR(thc0_touchpad_focal)) ||
		is_dev_enabled(DEV_PTR(thc0_touchpad_elan));
	const bool ts_thc = is_dev_enabled(DEV_PTR(thc1_touchscreen));
	const bool tp_lpss = is_dev_enabled(DEV_PTR(i2c4_touchpad)) ||
		is_dev_enabled(DEV_PTR(i2c4_touchpad_focal));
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
