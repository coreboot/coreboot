/* SPDX-License-Identifier: GPL-2.0-only */

#ifndef __DRIVERS_TOUCH_DEV_ILITEK_H__
#define __DRIVERS_TOUCH_DEV_ILITEK_H__

#include "chip.h"

/* ILI2901A HID-I2C touchscreen configuration. */
static const struct drivers_intel_touch_config ilitek_touch_config = {
	.sensor_dev_name = "ILI2901A Touch Screen Device",
	.dev_hidi2c = {
		.hid				= "ILIT2901",
		.cid				= "PNP0C50",
		.intf.hidi2c.addr		= 0x41,
		.intf.hidi2c.descriptor_address	= 0x0001,
		.intf.hidi2c.interrupt_delay_value	= 100,	/* unit: 10 usec (i.e. 1 ms) */
		.intf.hidi2c.max_frame_size_value	= 128,
		/* Keep connection_speed unset to preserve platform default. */
	},
};

#endif /* __DRIVERS_TOUCH_DEV_ILITEK_H__ */
