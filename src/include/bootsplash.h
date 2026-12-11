/* SPDX-License-Identifier: GPL-2.0-only */

#ifndef __BOOTSPLASH_H__
#define __BOOTSPLASH_H__

#include <boot/coreboot_tables.h>
#include <types.h>

enum bootsplash_type {
	/* Indicates a low battery bootsplash logo. */
	BOOTSPLASH_LOW_BATTERY,
	/* Indicates a Main OEM defined bootsplash logo for center of the splash screen. */
	BOOTSPLASH_CENTER,
	/* Indicates an optional OEM defined bootsplash logo for footer of the splash screen. */
	BOOTSPLASH_FOOTER,
	/* Indicates a off-mode charging bootsplash logo. */
	BOOTSPLASH_OFF_MODE_CHARGING,

	/* It's used to determine the total number of bootsplash types. */
	BOOTSPLASH_MAX_NUM,
};

enum bootsplash_text_type {
	/* Indicates a bootsplash text message appear at the center of the screen. */
	BOOTSPLASH_TEXT_CENTER,
	/* Indicates a bootsplash text message appear at the footer of the screen. */
	BOOTSPLASH_TEXT_FOOTER,

	/* It's used to determine the total number of bootsplash types. */
	BOOTSPLASH_TEXT_MAX_NUM,
};

/**
 * Sets up the framebuffer with the bootsplash.jpg from cbfs.
 * Returns 0 on success
 * CB_ERR on cbfs errors
 * and >0 on jpeg errors.
 */
void set_bootsplash(unsigned char *framebuffer, unsigned int x_resolution,
		    unsigned int y_resolution, unsigned int bytes_per_line,
		    unsigned int fb_resolution);

/*
 * Specifies the vertical alignment for the splash screen image.
 *
 * Visual Guide (representing the display area and the [LOGO]):
 *
 * Each option dictates the vertical placement of the splash image
 * within the display's height.
 */
enum fw_splash_vertical_alignment {
	/*
	 * The splash image is centered vertically `(Y-axis - logo_height)/2` on the screen.
	 * The center of the [LOGO] aligns with the vertical center of the screen.
	 *
	 * +---------------+
	 * |               |
	 * |               |
	 * |    [LOGO]     |  <-- Vertically Centered
	 * |               |
	 * |               |
	 * +---------------+
	 */
	FW_SPLASH_VALIGNMENT_CENTER = 0,

	/*
	 * The splash image is aligned to the top edge of the screen.
	 *
	 * +---------------+
	 * |    [LOGO]     |  <-- Top Aligned
	 * |               |
	 * |               |
	 * |               |
	 * |               |
	 * +---------------+
	 */
	FW_SPLASH_VALIGNMENT_TOP = 1,

	/*
	 * The splash image is aligned to the bottom edge of the screen.
	 *
	 * +---------------+
	 * |               |
	 * |               |
	 * |               |
	 * |               |
	 * |    [LOGO]     |  <-- Bottom Aligned
	 * +---------------+
	 */
	FW_SPLASH_VALIGNMENT_BOTTOM = 2,

	/*
	 * The splash image is placed in the vertical middle `(Y-axis/2)` of the screen
	 * (without considering the `logo height`). This means the TOP EDGE of the
	 * [LOGO] aligns with the screen's vertical midpoint line.
	 *
	 * +---------------+
	 * | (Upper Half)  |
	 * |               |
	 * |    [LOGO]     | <-- [LOGO] aligns at Middle of the Y-axis
	 * |               |
	 * | (Lower Half)  |
	 * +---------------+
	 *
	 * Note: The distinction between CENTER and MIDDLE is relevant as in for MIDDLE
	 * alignment, it ignores the logo height (i.e., the logo's top edge is placed
	 * at the screen's Y-midpoint). CENTER alignment, by contrast, would place
	 * the geometrical center of the logo at the screen's Y-midpoint.
	 */
	FW_SPLASH_VALIGNMENT_MIDDLE = 3,
};

enum fw_splash_horizontal_alignment {
	/*
	 * The splash image is centered horizontally `(X-axis - logo_width)/2` on the screen.
	 * The center of the [LOGO] aligns with the horizontal center of the screen.
	 *
	 * +-----------------+
	 * |      [LOGO]     |
	 * +-----------------+
	 */
	FW_SPLASH_HALIGNMENT_CENTER = 0,

	/*
	 * The splash image is aligned to the left edge of the screen.
	 *
	 * +-----------------+
	 * |[LOGO]           |
	 * +-----------------+
	 */
	FW_SPLASH_HALIGNMENT_LEFT = 1,

	/*
	 * The splash image is aligned to the right edge of the screen.
	 *
	 * +-----------------+
	 * |           [LOGO]|
	 * +-----------------+
	 */
	FW_SPLASH_HALIGNMENT_RIGHT = 2,
};

struct logo_config {
	uintptr_t framebuffer_base;
	uint32_t horizontal_resolution;
	uint32_t vertical_resolution;
	uint32_t bytes_per_scanline;
	enum lb_fb_orientation panel_orientation;
	enum fw_splash_horizontal_alignment halignment;
	enum fw_splash_vertical_alignment valignment;
	uint8_t logo_bottom_margin;
};

/*
 * Calculates the destination coordinates for the logo based on both horizontal and
 * vertical alignment settings.
 */
struct logo_coordinates calculate_logo_coordinates(
	uint32_t horizontal_resolution, uint32_t vertical_resolution,
	uint32_t logo_width, uint32_t logo_height,
	enum fw_splash_horizontal_alignment halignment,
	enum fw_splash_vertical_alignment valignment);
void render_logo_to_framebuffer(struct logo_config *config);
void load_and_convert_bmp_to_blt(uintptr_t *logo, size_t *logo_size,
	uintptr_t *blt, size_t *blt_size, uint32_t *pixel_height, uint32_t *pixel_width,
	enum lb_fb_orientation orientation);
void convert_bmp_to_blt(uintptr_t logo, size_t logo_size,
	uintptr_t *blt, size_t *blt_size, uint32_t *pixel_height, uint32_t *pixel_width,
	enum lb_fb_orientation orientation);
void render_text_to_framebuffer(struct logo_config *config, const char *str,
	enum bootsplash_text_type type);
bool platform_get_splash_text(enum bootsplash_type logo_type, char *msg, size_t msg_max);
bool platform_get_charging_status(void);

/* Mainboard-specific override for logo filenames */
const char *mainboard_bmp_logo_filename(void);
/*
 * Allow platform-specific BMP logo overrides via HAVE_CUSTOM_BMP_LOGO config.
 * For example: Introduce configurable BMP logo for customization on platforms like ChromeOS
 */
const char *bmp_logo_filename(void);
void *bmp_load_logo(size_t *logo_size);
void *bmp_load_logo_by_type(enum bootsplash_type type, size_t *logo_size);
void bmp_release_logo(void);
/*
 * Platform specific callbacks for power-off handling.
 *
 * These callbacks allow the platform to determine if a power-off is
 * necessary due to various reasons, such as low battery detection.
 *
 * Additionally, API to perform platform specific power-off
 */
#if CONFIG(PLATFORM_HAS_LOW_BATTERY_INDICATOR)
bool platform_is_low_battery_shutdown_needed(void);
/*
 * Platform hooks for system shutdown due to critical battery levels.
 * Provides visual feedback via the Lightbar/LEDs and logs the event
 * to non-volatile storage before signaling to cut power.
 */
void platform_handle_emergency_low_battery(void);
#else
static inline bool platform_is_low_battery_shutdown_needed(void) { return false; }
static inline void platform_handle_emergency_low_battery(void) { /* nop */ }
#endif

#if CONFIG(PLATFORM_HAS_SECONDARY_BOOT_INDICATOR_LOGO)
bool platform_use_secondary_logo(void);
#else
static inline bool platform_use_secondary_logo(void) { return false; }
#endif

/*
 * Platform specific callbacks for off-mode bootsplash handling.
 *
 * These callbacks allow the platform to determine if the device
 * has booted in off-mode charging to render the appropriate user
 * notification.
 */
#if CONFIG(PLATFORM_HAS_OFF_MODE_CHARGING_INDICATOR)
/*
 * platform_is_off_mode_charging_active - Check if off-mode charging is required.
 *
 * Returns true if the system should stay in a "charging splash" state
 * instead of performing a full OS boot or a complete power-off.
 */
bool platform_is_off_mode_charging_active(void);
#else
/* Inline fallback for platforms without off-mode charging support */
static inline bool platform_is_off_mode_charging_active(void)
{
	return false;
}
#endif

/*
 * VGA Mode 12h (640x480 with 16 colors):
 * As per page 13 of https://www.phatcode.net/res/221/files/vbe20.pdf
 * "Standard VGA mode numbers are 7 bits wide and presently range from 00h to 13h."
 * More details: https://wiki.osdev.org/VGA_Hardware#List_of_register_settings
 */
#define VGA12_WIDTH		640
#define VGA12_HEIGHT		480
#define VGA12_BITMAP_BUFFER_SZ	(VGA12_WIDTH * VGA12_HEIGHT / 8)
#define VGA12_MONO_PLANES	1	/* 1-bit monochrome (black or white) */
#define VGA12_COLOR_PLANES	4	/* 4-bit IRGB planar (16-color VGA Mode 12h) */

/*
 * Specifies the vertical alignment for the romstage firmware updater screen.
 */
enum fw_updater_vertical_alignment {
	/* Vertically centered: (screen_height - img_height) / 2 (default) */
	FW_UPDATER_VALIGNMENT_MIDDLE = 0,
	/* Aligned near top edge, offset by margin */
	FW_UPDATER_VALIGNMENT_TOP = 1,
	/* Aligned near bottom edge, offset by margin */
	FW_UPDATER_VALIGNMENT_BOTTOM = 2,
};

bool render_bmp_to_bitmap_buffer(unsigned char *image_bitmap_buffer,
	size_t bitmap_buffer_size, enum lb_fb_orientation orientation,
	const void *bmp_data, size_t bmp_size, size_t num_planes,
	int *image_width, int *image_height);

void vga12_calculate_logo_position(int img_width, int img_height,
	enum lb_fb_orientation orientation,
	enum fw_updater_vertical_alignment valignment,
	uint8_t margin, int *pos_x, int *pos_y);

void render_text_to_bitmap_buffer(unsigned char *image_bitmap_buffer,
	enum lb_fb_orientation orientation, const char *text_to_render,
	int *image_width, int *image_height);

#endif
