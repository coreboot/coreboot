/* SPDX-License-Identifier: GPL-2.0-only */

#include <device/mmio.h>
#include <timer.h>

/* Free-running counter in the Versatile Express system registers */
#define VEXPRESS_SYS_24MHZ	0x1000005c
#define TICKS_PER_USEC		24

void timer_monotonic_get(struct mono_time *mt)
{
	static uint32_t last, wraps;
	const uint32_t now = read32p(VEXPRESS_SYS_24MHZ);

	/* The counter has only 32 bits, and wraps after 179 seconds. */
	if (now < last)
		wraps++;
	last = now;

	mono_time_set_usecs(mt, ((uint64_t)wraps << 32 | now) / TICKS_PER_USEC);
}
