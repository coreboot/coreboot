/* SPDX-License-Identifier: GPL-2.0-or-later */

#include <baseboard/variants.h>
#include <fsp/util.h>
#include <ec/google/chromeec/ec.h>
#include <chip.h>
#include <console/console.h>
#include <device/device.h>
#include <device/pci_ids.h>
#include <intelblocks/power_limit.h>
#include <fw_config.h>
#include <inttypes.h>

static bool get_pd_power_watts(u32 *watts)
{
	int rv;
	enum usb_chg_type type = USB_CHG_TYPE_UNKNOWN;
	u16 volts_mv, current_ma;

	rv = google_chromeec_get_usb_pd_power_info(&type, &current_ma, &volts_mv);
	if (rv == 0 && type == USB_CHG_TYPE_PD) {
		/* Detected USB-PD. Base on max value of adapter */
		*watts = ((u32)current_ma * volts_mv) / 1000000;
		printk(BIOS_INFO, "PD power detected, %d watts\n", *watts);
		return true;
	}

	printk(BIOS_WARNING, "Cannot get PD power info. rv = %d, usb_chg_type: %d\n", rv, type);
	return false;
}

#define COMMON_WCL_POWER_LIMITS_AC_45W	\
	.pl1_min_power = 15000,		\
	.pl1_max_power = 20000,		\
	.pl2_min_power = 35000,		\
	.pl2_max_power = 35000,		\
	.pl4_power = 44000

#define COMMON_WCL_POWER_LIMITS_AC_65W	\
	.pl1_min_power = 15000,		\
	.pl1_max_power = 20000,		\
	.pl2_min_power = 35000,		\
	.pl2_max_power = 35000,		\
	.pl4_power = 64000

#define COMMON_WCL_POWER_LIMITS_DC	\
	.pl1_min_power = 15000,		\
	.pl1_max_power = 15000,		\
	.pl2_min_power = 30000,		\
	.pl2_max_power = 30000,		\
	.pl4_power = 93000

#define COMMON_WCL_POWER_LIMITS_DC_AC_65W	\
	.pl1_min_power = 15000,		\
	.pl1_max_power = 20000,		\
	.pl2_min_power = 35000,		\
	.pl2_max_power = 35000,		\
	.pl4_power = 93000

#define COMMON_WCL_POWER_LIMITS_DC_AC_45W	\
	.pl1_min_power = 15000,		\
	.pl1_max_power = 20000,		\
	.pl2_min_power = 35000,		\
	.pl2_max_power = 35000,		\
	.pl4_power = 93000

const struct cpu_tdp_power_limits power_optimized_limits_AC_45W[] = {
	{
		.mch_id = PCI_DID_INTEL_WCL_ID_1,
		.cpu_tdp = TDP_15W,
		.power_limits_index = WCL_CORE,
		COMMON_WCL_POWER_LIMITS_AC_45W
	},
};
const struct cpu_tdp_power_limits power_optimized_limits_AC_65W[] = {
	{
		.mch_id = PCI_DID_INTEL_WCL_ID_1,
		.cpu_tdp = TDP_15W,
		.power_limits_index = WCL_CORE,
		COMMON_WCL_POWER_LIMITS_AC_65W
	},
};

const struct cpu_tdp_power_limits power_optimized_limits_DC[] = {
	{
		.mch_id = PCI_DID_INTEL_WCL_ID_1,
		.cpu_tdp = TDP_15W,
		.power_limits_index = WCL_CORE,
		COMMON_WCL_POWER_LIMITS_DC
	},
};

const struct cpu_tdp_power_limits power_optimized_limits_DC_AC_45W[] = {
	{
		.mch_id = PCI_DID_INTEL_WCL_ID_1,
		.cpu_tdp = TDP_15W,
		.power_limits_index = WCL_CORE,
		COMMON_WCL_POWER_LIMITS_DC_AC_45W
	},
};

const struct cpu_tdp_power_limits power_optimized_limits_DC_AC_65W[] = {
	{
		.mch_id = PCI_DID_INTEL_WCL_ID_1,
		.cpu_tdp = TDP_15W,
		.power_limits_index = WCL_CORE,
		COMMON_WCL_POWER_LIMITS_DC_AC_65W
	},
};


void variant_devtree_update(void)
{
	u32 watts;
	struct soc_intel_pantherlake_config *config;
	config = config_of_soc();

	if (!google_chromeec_is_battery_present()) {
		printk(BIOS_INFO, "Battery not connected, booting with reduced PL values\n");

		if (get_pd_power_watts(&watts)) {
			if (watts >= 45 && watts < 65) {
			printk(BIOS_INFO, "Only 45w adapter connected\n");
			variant_update_cpu_power_limits(power_optimized_limits_AC_45W,
						ARRAY_SIZE(power_optimized_limits_AC_45W));
			config->power_limits_config[WCL_CORE].tdp_psyspl2 = 41;
			} else if (watts >= 65) {
			printk(BIOS_INFO, "Only 65w adapter connected\n");
			variant_update_cpu_power_limits(power_optimized_limits_AC_65W,
						ARRAY_SIZE(power_optimized_limits_AC_65W));
			config->power_limits_config[WCL_CORE].tdp_psyspl2 = 60;
			}
		}
	} else {
		printk(BIOS_INFO, "Battery connected\n");

		if (get_pd_power_watts(&watts)) {
			if (watts >= 45 && watts < 65) {
			printk(BIOS_INFO, "45w AC connected\n");
			variant_update_cpu_power_limits(power_optimized_limits_DC_AC_45W,
						ARRAY_SIZE(power_optimized_limits_DC_AC_45W));
			config->power_limits_config[WCL_CORE].tdp_psyspl2 = 95;
			} else if (watts >= 65) {
			printk(BIOS_INFO, "65w AC connected\n");
			variant_update_cpu_power_limits(power_optimized_limits_DC_AC_65W,
						ARRAY_SIZE(power_optimized_limits_DC_AC_65W));
			config->power_limits_config[WCL_CORE].tdp_psyspl2 = 114;
			}
		} else {
			printk(BIOS_INFO, "AC not connected\n");

			variant_update_cpu_power_limits(power_optimized_limits_DC,
							ARRAY_SIZE(power_optimized_limits_DC));
			config->power_limits_config[WCL_CORE].tdp_pl2_override = 30;
			config->power_limits_config[WCL_CORE].tdp_psyspl2 = 54;
		}
	}
}
