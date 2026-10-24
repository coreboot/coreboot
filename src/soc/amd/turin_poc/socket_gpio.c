/* SPDX-License-Identifier: GPL-2.0-only */

#include <amdblocks/acpimmio_map.h>
#include <console/console.h>
#include <device/mmio.h>
#include <soc/gpio.h>
#include <vendorcode/amd/opensil/opensil.h>

/* Reject gaps in the pin map before computing a register address. */
static bool valid_gpio(unsigned int gpio)
{
	switch (gpio) {
	case GPIO_0 ... GPIO_6:
	case GPIO_12 ... GPIO_14:
	case GPIO_16 ... GPIO_17:
	case GPIO_19 ... GPIO_24:
	case GPIO_26 ... GPIO_32:
	case GPIO_40:
	case GPIO_42:
	case GPIO_70:
	case GPIO_74 ... GPIO_76:
	case GPIO_84 ... GPIO_92:
	case GPIO_104 ... GPIO_110:
	case GPIO_113 ... GPIO_126:
	case GPIO_129 ... GPIO_152:
	case GPIO_256 ... GPIO_261:
	case GPIO_264 ... GPIO_266:
		return true;
	default:
		return false;
	}
}

enum cb_err turin_gpio_configure(unsigned int socket, unsigned int gpio,
			       uint8_t mux, uint32_t mask, uint32_t value)
{
	uintptr_t control, iomux;
	uint64_t base;

	if (!valid_gpio(gpio) || mux > AMD_GPIO_MUX_MASK ||
	    (mask & ~(GPIO_PULL_MASK | GPIO_OUTPUT_MASK)) || (value & ~mask)) {
		printk(BIOS_ERR, "GPIO: invalid configuration for socket %u pin %u\n", socket, gpio);
		return CB_ERR;
	}

	if (opensil_get_fch_acpimmio_base(socket, &base) != CB_SUCCESS)
		return CB_ERR;

	/* Turin has one I/O die per socket. Its MMIO allocation is 64 KiB aligned. */
	if (!base || !IS_ALIGNED(base, 64 * KiB) || base > UINTPTR_MAX - 64 * KiB) {
		printk(BIOS_ERR, "GPIO: invalid FCH MMIO base %#llx for socket %u\n", base, socket);
		return CB_ERR;
	}

	if (gpio < AMD_GPIO_FIRST_REMOTE_GPIO_NUMBER) {
		control = base + ACPIMMIO_GPIO0_BANK + gpio * sizeof(uint32_t);
		iomux = base + ACPIMMIO_IOMUX_BANK + gpio;
	} else {
		unsigned int remote = gpio - AMD_GPIO_FIRST_REMOTE_GPIO_NUMBER;

		control = base + ACPIMMIO_REMOTE_GPIO_BANK + remote * sizeof(uint32_t);
		iomux = base + ACPIMMIO_REMOTE_GPIO_BANK + AMD_GPIO_REMOTE_GPIO_MUX_OFFSET +
			remote;
	}

	/* Byte 2 holds pull/output controls. Do not write interrupt/wake W1C bits. */
	uint8_t old = read8p(control + 2);
	write8p(control + 2, (old & ~(mask >> 16)) | (value >> 16));
	write8p(iomux, mux);
	(void)read8p(iomux);
	return CB_SUCCESS;
}
