/* SPDX-License-Identifier: GPL-2.0-only */

#include "board.h"
#include "display.h"

#include <arch/cache.h>
#include <bootmode.h>
#include <bootsplash.h>
#include <cbmem.h>
#include <commonlib/bsd/cbmem_id.h>
#include <commonlib/coreboot_tables.h>
#include <console/uart.h>
#include <delay.h>
#include <device/device.h>
#include <device/mmio.h>
#include <ec/google/chromeec/ec.h>
#include <fw_config.h>
#include <halt.h>
#include <security/vboot/vboot_common.h>
#include <soc/addressmap.h>
#include <soc/cdt.h>
#include <soc/clock.h>
#include <soc/pcie.h>
#include <soc/platform_info.h>
#include <soc/qupv3_config_common.h>
#include <soc/qupv3_i2c_common.h>
#include <soc/qup_se_handlers_common.h>
#include <soc/rpmh_config.h>
#include <soc/symbols_common.h>
#include <soc/usb/usb.h>
#include <soc/variant.h>

#define IMEM_STORAGE_SELECT_OFFSET 28
#define DLOAD_STORAGE 0x02
#define DLOAD_USB 0x00

bool mainboard_needs_pcie_init(void)
{
	/* Skip PCIe initialization if boot mode is "low-battery" or "off-mode charging"*/
	if (is_low_power_boot_with_charger())
		return false;

	return mainboard_nvme_present();
}

static void trigger_critical_battery_shutdown(void)
{
	printk(BIOS_WARNING, "Critical battery level detected without charger! Shutting down.\n");

	if (!CONFIG(EC_GOOGLE_CHROMEEC))
		return;

	platform_handle_emergency_low_battery();

	google_chromeec_ap_poweroff();
}

#if CONFIG(PLATFORM_HAS_OFF_MODE_CHARGING_INDICATOR)
bool platform_is_off_mode_charging_active(void)
{
	return (get_boot_mode() == LB_BOOT_MODE_OFFMODE_CHARGING);
}
#endif

/*
 * Handle charging and UI states for low-power or off-mode boot scenarios.
 * This function handles the transitions needed when the device is powered
 * solely to show a charging status rather than a full OS boot.
 */
static void handle_low_power_charging_boot(enum boot_mode_t boot_mode)
{
	if (!pll_init_and_set(apss_ncc0, L_VAL_710P4MHz))
		printk(BIOS_DEBUG, "CPU Frequency set to 710MHz\n");

	if (CONFIG(EC_GOOGLE_CHROMEEC) && detect_ac_unplug_event())
		chromeec_finalize_and_poweroff(false);

	/* Boot to charging applet; if this fails, the applet should trigger a reset */
	launch_charger_applet(boot_mode);
}

/*
 * Return true if fulldump mode is requested and allowed (Developer Mode,
 * non-recovery, and CBI RAMDUMP_MODE set to fulldump); otherwise false
 * (default POR minidump).
 */
static bool is_fulldump_mode(void)
{
	if (!vboot_developer_mode_enabled() || vboot_recovery_mode_enabled())
		return false;

	if (!CONFIG(FW_CONFIG) || !fw_config_is_provisioned()) {
		printk(BIOS_WARNING,
		       "FW_CONFIG is not provisioned, defaulting to minidump\n");
		return false;
	}

	return fw_config_probe(FW_CONFIG(RAMDUMP_MODE, RAMDUMP_MODE_FULLDUMP));
}

static void qcom_set_dload_mode(void)
{
	if (!CONFIG(QC_RAMDUMP_ENABLE))
		return;

	if (read32((void *)TCSR_BOOT_MISC_DETECT) & DLOAD_BOTH)
		return;

	uint32_t ramdump_mode;
	uint32_t storage_type;

	if (is_fulldump_mode()) {
		printk(BIOS_DEBUG, "Setting ramdump mode to fulldump\n");
		ramdump_mode = DLOAD_FULL_DUMP;
		storage_type = DLOAD_USB;
	} else {
		printk(BIOS_DEBUG, "Setting ramdump mode to minidump\n");
		ramdump_mode = DLOAD_MINI_DUMP;
		storage_type = DLOAD_STORAGE;
	}

	clrsetbits32((void *)TCSR_BOOT_MISC_DETECT, DLOAD_BOTH, ramdump_mode);
	write32(_shared_imem + IMEM_STORAGE_SELECT_OFFSET, storage_type);
	dcache_clean_by_mva(_shared_imem + IMEM_STORAGE_SELECT_OFFSET, sizeof(storage_type));
}

static void mainboard_init(void *chip_info)
{
	configure_debug_access_port();

	qcom_set_dload_mode();

	enum boot_mode_t boot_mode = get_boot_mode();

	/* Do early display init for low/off-mode charging */
	if ((boot_mode == LB_BOOT_MODE_LOW_BATTERY) ||
			 (boot_mode == LB_BOOT_MODE_LOW_BATTERY_CHARGING) ||
			 (boot_mode == LB_BOOT_MODE_OFFMODE_CHARGING))
		/* Clear pending events before entering low-power boot */
		clear_pending_ec_events();

	/*
	 * Low-battery boot indicator is done. Therefore, power off if battery
	 * is critical and not charging
	 */
	if (boot_mode == LB_BOOT_MODE_LOW_BATTERY) {
		/*
		 * Manual delay for panel readiness; required because standard SOC IP
		 * initialization is bypassed to prioritize fast-charging boot speeds.
		 */
		mdelay(250);
		display_startup();
		trigger_critical_battery_shutdown();
	}

	/* Skip mainboard initialization if boot mode is "low-battery" or "off-mode charging" */
	if (is_low_power_boot_with_charger())
		configure_soccp_charging_mode_bootloader();
}

static void setup_audio_gpios(void)
{
	gpio_output(GPIO_SNDW_AMP_0_ENABLE, 0);
	gpio_output(GPIO_SNDW_AMP_1_ENABLE, 0);
	gpio_configure_no_egpio(GPIO_SNDW_0_SCL, GPIO_FUN_SNDW_0_SCL,
		GPIO_NO_PULL, GPIO_16MA, GPIO_OUTPUT);
	gpio_configure_no_egpio(GPIO_SNDW_0_SDA, GPIO_FUN_SNDW_0_SDA,
		GPIO_NO_PULL, GPIO_16MA, GPIO_OUTPUT);
}

static void setup_audio(void)
{
	setup_audio_gpios();
}

static void setup_usb(void)
{
	/* Skip USB initialization if boot mode is "low-battery" or "off-mode charging"*/
	if (is_low_power_boot_with_charger())
		return;

	/* Placeholder for late USB init */
}

static void setup_usb_late(void)
{
	/* Skip USB initialization if boot mode is "low-battery" or "off-mode charging"*/
	if (is_low_power_boot_with_charger())
		return;

	setup_usb_host0();
}

void mainboard_soc_init(void)
{
	/* Setup USB related initial config */
	setup_usb();

	enum boot_mode_t boot_mode = get_boot_mode();

	/* Skip mainboard initialization if boot mode is "low-battery" or "off-mode charging" */
	if (is_low_power_boot_with_charger()) {
		handle_low_power_charging_boot(boot_mode);
		halt();
	}

	if (boot_mode == LB_BOOT_MODE_NORMAL || boot_mode == LB_BOOT_MODE_NO_BATTERY)
		display_startup();

	/*
	 * Keeping UFS rails enabled in all non-NVMe/unprovisioned cases is required so
	 * UFS bring-up/factory units remain bootable.
	 *
	 * Only disable UFS rails when STORAGE_TYPE is explicitly NVMe so
	 * unprovisioned/bring-up UFS units remain bootable.
	 */
	if (CONFIG(FW_CONFIG) && fw_config_probe(FW_CONFIG(STORAGE_TYPE, STORAGE_TYPE_NVME)))
		ufs_rpmh_disable();

	/* Setup audio related initial config */
	setup_audio();

	/* Setup USB related late config */
	setup_usb_late();
}

static void load_qc_se_firmware_late(void)
{
	/*
	 * Load console UART QUP firmware.
	 * This is required even if coreboot's serial output is disabled.
	 */
	if (!console_serial_enabled())
		qupv3_se_fw_load_and_init(QUPV3_2_SE5, SE_PROTOCOL_UART, FIFO);

	qupv3_se_fw_load_and_init(QUPV3_1_SE0, SE_PROTOCOL_I2C, MIXED); /* Touch I2C */
	qupv3_se_fw_load_and_init(QUPV3_1_SE6, SE_PROTOCOL_UART, FIFO); /* BT UART */
	qupv3_se_fw_load_and_init(QUPV3_0_SE0, SE_PROTOCOL_I2C, MIXED); /* Trackpad I2C */

	qupv3_se_fw_load_and_init(QUPV3_0_SE5, SE_PROTOCOL_I2C, GSI); /* eUSB repeater */
}

static void mainboard_late_init(struct device *dev)
{
	load_qc_se_firmware_late();
}

bool platform_get_charging_status(void)
{
	if (!CONFIG(EC_GOOGLE_CHROMEEC))
		return false;

	struct ec_response_battery_get_misc_info misc_info;

	if (google_chromeec_get_battery_misc_info(&misc_info) != 0)
		return false;

	return !!(misc_info.battery_status & STATUS_FULLY_CHARGED);
}

static void mainboard_enable(struct device *dev)
{
	dev->ops->init = &mainboard_late_init;
}

struct chip_operations mainboard_ops = {
	.enable_dev = mainboard_enable,
	.init = mainboard_init,
};
