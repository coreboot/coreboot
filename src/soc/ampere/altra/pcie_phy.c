/* SPDX-License-Identifier: BSD-2-Clause-Patent */
/* Copyright (c) 2020 - 2021, Ampere Computing LLC. All rights reserved. */

/*
 * PCIe PHY (SerDes) initialization of a root complex.
 *
 * This is a replacement for PciePhyInit() of PciePhyLib.lib, the binary-only
 * library of edk2-platforms AmpereAltraPkg Library/PciePhyLib (now in
 * edk2-non-osi AmpereAltraBinPkg), which Ampere distributes under the
 * BSD-2-Clause-Patent license. It does the same register accesses as the
 * library. The registers are not documented, so they are named after their
 * offsets in the SerDes CSR block.
 *
 * The library also contains register tables for the PHY modes (sds_cfg.o) and
 * a variant that loads the PHY calibration code from SRAM, but PciePhyInit()
 * uses neither of them.
 */

#include <console/console.h>
#include <delay.h>
#include <device/mmio.h>
#include <stdint.h>
#include <types.h>
#include "pcie.h"

#define PHY_REG_0004		0x00004
#define PHY_REG_000C		0x0000c
#define PHY_REG_002C		0x0002c
#define PHY_REG_C000		0x0c000
#define PHY_REG_C100		0x0c100
#define PHY_REG_C104		0x0c104
#define PHY_REG_C10C		0x0c10c
#define PHY_REG_10074		0x10074

/* Four groups of lanes, each with its own register block */
#define PHY_LANE_GROUPS		4
#define PHY_LANE_GROUP(n)	(0x100000 + (n) * 0x40000)
#define PHY_LANE_REG_1C19C	0x1c19c

#define POLL_COUNT		1000
#define POLL_INTERVAL_US	10

/* Log the register accesses like the library */
static uint32_t phy_read(uintptr_t addr)
{
	const uint32_t val = read32p(addr);

	printk(BIOS_SPEW, "PCIE CSR RD: 0x%lX value: 0x%08X\n", addr, val);
	return val;
}

static void phy_write(uintptr_t addr, uint32_t val)
{
	write32p(addr, val);
	printk(BIOS_SPEW, "PCIE CSR WR: 0x%lX value: 0x%08X\n", addr, val);
}

static void phy_update(uintptr_t addr, uint32_t clear, uint32_t set)
{
	phy_write(addr, (phy_read(addr) & ~clear) | set);
}

int ac01_pcie_phy_init(uintptr_t phy)
{
	unsigned int i;

	phy_update(phy + PHY_REG_0004, 0, BIT(0));
	phy_update(phy + PHY_REG_C100, 0, BIT(0));
	phy_update(phy + PHY_REG_C10C, BIT(0), 0);

	for (i = 0; !(phy_read(phy + PHY_REG_C104) & BIT(0)); i++) {
		if (i == POLL_COUNT) {
			printk(BIOS_ERR, "PCIe PHY 0x%lx: register 0xc104 not ready\n", phy);
			return -1;
		}
		udelay(POLL_INTERVAL_US);
	}

	phy_update(phy + PHY_REG_0004, 0, BIT(9));
	phy_update(phy + PHY_REG_0004, 0, BIT(7));
	phy_update(phy + PHY_REG_002C, 0, 0x9);
	phy_update(phy + PHY_REG_10074, 0, 0x3003);
	phy_update(phy + PHY_REG_C000, BIT(0), 0);

	/* Like the library, without a delay between the reads */
	for (i = 0; (phy_read(phy + PHY_REG_000C) & 0xf) != 0xf; i++) {
		if (i == POLL_COUNT) {
			printk(BIOS_ERR, "PCIe PHY 0x%lx: register 0x000c not ready\n", phy);
			return -1;
		}
	}

	for (i = 0; i < PHY_LANE_GROUPS; i++) {
		const uintptr_t reg = phy + PHY_LANE_GROUP(i) + PHY_LANE_REG_1C19C;

		phy_update(reg, BIT(0), 0);
		phy_read(reg);
	}

	return 0;
}
