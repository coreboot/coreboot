/* SPDX-License-Identifier: GPL-2.0-only */

#include <bootblock_common.h>
#include <device/pci_ops.h>
#include <northbridge/intel/gm965/gm965.h>
#include <southbridge/intel/common/lpc_def.h>
#include <southbridge/intel/i82801hx/i82801hx.h>
#include "dock.h"

/* Override the default lpc decode ranges */
void mainboard_lpc_decode(void)
{
	/* decode range */
	pci_write_config16(PCI_DEV(0, 0x1f, 0), LPC_IO_DEC, 0x0210);
}

void bootblock_mainboard_early_init(void)
{
	dock_early_init();
}

void mainboard_late_rcba_config(void)
{
	/* Device interrupt pin registers */
	RCBA32(D31IP) = 0x00001230;
	RCBA32(D29IP) = 0x40004321;
	RCBA32(D26IP) = 0x30000021;

	/* PCIe Interrupts, port 5 is only enabled on the T61 and R61 */
	RCBA32(D28IP) = 0x00014321;
	/* HD Audio Interrupt */
	RCBA32(D27IP) = 0x00000002;

	/* dev irq route register */
	RCBA16(D31IR) = 0x1007;
	RCBA16(D30IR) = 0x0076;
	RCBA16(D29IR) = 0x3210;
	RCBA16(D28IR) = 0x7654;
	RCBA16(D27IR) = 0x0010;
	RCBA16(D26IR) = 0x0654;

	/* Set up I/O Trap #3 for 0x800-0x80c (Trap) */
	RCBA64(IOTR3) = 0x000200f0000c0801ULL;
}

void mainboard_get_spd_map(u8 spd_map[4])
{
	spd_map[0] = 0x50;
	spd_map[2] = 0x51;
}
