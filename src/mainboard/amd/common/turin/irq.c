/* SPDX-License-Identifier: GPL-2.0-only */

#include <amdblocks/acpi.h>
#include <amdblocks/amd_pci_util.h>
#include <soc/amd_pci_int_defs.h>

/* Shared board routing, including UART1 on APIC IRQ 14. */
static const struct fch_irq_routing fch_irq_map[] = {
	{ PIRQ_A,	0x0a,		0x10 },
	{ PIRQ_B,	0x0b,		0x11 },
	{ PIRQ_C,	0x0b,		0x12 },
	{ PIRQ_D,	0x0a,		0x13 },
	{ PIRQ_E,	0x0a,		0x14 },
	{ PIRQ_F,	0x0b,		0x15 },
	{ PIRQ_G,	0x0b,		0x16 },
	{ PIRQ_H,	0x0a,		0x17 },
	{ PIRQ_SCI,	ACPI_SCI_IRQ,	ACPI_SCI_IRQ },
	{ PIRQ_GPIO,	0x07,		0x07 },
	{ PIRQ_I2C0,	0x0a,		0x0a },
	{ PIRQ_I2C1,	0x0b,		0x0b },
	{ PIRQ_I2C2,	0x0e,		0x0c },
	{ PIRQ_I2C3,	0x0f,		0x0d },
	{ PIRQ_UART0,	0x04,		0x03 },
	{ PIRQ_UART1,	0x03,		0x0e },
	{ PIRQ_I2C4,	0x05,		0x16 },
	{ PIRQ_I2C5,	0x06,		0x17 },
	{ PIRQ_UART2,	0x04,		0x05 },
	{ PIRQ_UART3,	0x03,		0x0f },
	/* The MISC registers are not interrupt numbers */
	{ PIRQ_MISC,	0xfa,		0x00 },
	{ PIRQ_MISC0,	0x91,		0x00 },
	{ PIRQ_HPET_L,	0x00,		0x00 },
	{ PIRQ_HPET_H,	0x00,		0x00 },
};

const struct fch_irq_routing *mb_get_fch_irq_mapping(size_t *length)
{
	*length = ARRAY_SIZE(fch_irq_map);
	return fch_irq_map;
}
