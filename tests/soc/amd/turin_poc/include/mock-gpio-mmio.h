/* SPDX-License-Identifier: GPL-2.0-only */

#ifndef TEST_TURIN_GPIO_MMIO_H
#define TEST_TURIN_GPIO_MMIO_H

#include <device/mmio.h>

uint8_t gpio_test_read8(uintptr_t addr);
void gpio_test_write8(uintptr_t addr, uint8_t value);

#undef read8p
#undef write8p
#define read8p gpio_test_read8
#define write8p gpio_test_write8

#endif
