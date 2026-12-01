/* SPDX-License-Identifier: GPL-2.0-only */

#include <gpio.h>
#include <intelblocks/gpio.h>
#include <types.h>

/*
 * GPP_B13 drives PLTRST# as its native function 1 on Alder Lake PCH-P/N as
 * well as on PCH-S. Locking the pad configuration keeps system software from
 * switching the pad to GPIO mode and pulsing it, which would reset a discrete
 * TPM without restarting the measured boot chain. The Tx state is locked as
 * well, so that both PADCFGLOCK and PADCFGLOCKTX report the pad as locked.
 */
static const struct gpio_lock_config pltrst_pad[] = {
	{ .pad = GPP_B13, .lock_action = GPIO_LOCK_FULL,
	  .expected_mode = PAD_CFG0_MODE_NF1 },
};

const struct gpio_lock_config *soc_gpio_lock_config(size_t *num)
{
	*num = ARRAY_SIZE(pltrst_pad);
	return pltrst_pad;
}
