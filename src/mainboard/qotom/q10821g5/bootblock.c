/* SPDX-License-Identifier: GPL-2.0-only */

#include <bootblock_common.h>
#include <superio/ite/common/ite.h>
#include <superio/ite/it8613e/it8613e.h>

#define GPIO_DEV PNP_DEV(0x2e, IT8613E_GPIO)
#define UART_DEV PNP_DEV(0x2e, IT8613E_SP1)

void bootblock_mainboard_early_init(void)
{
	/*
	 * IT8613E LDN 7 configuration. These are the values the vendor
	 * firmware (AMI QEHL0201.V12) leaves programmed, read back with
	 * superiotool. Only the meanings noted below are documented in
	 * public sources.
	 */
	ite_reg_write(GPIO_DEV, 0x29, 0xd1); /* GPIO set 5 pin selection */
	/*
	 * Bit 0 clear disables FAN_CTL4/PWM4. Bit 7 (3VSBSW#) stays clear,
	 * as on the vendor firmware; S3 resume is verified with it clear.
	 */
	ite_reg_write(GPIO_DEV, 0x2a, 0x00);
	ite_reg_write(GPIO_DEV, 0x2c, 0x03); /* Vendor value */
	ite_reg_write(GPIO_DEV, 0x2d, 0x02); /* Vendor value */

	/* A watchdog armed by the OS must not reset the next boot. */
	ite_kill_watchdog(GPIO_DEV);

	ite_enable_serial(UART_DEV, CONFIG_TTYS0_BASE);
}
