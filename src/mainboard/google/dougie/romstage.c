/* SPDX-License-Identifier: GPL-2.0-only */

#include <arch/stages.h>
#include <console/console.h>
#include <device/mmio.h>
#include <reset.h>
#include <soc/aop_common.h>
#include <soc/clock.h>
#include <soc/cpucp.h>
#include <soc/qclib_common.h>
#include <soc/shrm.h>
#include <soc/usb/usb_common.h>
#include <soc/watchdog.h>

/* AOSS_CC_RESET_STATUS bits set by a PMIC warm reset */
#define AOSS_CC_RESET_STATUS_SECURE_WDOG_EXPIRE		BIT(0)
#define AOSS_CC_RESET_STATUS_PMIC_ABNORMAL_RESIN	BIT(6)
#define AOSS_CC_RESET_STATUS_PS_HOLD			BIT(9)

/*
 * A PMIC warm reset (SECURE_WDOG_EXPIRE, PS_HOLD, or RESIN) keeps DDR powered,
 * and QCLib then hangs in DDR init. Turn it into a cold reset through the EC.
 */
static void cold_reset_on_warm_reset(void)
{
	uint32_t reset_status;

	if (!CONFIG(EC_GOOGLE_CHROMEEC))
		return;

	reset_status = read32(&aoss->aoss_cc_reset_status);
	if (!(reset_status &
	      (AOSS_CC_RESET_STATUS_SECURE_WDOG_EXPIRE |
	       AOSS_CC_RESET_STATUS_PMIC_ABNORMAL_RESIN |
	       AOSS_CC_RESET_STATUS_PS_HOLD)))
		return;

	printk(BIOS_NOTICE,
	       "PMIC warm reset detected (0x%x), doing a cold reset\n",
	       reset_status);
	board_reset();
}

static void prepare_usb(void)
{
	/*
	 * Do DWC3 core and phy reset. Kick these resets
	 * off early so they get at least 1ms to settle.
	 */
	reset_usb0();
}

void platform_romstage_main(void)
{
	/* Watchdog must be checked first to avoid erasing watchdog info later. */
	check_wdog();
	cold_reset_on_warm_reset();
	shrm_fw_load_reset();
	cpucp_prepare();
	/* QCLib: DDR init & train */
	qclib_load_and_run();
	aop_fw_load_reset();
	prepare_usb();
}
