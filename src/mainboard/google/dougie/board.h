/* SPDX-License-Identifier: GPL-2.0-only */

#ifndef _COREBOOT_SRC_MAINBOARD_GOOGLE_DOUGIE_BOARD_H_
#define _COREBOOT_SRC_MAINBOARD_GOOGLE_DOUGIE_BOARD_H_

#include <gpio.h>

#define GPIO_EC_AP_INT		GPIO(18)
#define GPIO_GSC_AP_INT		GPIO(104)

/* Display specific gpios */
#define GPIO_PANEL_POWER_ON	GPIO(80)
#define GPIO_PANEL_HPD		GPIO(60)

/* Backlight: PMIC (SPMI SID 2) GPIO6 regulator enable, GPIO7 enable, GPIO8 PWM */
#define BACKLIGHT_PMIC_SID	2
#define BACKLIGHT_PMIC_REG_EN	6
#define BACKLIGHT_PMIC_EN	7
#define BACKLIGHT_PMIC_PWM	8

/* Bottom margin (pixels) of the firmware splash footer logo */
#define SPLASH_LOGO_BOTTOM_MARGIN	200

/* UFS VCC (VREG_L7B_2P5): PM7325 (SPMI SID 1) LDO7, setpoint in mV */
#define UFS_VCC_PMIC_SID	1
#define UFS_VCC_LDO_BASE	0xC700
#define LDO_VSET_LB		0x40
#define LDO_VSET_UB		0x41
#define LDO_VSET_VALID_LB	0x42
#define LDO_VSET_VALID_UB	0x43
#define LDO_VSET_SETTLE_US	1000
#define UFS_VCC_MV		2504

/* Audio amplifier enable */
#define GPIO_AMP_EN		GPIO(32)

/* Secondary MI2S (I2S1) to the audio amplifier */
#define GPIO_AP_MI2S1_BCK	GPIO(106)
#define GPIO_AP_MI2S1_DI	GPIO(107)
#define GPIO_AP_MI2S1_LRCK	GPIO(108)
void setup_chromeos_gpios(void);

#endif /* _COREBOOT_SRC_MAINBOARD_GOOGLE_DOUGIE_BOARD_H_ */
