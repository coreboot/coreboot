/* SPDX-License-Identifier: GPL-2.0-only */

#include <boot/coreboot_tables.h>
#include <bootstate.h>
#include <console/console.h>
#include <delay.h>
#include <ec/google/chromeec/ec.h>
#include <framebuffer_info.h>
#include <option.h>
#include <timer.h>

/*
 * A RO-to-RW sysjump clears EC_MEMMAP_SWITCHES. switch_init() republishes
 * it and then sets EC_MEMMAP_SWITCHES_VERSION from HOOK_INIT. A read before
 * that returns 0, which looks like a closed lid.
 */
#define EC_SWITCHES_PUBLISH_TIMEOUT_MS 2000
#define EC_SWITCHES_POLL_MS 10

static bool lid_is_open(void)
{
	struct stopwatch sw;

	stopwatch_init_msecs_expire(&sw, EC_SWITCHES_PUBLISH_TIMEOUT_MS);
	while (!google_chromeec_get_switches_version()) {
		if (stopwatch_expired(&sw)) {
			printk(BIOS_WARNING,
			       "EC switch state not published; skipping lid shutdown\n");
			return true;
		}
		mdelay(EC_SWITCHES_POLL_MS);
	}

	return !!(google_chromeec_get_switches() & EC_SWITCH_LID_OPEN);
}

static void chromeec_lid_shutdown(void *unused)
{
	const struct lb_framebuffer *fb;

	if (!get_uint_option("lid_shutdown", CONFIG(EC_GOOGLE_CHROMEEC_LID_SHUTDOWN)))
		return;

	/* Lid open: continue boot. */
	if (lid_is_open())
		return;

	fb = get_lb_framebuffer();

	/*
	 * Shut down if there is no framebuffer yet, or the active display is
	 * not an external one (clamshell panel only). Keep running when an
	 * external display is attached so lid-closed + HDMI/DP still works.
	 */
	if (fb && fb->flags.has_external_display)
		return;

	printk(BIOS_INFO, "Lid closed, no external display: powering off.\n");
	google_chromeec_ap_poweroff();
}

BOOT_STATE_INIT_ENTRY(BS_PAYLOAD_LOAD, BS_ON_ENTRY, chromeec_lid_shutdown, NULL);
