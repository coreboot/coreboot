/* SPDX-License-Identifier: GPL-2.0-or-later */

#ifndef _MAINBOARD_LENOVO_S230U_EC_H
#define _MAINBOARD_LENOVO_S230U_EC_H

#define THINKPAD_EC_GPE	23
#define GPE_EC_SCI	7
/* FIXME: check this */
#define GPE_EC_WAKE	13

#if !defined(__ACPI__)
void lenovo_s230u_ec_init(void);

#define ECMM(x) (*((volatile u8 *)(uintptr_t)(CONFIG_EC_BASE_ADDRESS + x)))
#define ec_mm_read(addr) (ECMM(0x100 + addr))
#define ec_mm_write(addr, data) (ECMM(0x100 + addr) = data)
#define ec_mm_set_bit(addr, bit) (ECMM(0x100 + addr) |= 1 << bit)
#define ec_mm_clr_bit(addr, bit) (ECMM(0x100 + addr) &= ~(1 << bit))
#endif

#endif /* _MAINBOARD_LENOVO_S230U_EC_H */
