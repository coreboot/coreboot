/* SPDX-License-Identifier: GPL-2.0-only */

#include <baseboard/gpio.h>
#include <baseboard/panel.h>
#include <bootsplash.h>
#include <console/console.h>
#include <delay.h>
#include <gpio.h>
#include <soc/mt6363.h>

static void mipi_panel_power_on(void)
{
	mt6363_enable_vrf18(true); /* VDD */
	mdelay(3); /* tsVSP */
	gpio_output(GPIO_EN_PP3300_EDP_X, 1); /* AVDD */
	mdelay(2); /* tPON1 */
	gpio_output(GPIO_EN_PPVAR_MIPI_DISP, 1); /* AVEE */
	mdelay(2);
	mdelay(10); /* tRW */
}

static void mipi_panel_reset(void)
{
	gpio_output(GPIO_LCM_RST_1V8_L, 1); /* RESX */
	udelay(150);
	gpio_output(GPIO_LCM_RST_1V8_L, 0);
	udelay(150);
	gpio_output(GPIO_LCM_RST_1V8_L, 1);
	mdelay(10);
}

static struct panel_description sapphire_panels[] = {
	[0x09] = {
		.configure_backlight = configure_backlight,
		.power_on = mipi_panel_power_on,
		.reset = mipi_panel_reset,
		.name = "BOE_NS130069_M00",
		.disp_path = DISP_PATH_DUAL_MIPI,
		.orientation = LB_FB_ORIENTATION_NORMAL,
		/*
		 * Match the kernel pwm-backlight: pwms period 500000 ns
		 * (mt8196-rauru.dtsi), default-brightness-level = 768 ->
		 * brightness-levels[768] = 769, scale 1023.
		 */
		.backlight = { .period_ns = 500000, .level = 769, .max = 1023 },
	},
};

struct panel_description *get_panel_description(void)
{
	uint32_t id = panel_id();
	if (id >= ARRAY_SIZE(sapphire_panels))
		return NULL;

	return &sapphire_panels[id];
}

/* Sapphire uses a single splash logo asset. */
const char *mainboard_bmp_logo_filename(void)
{
	return "cb_logo.bmp";
}
