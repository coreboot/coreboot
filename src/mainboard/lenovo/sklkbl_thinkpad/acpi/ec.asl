/* SPDX-License-Identifier: GPL-2.0-only */

#include "../ec.h"

#define BRIGHTNESS_UP \_SB.PCI0.GFX0.INCB
#define BRIGHTNESS_DOWN \_SB.PCI0.GFX0.DECB
#if CONFIG(BOARD_LENOVO_T560)
#define EC_LENOVO_H8_ALT_FN_F2F3_LAYOUT 1
#else
#define EC_LENOVO_H8_EXTENDED_FN_LAYOUT 1
#endif

Name(\TCRT, 100)
Name(\TPSV, 90)
Name(\FLVL, 0)

#include <ec/lenovo/h8/acpi/ec.asl>
#include <ec/lenovo/h8/acpi/thinkpad_bat_thresholds_b0.asl>
