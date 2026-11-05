/* SPDX-License-Identifier: GPL-2.0-only */

#include "board.h"

#include <bootmode.h>
#include <delay.h>
#include <ec/google/chromeec/ec.h>
#include <fmap.h>
#include <reset.h>
#include <soc/addressmap.h>
#include <soc/adsp.h>
#include <soc/lpass.h>
#include <soc/pmic.h>
#include <soc/pmic_gpio.h>
#include <soc/qcom_spmi.h>
#include <soc/qcom_tsens.h>
#include <string.h>
#include <timer.h>
#include <types.h>

#define PMIC_F_GPIO_07 7
#define PMIC_F_GPIO_09 9

#define SMB1_SLAVE_ID 0x07
#define SMB2_SLAVE_ID 0x0A
#define SCHG_CHGR_MAX_FAST_CHARGE_CURRENT_CFG 0x2666
#define SCHG_CHGR_CHARGING_ENABLE_CMD 0x2642
#define SCHG_TYPE_C_TYPE_C_DEBUG_ACCESS_SNK_CFG 0x2B4A
#define SMBx_SCHG_TYPE_C_TYPE_C_DEBUG_ACCESS_SNK_CFG(x) \
SPMI_ADDR(x, SCHG_TYPE_C_TYPE_C_DEBUG_ACCESS_SNK_CFG)
#define SCHG_TYPE_C_TYPE_C_DEBUG_ACCESS_SRC_CFG 0x2B4C
#define SMBx_SCHG_TYPE_C_TYPE_C_DEBUG_ACCESS_SRC_CFG(x) \
SPMI_ADDR(x, SCHG_TYPE_C_TYPE_C_DEBUG_ACCESS_SRC_CFG)
#define SCHG_TYPE_C_SUSPEND_LEGACY_CHARGERS 0x2B90
#define SMBx_SCHG_TYPE_C_SUSPEND_LEGACY_CHARGERS(x) \
SPMI_ADDR(x, SCHG_TYPE_C_SUSPEND_LEGACY_CHARGERS)

#define SCHG_CHGR_PRE_CHARGE_CURRENT_CFG 0x2660
#define PRE_CHARGE_CURRENT_250MA_STEP_50MA 0x5 /* 50mA * 5 */

#define SCHG_CHGR_STATUS_REG 0x2606
#define CHGR_STATUS_MASK 0x07
#define CHGR_STATUS_FAST_CHARGE 0x03

#define SCHG_CHGR_CHARGING_FCC 0x260A

#define SCHG_CHGR_PSM_CFG 0x27C0
#define SCHG_CHGR_NORMAL_PSM_MODE 0x0
#define SCHG_CHGR_LOW_PSM_MODE 0x3
/* Mask for bits [5:4] -> 0b00110000 = 0x30 */
#define SCHG_CHGR_PSM_MODE_MASK 0x30
#define SCHG_CHGR_PSM_MODE_SHIFT 4

#define FCC_3A_STEP_50MA 0x3C
#define FCC_DISABLE 0x8c
#define EN_DEBUG_ACCESS_SNK 0x1B
#define EN_DEBUG_ACCESS_SRC 0x01
#define EN_SWITCHER_DAM_500 0x05

#define PMIC_PD_NEGOTIATION_FLAG	0x7E7C
#define SKIP_PORT_RESET			0x08

#define PMIC0_SLAVE_ID			0
#define SDAM16_MEM_030			0x7F5E
#define PMIC0_SDAM16_MEM_030		((PMIC0_SLAVE_ID << 16) | SDAM16_MEM_030)
#define SDAM16_OS_TYPE_MASK		0x01	/* Bit 0: OSType */
#define SDAM16_BOOT_REASON_MASK		0x30	/* Bits 5:4: ADSP boot reason */
#define SDAM16_INIT_MASK		(SDAM16_BOOT_REASON_MASK | SDAM16_OS_TYPE_MASK)
#define OS_TYPE_BOOTLOADER		0x00
#define BOOT_REASON_FRESHBOOT		0x00

/*
 * SDAM15_MEM_061 (SPMI address 0x7E7D) - SetMaxPwrReq_BattSts register
 * Bit 6 - AVOID_PD_RESET
 */
#define SDAM15_MEM_061_ADDR	0x7E7D
#define AVOID_PD_RESET	BIT(6)

#define SDAM15_CHG_LIMIT_ENABLE_ADDR	0x7E73
#define SDAM15_TARGET_SOC_ADDR		0x7E75
#define SDAM15_DELTA_SOC_ADDR		0x7E76

/*
 * SDAM15_MEM_038 to SDAM15_MEM_041 (SPMI addresses 0x7E66 - 0x7E69)
 * store the negotiated USB-C PD contract from miniPD / ADSP.
 */
#define SDAM15_PD_DATA_BASE_ADDR	0x7E66
#define SDAM15_PD_DATA_SIZE		4
#define PD_SYNC_FMAP_REGION		"RW_PD_SYNC"
#define PD_SYNC_DATA_MAGIC		0x50445359 /* "PDSY" */

struct pd_sync_sdam_data {
	uint32_t magic;
	uint8_t sdam_regs[SDAM15_PD_DATA_SIZE];
} __packed;

/* Minimum safe SoC (%) for off-mode/low-battery charge limiting; must be well above the
 * EC critical battery threshold (~5%) so the device can always boot to OS.
 */
#define BATT_MIN_CHG_LIMIT_PERCENTAGE 20
#define BATT_FULL_PERCENTAGE          100

static const uint8_t smb_slave_ids[] = {
	SMB1_SLAVE_ID,
	SMB2_SLAVE_ID,
};
_Static_assert(CONFIG_MAINBOARD_SMB_COUNT <= ARRAY_SIZE(smb_slave_ids),
	       "CONFIG_MAINBOARD_SMB_COUNT exceeds smb_slave_ids[]");

enum chg_limit_enable {
	CHG_LIMIT_DISABLE,
	CHG_LIMIT_ENABLE,
};

#define DELAY_CHARGING_APPLET_MS 2000 /* 2sec */
#define CHARGING_RAIL_STABILIZATION_DELAY_MS 30000 /* 15sec */
#define DELAY_CHARGING_ACTIVE_LB_MS 4000 /* 4sec */
#define AC_DISCONNECT_DEBOUNCE_MS 2000 /* 2sec */
#define ICURR_READ_RETRY_COUNT 10
#define ICURR_READ_RETRY_DELAY_MS 500 /* 10 * 500ms = 5000ms total window */

enum charging_status {
	CHRG_DISABLE,
	CHRG_ENABLE,
};

static struct sdam_config {
uint32_t addr;
uint8_t mask;
uint8_t value;
} default_sdam_config[] = {
	{PMIC_PD_NEGOTIATION_FLAG, SKIP_PORT_RESET, 0},
	{SDAM15_MEM_061_ADDR, AVOID_PD_RESET, 0},
	{PMIC0_SDAM16_MEM_030, SDAM16_INIT_MASK, (BOOT_REASON_FRESHBOOT << 4) | OS_TYPE_BOOTLOADER},
#if CONFIG(DAM_SINK_SENSOR_Z1_OPTIMIZATION)
	{PMIC_SDAM3_PSI_VARIANT_MAJOR, 0xFF, PMIC_PSI_WORKAROUND_ENABLE},
#endif
};

/*
 * Initialize SDAM to default values at boot
 */
void init_sdam_config(void)
{
	printk(BIOS_INFO, "Initializing SDAM config at boot\n");
	size_t count = ARRAY_SIZE(default_sdam_config);
	for (size_t i = 0; i < count; i++)
		spmi_rmw8(default_sdam_config[i].addr, default_sdam_config[i].mask,
				default_sdam_config[i].value);
}

/*
 * Check if the SMBxxxx charger has transitioned from trickle/pre-charge
 * into fast charge mode (BATFET closed and FCC loop engaged).
 */
bool is_fast_charge_ready(void)
{
	for (size_t i = 0; i < CONFIG_MAINBOARD_SMB_COUNT; i++) {
		int status = spmi_read8_safe(SPMI_ADDR(smb_slave_ids[i],
						     SCHG_CHGR_STATUS_REG));
		if (status >= 0 &&
		    (status & CHGR_STATUS_MASK) == CHGR_STATUS_FAST_CHARGE)
			return true;
	}
	return false;
}

/*
 * Configures target charger to Normal PSM mode.
 *
 * slave_id: Raw slave ID of the target SMB (e.g., SMB1_SLAVE_ID or SMB2_SLAVE_ID)
 */
static void smb_config_normal_psm(uint8_t slave_id)
{
	uint32_t reg_addr = ((uint32_t)slave_id << 16) | SCHG_CHGR_PSM_CFG;
	uint8_t reg_val = (SCHG_CHGR_NORMAL_PSM_MODE << SCHG_CHGR_PSM_MODE_SHIFT);

	spmi_rmw8(reg_addr, SCHG_CHGR_PSM_MODE_MASK, reg_val);
}

/*
 * Configures target charger to Low-Power PSM mode.
 *
 * slave_id: Raw slave ID of the target SMB (e.g., SMB1_SLAVE_ID or SMB2_SLAVE_ID)
 */
static void smb_config_low_power_psm(uint8_t slave_id)
{
	uint32_t reg_addr = ((uint32_t)slave_id << 16) | SCHG_CHGR_PSM_CFG;
	uint8_t reg_val = (SCHG_CHGR_LOW_PSM_MODE << SCHG_CHGR_PSM_MODE_SHIFT);

	spmi_rmw8(reg_addr, SCHG_CHGR_PSM_MODE_MASK, reg_val);
}

static void smb_enter_low_power_psm_at_poweroff(void)
{
	/* Shutdown: low power sequence */
	for (size_t i = 0; i < CONFIG_MAINBOARD_SMB_COUNT; i++)
		smb_config_low_power_psm(smb_slave_ids[i]);
}

static void smb_enter_normal_power_psm_at_offmode(void)
{
	/* Off-mode: charging sequence */
	for (size_t i = 0; i < CONFIG_MAINBOARD_SMB_COUNT; i++)
		smb_config_normal_psm(smb_slave_ids[i]);
}

static int get_battery_icurr_ma(void)
{
	int icurr = 0;

	for (int retry = 0; retry < ICURR_READ_RETRY_COUNT; retry++) {
		/* Read battery i-current value from SMBxxx */
		for (size_t i = 0; i < CONFIG_MAINBOARD_SMB_COUNT; i++) {
			mdelay(5);
			icurr = spmi_read8_safe(SPMI_ADDR(smb_slave_ids[i], SCHG_CHGR_CHARGING_FCC));
			if (icurr > 0)
				break;
		}

		/* Valid charging current detected */
		if (icurr > 0)
			break;

		/* Transient drop to zero: wait before next retry */
		if (retry < ICURR_READ_RETRY_COUNT - 1) {
			printk(BIOS_DEBUG, "Transient zero icurr (retry %d/%d)\n",
			       retry + 1, ICURR_READ_RETRY_COUNT);
			mdelay(ICURR_READ_RETRY_DELAY_MS);
		}
	}

	/* Final safety: if failed (still negative) to read SMB registers, treat as 0 */
	if (icurr < 0) {
		printk(BIOS_ERR, "Critical: Failed to read SMB registers\n");
		icurr = 0;
	}

	icurr *= 50;
	return icurr;
}

static void clear_ec_manual_poweron_event(void)
{
	const uint64_t manual_pwron_event_mask =
		(EC_HOST_EVENT_MASK(EC_HOST_EVENT_POWER_BUTTON) |
		EC_HOST_EVENT_MASK(EC_HOST_EVENT_LID_OPEN));
	google_chromeec_clear_events_b(manual_pwron_event_mask);
}

static int detect_ec_manual_poweron_event(void)
{
	const uint64_t manual_pwron_event_mask =
		(EC_HOST_EVENT_MASK(EC_HOST_EVENT_POWER_BUTTON) |
		EC_HOST_EVENT_MASK(EC_HOST_EVENT_LID_OPEN));
	uint64_t events = google_chromeec_get_events_b();

	if (!!(events & manual_pwron_event_mask))
		return 1;

	return 0;
}

static void clear_ac_unplug_event(void)
{
	const uint64_t ac_unplug_event =
		EC_HOST_EVENT_MASK(EC_HOST_EVENT_AC_DISCONNECTED);
	google_chromeec_clear_events_b(ac_unplug_event);
}

/*
 * Detect an AC unplug event with optional software debouncing.
 *
 * @param debounce  If true, filter out transient power-state fluctuations
 *                  using a millisecond-resolution stopwatch.
 * @return 1 if AC is unplugged (and debounced, if enabled), 0 otherwise.
 */
int detect_ac_unplug_event(bool debounce)
{
	static const long ac_disconnect_debounce_ms = AC_DISCONNECT_DEBOUNCE_MS;
	static struct stopwatch unplug_event_sw;
	static int debounce_in_progress = 0;
	static int event_verified = 0;

	const uint64_t ac_unplug_event_mask =
		EC_HOST_EVENT_MASK(EC_HOST_EVENT_AC_DISCONNECTED);
	uint64_t events = google_chromeec_get_events_b();

	/* Get the raw, instantaneous state of the hardware */
	int ac_currently_unplugged = !!(events & ac_unplug_event_mask);

	/* Path 1: Raw evaluation */
	if (!debounce) {
		/* Clear state tracking in case we toggle between raw/debounced modes */
		debounce_in_progress = 0;
		event_verified = 0;
		return ac_currently_unplugged;
	}

	/* Path 2: Debounced evaluation */
	if (ac_currently_unplugged) {
		if (event_verified)
			return 1;

		if (!debounce_in_progress) {
			stopwatch_init_msecs_expire(&unplug_event_sw, ac_disconnect_debounce_ms);
			debounce_in_progress = 1;
			return 0;
		} else {
			if (stopwatch_expired(&unplug_event_sw)) {
				debounce_in_progress = 0;
				event_verified = 1;
				return 1;
			}
			return 0;
		}
	} else {
		debounce_in_progress = 0;
		event_verified = 0;
		return 0;
	}
}

void clear_pending_ec_events(void)
{
	if (!CONFIG(EC_GOOGLE_CHROMEEC))
		return;

	/* Reset AC-unplug detection state and lightbar status before entering loop */
	clear_ac_unplug_event();
	/* clear any pending power button press and lid open event */
	clear_ec_manual_poweron_event();
}

/*
 * Provides visual feedback via the LEDs and clears the AC unplug
 * event to acknowledge the transition into a charging state.
 */
static void indicate_charging_status(void)
{
	/* Turn on LEDs to alert user of power state change */
	if (CONFIG(EC_GOOGLE_CHROMEEC_LED_CONTROL)) {
		google_chromeec_lightbar_on();
		mdelay(DELAY_CHARGING_ACTIVE_LB_MS);
	}

	/* Clear the event to prevent re-triggering in the next iteration */
	clear_ac_unplug_event();
}

/*
 * Signals the Chrome EC to register the final off-mode heartbeat
 * and initiates the AP power-off sequence.
 *
 * Input: bool skip_heartbeat - if true then wake immediately after shutdown
 *                              depending upon charger attached state.
 */
static void chromeec_finalize_and_poweroff(bool skip_heartbeat)
{
	/* Turn on the lightbar, as the charging applet may have turned it off */
	if (CONFIG(EC_GOOGLE_CHROMEEC_LED_CONTROL))
		google_chromeec_lightbar_on();

	smb_enter_low_power_psm_at_poweroff();
	if (!skip_heartbeat)
		google_chromeec_offmode_heartbeat();
	google_chromeec_ap_poweroff();
}

void launch_charger_applet(enum boot_mode_t boot_mode)
{
	if (!CONFIG(EC_GOOGLE_CHROMEEC))
		return;

	static const long charging_enable_timeout_ms = CHARGING_RAIL_STABILIZATION_DELAY_MS;
	struct stopwatch sw;
	bool has_crossed_threshold = false;
	bool skip_heartbeat = false;

	printk(BIOS_INFO, "Inside %s. Initiating charging\n", __func__);

	smb_enter_normal_power_psm_at_offmode();

	stopwatch_init_msecs_expire(&sw, charging_enable_timeout_ms);

	while (!get_battery_icurr_ma()) {
		if (detect_ec_manual_poweron_event()) {
			printk(BIOS_INFO, "Exiting charging applet to boot to OS\n");
			do_board_reset();
		}

		/* Relying on debounce logic before bailing out */
		if (detect_ac_unplug_event(true)) {
			printk(BIOS_INFO, "Issuing power-off due to charger disconnection.\n");
			indicate_charging_status();
			chromeec_finalize_and_poweroff(skip_heartbeat);
		}

		if (stopwatch_expired(&sw)) {
			printk(BIOS_WARNING, "Charging not enabled %ld ms. Abort.\n",
					charging_enable_timeout_ms);
			/*
			 * If firmware-based charging fails to enable within the timeout,
			 * do not simply return, as this leaves IPs uninitialized and
			 * causes a boot hang. Instead, issue a shutdown if not charging.
			 */
			printk(BIOS_INFO, "Issuing power-off.\n");
			if (detect_ac_unplug_event(false))
				indicate_charging_status();

			if (boot_mode == LB_BOOT_MODE_LOW_BATTERY_CHARGING)
				skip_heartbeat = true;

			chromeec_finalize_and_poweroff(skip_heartbeat);
		}
		mdelay(200);
	}
	printk(BIOS_INFO, "Charging ready after %lld ms\n", stopwatch_duration_msecs(&sw));

	do {
		/* Add static delay before reading the charging applet pre-requisites */
		mdelay(DELAY_CHARGING_APPLET_MS);

		/*
		 * Issue a shutdown if not charging.
		 */
		if (!get_battery_icurr_ma()) {
			printk(BIOS_INFO, "Issuing power-off due to change in charging state.\n");
			if (detect_ac_unplug_event(false))
				indicate_charging_status();
			skip_heartbeat = true;
			chromeec_finalize_and_poweroff(skip_heartbeat);
		}

		/*
		 * Exit the charging loop in the event of lid open or power
		 * button press.
		 *
		 * Reset the device to ensure a fresh boot to OS.
		 * This is required to avoid any kind of tear-down due to ADSP-lite
		 * being loaded and need some clean up before loading ADSP firmware by
		 * linux kernel.
		 */
		if (detect_ec_manual_poweron_event()) {
			printk(BIOS_INFO, "Exiting charging applet to boot to OS\n");
			do_board_reset();
		}

		/* Issue a shutdown in the event of temperature trip */
		qcom_tsens_monitor_all(&has_crossed_threshold);
		if (has_crossed_threshold) {
			printk(BIOS_INFO, "Issuing power-off due to temperature trip.\n");
			chromeec_finalize_and_poweroff(skip_heartbeat);
		}
	} while (true);
}

/*
 * Enable PMC8380F GPIO07 & GPIO09 for parallel charging.
 */
void configure_parallel_charging(void)
{
	if (!CONFIG(MAINBOARD_SUPPORTS_PARALLEL_CHARGING))
		return;

	bool level = CONFIG(MAINBOARD_PARALLEL_CHARGING_ACTIVE_LOW);

	printk(BIOS_INFO, "Configure parallel charging support\n");
	pmic_gpio_output(PMIC_F_SLAVE_ID, PMIC_F_GPIO_07, level);
	pmic_gpio_output(PMIC_F_SLAVE_ID, PMIC_F_GPIO_09, level);
}

/*
 * Configure debug access port to support source and sink modes.
 */
void configure_debug_access_port(void)
{
	if (!CONFIG(HAVE_DEBUG_ACCESS_PORT_SOURCE_SINK))
		return;

	printk(BIOS_INFO, "Enable support of source and sink modes for debug access port\n");
	spmi_write8(SMBx_SCHG_TYPE_C_TYPE_C_DEBUG_ACCESS_SRC_CFG(CONFIG_DAP_SMB_SLAVE_ID),
			 EN_DEBUG_ACCESS_SRC);
	spmi_write8(SMBx_SCHG_TYPE_C_TYPE_C_DEBUG_ACCESS_SNK_CFG(CONFIG_DAP_SMB_SLAVE_ID),
			 EN_DEBUG_ACCESS_SNK);
	spmi_write8(SMBx_SCHG_TYPE_C_SUSPEND_LEGACY_CHARGERS(CONFIG_DAP_SMB_SLAVE_ID),
			 EN_SWITCHER_DAM_500);
}

/*
 * Late configuration for parallel charging.
 */
void configure_parallel_charging_late(void)
{
	if (!CONFIG(MAINBOARD_PARALLEL_CHARGING_ACTIVE_LOW))
		return;

	gpio_output(GPIO_PARALLEL_CHARGING_CFG, 1);
}

/*
 * Enable charging w/ 1A Icurrent supply at max.
 */
void enable_slow_battery_charging(void)
{
	printk(BIOS_INFO, "Use slow charging without fast charge support\n");
	for (size_t i = 0; i < CONFIG_MAINBOARD_SMB_COUNT; i++) {
		uint8_t sid = smb_slave_ids[i];
		/* Configure FCC and enable charging */
		spmi_write8(SPMI_ADDR(sid, SCHG_CHGR_MAX_FAST_CHARGE_CURRENT_CFG),
			    FCC_3A_STEP_50MA);

		/* Set pre-charge current to 1A so recovery completes quickly */
		spmi_write8(SPMI_ADDR(sid, SCHG_CHGR_PRE_CHARGE_CURRENT_CFG),
			    PRE_CHARGE_CURRENT_250MA_STEP_50MA);

		spmi_write8(SPMI_ADDR(sid, SCHG_CHGR_CHARGING_ENABLE_CMD),
			    CHRG_ENABLE);
	}
}

/*
 * Disable charging.
 */
void disable_slow_battery_charging(void)
{
	printk(BIOS_INFO, "Disable slow charge support\n");
	for (size_t i = 0; i < CONFIG_MAINBOARD_SMB_COUNT; i++) {
		uint8_t sid = smb_slave_ids[i];
		spmi_write8(SPMI_ADDR(sid, SCHG_CHGR_CHARGING_ENABLE_CMD),
			    CHRG_DISABLE);
		spmi_write8(SPMI_ADDR(sid, SCHG_CHGR_MAX_FAST_CHARGE_CURRENT_CFG),
			    FCC_DISABLE);
	}
}

/*
 * Instruct ADSP to skip type-c port resets
 */
static void adsp_skip_port_reset(void)
{
	uint8_t flags = (uint8_t)spmi_read8(PMIC_PD_NEGOTIATION_FLAG);
	spmi_write8(PMIC_PD_NEGOTIATION_FLAG, flags | SKIP_PORT_RESET);
	printk(BIOS_INFO, "Configured ADSP to avoid port resets\n");
}

/*
 * Configure battery charge limits in SDAM for ADSP charging applet.
 * Queries current charge limit thresholds from the EC via host command.
 */
static void configure_charge_limit_sdam(void)
{
	struct ec_response_charge_control resp;

	/* Default to disabled so stale SDAM state is always cleared on early return */
	spmi_write8(SDAM15_CHG_LIMIT_ENABLE_ADDR, CHG_LIMIT_DISABLE);

	if (!CONFIG(EC_GOOGLE_CHROMEEC))
		return;

	if (google_chromeec_get_charge_control(&resp) != 0)
		return;

	if (resp.mode != CHARGE_CONTROL_NORMAL ||
	    resp.sustain_soc.lower < BATT_MIN_CHG_LIMIT_PERCENTAGE ||
	    resp.sustain_soc.lower > resp.sustain_soc.upper ||
	    resp.sustain_soc.upper >= BATT_FULL_PERCENTAGE)
		return;

	uint8_t lower = (uint8_t)resp.sustain_soc.lower;
	uint8_t upper = (uint8_t)resp.sustain_soc.upper;

	spmi_write8(SDAM15_TARGET_SOC_ADDR, upper);
	spmi_write8(SDAM15_DELTA_SOC_ADDR, upper - lower);
	spmi_write8(SDAM15_CHG_LIMIT_ENABLE_ADDR, CHG_LIMIT_ENABLE);
}

/*
 * Check if valid (non-zero) PD contract data is present in SDAM (0x7E66 - 0x7E69).
 */
bool is_pd_sync_sdam_data_valid(void)
{
	bool has_nonzero = false;

	for (size_t i = 0; i < SDAM15_PD_DATA_SIZE; i++) {
		int val = spmi_read8_safe(SDAM15_PD_DATA_BASE_ADDR + i);
		if (val < 0) {
			printk(BIOS_ERR, "Failed to read SDAM register 0x%x\n",
			       (unsigned int)(SDAM15_PD_DATA_BASE_ADDR + i));
			return false;
		}
		if (val != 0)
			has_nonzero = true;
	}

	return has_nonzero;
}

/*
 * Restore negotiated PD contract data from the RW_PD_SYNC FMAP region
 * in SPI flash into SDAM (0x7E66 - 0x7E69).
 */
void restore_pd_sync_sdam_data(void)
{
	struct pd_sync_sdam_data saved_data;
	bool has_nonzero = false;

	if (fmap_read_area(PD_SYNC_FMAP_REGION, &saved_data, sizeof(saved_data)) !=
	    sizeof(saved_data)) {
		printk(BIOS_WARNING, "Failed to read PD sync SDAM data from %s\n",
		       PD_SYNC_FMAP_REGION);
		return;
	}

	if (saved_data.magic != PD_SYNC_DATA_MAGIC) {
		printk(BIOS_DEBUG, "No valid PD sync SDAM data in %s (magic=0x%08x)\n",
		       PD_SYNC_FMAP_REGION, saved_data.magic);
		return;
	}

	for (size_t i = 0; i < SDAM15_PD_DATA_SIZE; i++) {
		if (saved_data.sdam_regs[i] != 0)
			has_nonzero = true;
	}

	if (!has_nonzero) {
		printk(BIOS_DEBUG, "Saved PD sync SDAM data in %s is zero; skipping restore\n",
		       PD_SYNC_FMAP_REGION);
		return;
	}

	for (size_t i = 0; i < SDAM15_PD_DATA_SIZE; i++)
		spmi_write8(SDAM15_PD_DATA_BASE_ADDR + i, saved_data.sdam_regs[i]);

	printk(BIOS_INFO, "Restored PD sync SDAM data (%02x %02x %02x %02x) from %s\n",
	       saved_data.sdam_regs[0], saved_data.sdam_regs[1],
	       saved_data.sdam_regs[2], saved_data.sdam_regs[3],
	       PD_SYNC_FMAP_REGION);
}

/*
 * Save negotiated PD contract data from SDAM (0x7E66 - 0x7E69) to the
 * RW_PD_SYNC FMAP region in SPI flash.
 */
void save_pd_sync_sdam_data(void)
{
	struct pd_sync_sdam_data new_data = {
		.magic = PD_SYNC_DATA_MAGIC,
	};
	struct pd_sync_sdam_data cur_data;

	for (size_t i = 0; i < SDAM15_PD_DATA_SIZE; i++) {
		int val = spmi_read8_safe(SDAM15_PD_DATA_BASE_ADDR + i);
		if (val < 0) {
			printk(BIOS_ERR, "Failed to read SDAM register 0x%x\n",
			       (unsigned int)(SDAM15_PD_DATA_BASE_ADDR + i));
			return;
		}
		new_data.sdam_regs[i] = (uint8_t)val;
	}

	if (fmap_read_area(PD_SYNC_FMAP_REGION, &cur_data, sizeof(cur_data)) == sizeof(cur_data) &&
	    !memcmp(&cur_data, &new_data, sizeof(new_data))) {
		printk(BIOS_DEBUG, "PD sync SDAM data unchanged in %s\n", PD_SYNC_FMAP_REGION);
		return;
	}

	if (fmap_overwrite_area(PD_SYNC_FMAP_REGION, &new_data, sizeof(new_data)) !=
	    sizeof(new_data)) {
		printk(BIOS_ERR, "Failed to save PD sync SDAM data to %s\n", PD_SYNC_FMAP_REGION);
		return;
	}

	printk(BIOS_INFO, "Saved PD sync SDAM data (%02x %02x %02x %02x) to %s\n",
	       new_data.sdam_regs[0], new_data.sdam_regs[1],
	       new_data.sdam_regs[2], new_data.sdam_regs[3],
	       PD_SYNC_FMAP_REGION);
}

/*
 * Enable fast battery charging with ADSP support.
 *
 * This function loads ADSP firmware and configures fast charging.
 */
void enable_fast_battery_charging(void)
{
	adsp_skip_port_reset();
	configure_charge_limit_sdam();

	/* Load ADSP firmware first */
	adsp_fw_load();

	/* Bring up LPASS/QDSP6 (ADSP) for ADSP-dependent charging support */
	if (lpass_bring_up() != CB_SUCCESS) {
		printk(BIOS_ERR, "LPASS bring-up failed; skipping fast charging.\n");
	}
}

bool is_low_power_boot_with_charger(void)
{
	bool ret = false;
	enum boot_mode_t boot_mode = get_boot_mode();
	if ((boot_mode == LB_BOOT_MODE_LOW_BATTERY_CHARGING) ||
	    (boot_mode == LB_BOOT_MODE_OFFMODE_CHARGING) ||
	    (boot_mode == LB_BOOT_MODE_RTC_WAKE))
		ret = true;

	return ret;
}

bool platform_get_battery_soc_information(uint32_t *batt_pct)
{
	if (!CONFIG(EC_GOOGLE_CHROMEEC))
		return false;

	if (google_chromeec_read_batt_state_of_charge(batt_pct))
		return false;

	return true;
}

void configure_avoid_pd_reset(void)
{
	spmi_rmw8(SDAM15_MEM_061_ADDR, AVOID_PD_RESET, AVOID_PD_RESET);
}
