/* SPDX-License-Identifier: GPL-2.0-only */

#include <amdblocks/acpimmio.h>
#include <gpio.h>
#include "backplane.h"

bool titanite_full_nvme_strap(void)
{
	/* FPGA v023+ drives GPIO6. Touch only controls, preserving W1C status. */
	uint8_t *control = acpimmio_gpio0 + GPIO_6 * sizeof(uint32_t) + 2;
	uint8_t saved = read8(control);

	write8(control, saved & ~(GPIO_OUTPUT_ENABLE >> 16)); /* Input: clear output enable. */
	bool high = gpio_get(GPIO_6);
	write8(control, saved);
	return high;
}
