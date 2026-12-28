/* SPDX-License-Identifier: GPL-2.0-only */

#include <bootsplash.h>
#include <vendorcode/google/chromeos/chromeos.h>

/*
 * Mainboard-specific override for logo filenames.
 * Default implementation returns NULL to signal no override.
 */
__weak const char *mainboard_bmp_logo_filename(void)
{
	return NULL;
}

const char *bmp_logo_filename(void)
{
	/* Check if the mainboard wants to provide a logo */
	const char *mainboard_logo = mainboard_bmp_logo_filename();
	if (mainboard_logo)
		return mainboard_logo;

	if (CONFIG(CHROMEBOOK_PLUS_LOGO) &&
	    (chromeos_device_branded_plus_hard() || chromeos_device_branded_plus_soft()))
		return "cb_plus_logo.bmp";

	return "cb_logo.bmp";
}
