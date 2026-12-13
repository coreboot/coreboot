/* SPDX-License-Identifier: GPL-2.0-only */

#ifndef MAINBOARD_LENOVO_CRESTLINE_THINKPAD_EC_H
#define MAINBOARD_LENOVO_CRESTLINE_THINKPAD_EC_H

#define THINKPAD_EC_GPE	0x12
#define THINKPAD_EC_WAKE_GPE	0x18

/*
 * GPIO2 is H8SCI# (the Embedded Controller SCI signal).
 * In ICH8, GPI[n] maps to GPE0_STS bit (n + 16), so GPI2 -> GPE0 bit 18
 * (0x12), matching the EC device _GPE value in the DSDT.
 */
#define GPE_EC_SCI	2

#endif /* MAINBOARD_LENOVO_CRESTLINE_THINKPAD_EC_H */
