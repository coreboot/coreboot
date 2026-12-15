/* SPDX-License-Identifier: GPL-2.0-only */

#include <fw_config.h>
#include <sar.h>
#include <baseboard/variants.h>
#include <console/console.h>
#include <gpio.h>

#define GPIO_PADBASED_OVERRIDE(t, o) gpio_padbased_override(t, o, ARRAY_SIZE(o))

const char *get_wifi_sar_cbfs_filename(void)
{
	return get_wifi_sar_fw_config_filename(FW_CONFIG_FIELD(AP_OEM_3BIT_FIELD0));
}

static const struct pad_config touchpad_lpss_i2c_enable_pads[] = {
	/* GPP_E12:     THC_I2C4_SCL_TCH_PAD */
	PAD_CFG_NF(GPP_E12, NONE, DEEP, NF8),
	/* GPP_E13:     THC_I2C4_SDA_TCH_PAD */
	PAD_CFG_NF(GPP_E13, NONE, DEEP, NF8),
	/* GPP_E18:     TCH_PAD_INT_N */
	PAD_CFG_GPI_APIC(GPP_E18, NONE, PLTRST, LEVEL, INVERT),
	/* GPP_VGPIO3_THC0: THC0_WOT */
	PAD_NC(GPP_VGPIO3_THC0, NONE),
};

static const struct pad_config ish_enable_pads[] = {
	/* GPP_B05:     EC_ISH_INT_ODL (ISH_GP1) */
	PAD_CFG_NF(GPP_B05, NONE, DEEP, NF4),
	/* GPP_B18:     ISH_I2C2_SDA */
	PAD_CFG_NF_IOSTANDBY_IGNORE(GPP_B18, NONE, DEEP, NF1),
	/* GPP_B19:     ISH_I2C2_SCL */
	PAD_CFG_NF_IOSTANDBY_IGNORE(GPP_B19, NONE, DEEP, NF1),
};

static const struct pad_config ish_disable_pads[] = {
	/* GPP_B05:     EC_ISH_INT_ODL (ISH_GP1) ==> NC*/
	PAD_NC(GPP_B05, NONE),
	/* GPP_B18:     ISH_I2C2_SDA ==> NC*/
	PAD_NC(GPP_B18, NONE),
	/* GPP_B19:     ISH_I2C2_SCL ==> NC*/
	PAD_NC(GPP_B19, NONE),
};

static const struct pad_config touchpad_i2c_disable_pads[] = {
	/* GPP_E12:     THC_I2C1_SCL_TCH_PAD */
	PAD_NC(GPP_E12, NONE),
	/* GPP_E13:     THC_I2C1_SDA_TCH_PAD */
	PAD_NC(GPP_E13, NONE),
	/* GPP_E18:     TCH_PAD_INT_N */
	/* NOTE: require rework to switch from GPP_A13 to GPP_F18 */
	PAD_NC(GPP_E18, NONE),
	/* GPP_VGPIO3_THC0: THC0_WOT */
	PAD_NC(GPP_VGPIO3_THC0, NONE),
};

static const struct pad_config thc0_enable_wake[] = {
	/* GPP_VGPIO3_THC0: THC0_WOT */
	PAD_CFG_GPI_APIC_DRIVER(GPP_VGPIO3_THC0, NONE, PLTRST, LEVEL, NONE),
};

static const struct pad_config touchscreen_lpss_i2c_enable_pads[] = {
	/* GPP_F12:     SPI_I2C_TCHSCR_MOSI_SCL */
	PAD_CFG_NF(GPP_F12, NONE, DEEP, NF8),
	/* GPP_F13:     SPI_I2C_TCHSCR_MISO_SDA */
	PAD_CFG_NF(GPP_F13, NONE, DEEP, NF8),
	/* GPP_F18:     TCHSCR_INT_ODL */
	PAD_CFG_GPI_APIC(GPP_F18, NONE, PLTRST, LEVEL, INVERT),
	/* GPP_VGPIO3_THC1: THC1_WOT */
	PAD_NC(GPP_VGPIO3_THC1, NONE),
};

static const struct pad_config touchscreen_disable_pads[] = {
	/* GPP_D19:     SOC_TCHSCR_REPORT_EN */
	PAD_NC(GPP_D19, NONE),
	/* GPP_F08:     EN_TCHSCR_PWR */
	PAD_CFG_GPO(GPP_F08, 0, PLTRST),
	/* GPP_F12:     SPI_I2C_TCHSCR_MOSI_SCL */
	PAD_NC(GPP_F12, NONE),
	/* GPP_F13:     SPI_I2C_TCHSCR_MISO_SDA */
	PAD_NC(GPP_F13, NONE),
	/* GPP_F16:     TCHSCR_RST_ODL */
	PAD_NC(GPP_F16, NONE),
	/* GPP_F18:     TCHSCR_INT_ODL */
	PAD_NC(GPP_F18, NONE),
	/* GPP_VGPIO3_THC1: THC1_WOT */
	PAD_NC(GPP_VGPIO3_THC1, NONE),
};

void fw_config_gpio_padbased_override(struct pad_config *padbased_table)
{
	const struct soc_intel_pantherlake_config *config = config_of_soc();

	if (!fw_config_is_provisioned()) {
		/*
		 * Unprovisioned CBI defaults to the ELAN touchpad on THC0 (see
		 * "probe unprovisioned" in overridetree.cb). The THC pads are
		 * already the gpio.c defaults; only the WoT pad needs enabling.
		 */
		GPIO_PADBASED_OVERRIDE(padbased_table, thc0_enable_wake);
		printk(BIOS_WARNING, "FW_CONFIG is not provisioned, Exiting\n");
		return;
	}

	/*
	 * Touchpad pads default to THC in gpio.c; override only for LPSS or
	 * disabled. Both ELAN and FOCAL parts support either interface.
	 * TRACKPAD_UNKNOWN is treated as ELAN, the default touchpad on THC.
	 */
	if (fw_config_probe(FW_CONFIG(TRACKPAD, TRACKPAD_ELAN)) ||
	    fw_config_probe(FW_CONFIG(TRACKPAD, TRACKPAD_FOCAL)) ||
	    fw_config_probe(FW_CONFIG(TRACKPAD, TRACKPAD_UNKNOWN))) {
		if (fw_config_probe(FW_CONFIG(TRACKPAD_SOC_INTERFACE,
				TRACKPAD_SOC_INTERFACE_I2C_LPSS)))
			GPIO_PADBASED_OVERRIDE(padbased_table,
					touchpad_lpss_i2c_enable_pads);
		else if (!fw_config_probe(FW_CONFIG(TRACKPAD_SOC_INTERFACE,
				TRACKPAD_SOC_INTERFACE_I2C_THC)))
			GPIO_PADBASED_OVERRIDE(padbased_table, touchpad_i2c_disable_pads);
		else if (config->thc_wake_on_touch[0])
			GPIO_PADBASED_OVERRIDE(padbased_table, thc0_enable_wake);
	} else {
		GPIO_PADBASED_OVERRIDE(padbased_table, touchpad_i2c_disable_pads);
	}

	if (fw_config_probe(FW_CONFIG(SENSOR_HUB, ISH_PRESENT))) {
		GPIO_PADBASED_OVERRIDE(padbased_table, ish_enable_pads);
	} else {
		GPIO_PADBASED_OVERRIDE(padbased_table, ish_disable_pads);
	}

	/*
	 * Touchscreen pads default to THC (with GPP_VGPIO3_THC1 wake-on-touch
	 * enabled) in gpio.c; override only for LPSS or disabled.
	 */
	if (fw_config_probe(FW_CONFIG(TOUCHSCREEN, TOUCHSCREEN_PARADE))) {
		if (fw_config_probe(FW_CONFIG(TOUCHSCREEN_SOC_INTERFACE,
				TOUCHSCREEN_SOC_INTERFACE_I2C_LPSS)))
			GPIO_PADBASED_OVERRIDE(padbased_table,
					touchscreen_lpss_i2c_enable_pads);
		else if (!fw_config_probe(FW_CONFIG(TOUCHSCREEN_SOC_INTERFACE,
				TOUCHSCREEN_SOC_INTERFACE_I2C_THC)))
			GPIO_PADBASED_OVERRIDE(padbased_table, touchscreen_disable_pads);
	} else {
		GPIO_PADBASED_OVERRIDE(padbased_table, touchscreen_disable_pads);
	}
}
