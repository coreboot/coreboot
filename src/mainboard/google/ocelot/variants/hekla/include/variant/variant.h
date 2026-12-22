/* SPDX-License-Identifier: GPL-2.0-or-later */

#ifndef __VARIANT_VARIANT_H__
#define __VARIANT_VARIANT_H__

#include <stdbool.h>

/*
 * Returns true when the touch panel power pin (EN_TCHSCR_PWR) must be driven
 * on GPP_F08 (board_id < 2, proto/EVT), false when it must be driven on
 * GPP_F22 (board_id >= 2). Shared by the GPIO padbased override (fw_config.c)
 * and the ramstage devicetree override (variant.c) so both stay in sync.
 */
bool hekla_touch_power_uses_f08(void);

#endif /* __VARIANT_VARIANT_H__ */
