/* SPDX-License-Identifier: GPL-2.0-only */

#include <bootstate.h>
#include <device/device.h>
#include <drivers/intel/gma/int15.h>
#include <superio/nuvoton/common/hwm.h>

/* HWM base address, set in devicetree.cb. */
#define HWM_IOBASE		0xa30

/* Only CPUFAN is wired up on this board. */
#define BANK_CPUFAN		2

static const struct nuvoton_fan_curve cpu_fan = {
	.name			= "CPUFAN",
	.bank			= BANK_CPUFAN,
	.source			= NUVOTON_FAN_SOURCE_PECI0,
	.temp			= { 58, 73, 78, 83 },
	.duty			= { 102, 164, 195, 255 },	/* 40, 64, 76, 100% */
	.crit_temp		= 91,
	.crit_duty_en		= 1,
	.crit_duty		= 255,
	.crit_temp_tolerance	= 0,
	.step_up_time		= 40,				/* 4 s */
	.step_down_time		= 40,				/* 4 s */
};

#define NUVOTON_FAN_STOP_VALUE		0x05
#define NUVOTON_FAN_STARTUP_VALUE	0x06
#define NUVOTON_FAN_STOP_TIME		0x07

static void hwm_init(void *unused)
{
	nuvoton_hwm_enable_peci(HWM_IOBASE, 100);
	nuvoton_hwm_enable_peci_calibration(HWM_IOBASE);

	nuvoton_hwm_configure_fan(HWM_IOBASE, &cpu_fan);

	pnp_write_hwm5_index(HWM_IOBASE, NUVOTON_FAN_STOP_VALUE, 0);
	pnp_write_hwm5_index(HWM_IOBASE, NUVOTON_FAN_STARTUP_VALUE, 102);
	pnp_write_hwm5_index(HWM_IOBASE, NUVOTON_FAN_STOP_TIME, 0);
}

BOOT_STATE_INIT_ENTRY(BS_POST_DEVICE, BS_ON_EXIT, hwm_init, NULL);

static void mainboard_enable(struct device *dev)
{
	install_intel_vga_int15_handler(GMA_INT15_ACTIVE_LFP_NONE, GMA_INT15_PANEL_FIT_DEFAULT,
					GMA_INT15_BOOT_DISPLAY_DEFAULT, 0);
}

struct chip_operations mainboard_ops = {
	.enable_dev = mainboard_enable,
};
