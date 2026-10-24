/* SPDX-License-Identifier: GPL-2.0-only */

#include <bootstate.h>
#include <console/console.h>
#include <soc/fabric.h>
#include <soc/gpio.h>

static void titanite_gpio_init(void *unused)
{
	if (turin_get_socket_count() <= 1)
		return;

	/* Preserve output state on activity/SGPIO signals and disable their pulls. */
	if (turin_gpio_configure(1, GPIO_4, GPIO_4_IOMUX_SATA_ACT_L,
				 GPIO_PULL_MASK, 0) != CB_SUCCESS ||
	    /* GPIO109 uses mux function 1, pull-up enabled and output low. */
	    turin_gpio_configure(1, GPIO_109, 1, GPIO_PULL_MASK | GPIO_OUTPUT_MASK,
				 GPIO_PULLUP_ENABLE | GPIO_OUTPUT_ENABLE) != CB_SUCCESS ||
	    turin_gpio_configure(1, GPIO_256, GPIO_256_IOMUX_SGPIO0_CLK,
				 GPIO_PULL_MASK, 0) != CB_SUCCESS ||
	    turin_gpio_configure(1, GPIO_257, GPIO_257_IOMUX_SGPIO1_CLK,
				 GPIO_PULL_MASK, 0) != CB_SUCCESS)
		printk(BIOS_WARNING, "Titanite: socket-one GPIO configuration unavailable\n");
}

/* Secondary FCH apertures are allocated during the first silicon initialization phase. */
BOOT_STATE_INIT_ENTRY(BS_DEV_INIT_CHIPS, BS_ON_EXIT, titanite_gpio_init, NULL);
