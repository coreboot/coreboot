/* SPDX-License-Identifier: BSD-2-Clause-Patent */
/* Copyright (c) 2021 - 2023, Ampere Computing LLC. All rights reserved. */

#ifndef SOC_AMPERE_ALTRA_PCIE_H
#define SOC_AMPERE_ALTRA_PCIE_H

#include <stdbool.h>
#include <stdint.h>
#include <types.h>

/*
 * PCIe root complexes of Ampere Altra, ported from edk2-platforms
 * AmpereAltraPkg (Drivers/PcieInitPei, Library/Ac01PcieLib). Only socket 0
 * is supported.
 *
 * Altra has 4 root complexes of type A (RCA0-3, up to 4 root ports, x16) and
 * 4 of type B (RCB0-3 = root complex 4-7, up to 8 root ports, 2x x8).
 * Altra Max only has type A root complexes. Root port n is device n + 1 on
 * bus 0 of the root complex; the host bridge is device 0.
 */

#define AC01_MAX_RC			8
#define AC01_MAX_RCA			4
#define AC01_MAX_PCIE_PER_RCA		4
#define AC01_MAX_PCIE_PER_RCB		8

/* Link widths in lanes and link speeds as a bit mask, as used by the EDK2 code */
#define LINK_WIDTH_NONE			0
#define LINK_WIDTH_X2			2
#define LINK_WIDTH_X4			4
#define LINK_WIDTH_X8			8
#define LINK_WIDTH_X16			16

#define LINK_SPEED_NONE			0
#define LINK_SPEED_GEN1			BIT(0)
#define LINK_SPEED_GEN2			BIT(1)
#define LINK_SPEED_GEN3			BIT(2)
#define LINK_SPEED_GEN4			BIT(3)

#define PRESET_INVALID			0xFF

/* ASPM support advertised by the root ports, see pcie_aspm in chip.h */
#define PCIE_ASPM_L0S			BIT(0)
#define PCIE_ASPM_L1			BIT(1)

/* Bifurcation (device map) modes */
enum ac01_devmap {
	DEVMAP_MODE1 = 0,	/* x16 / x8 */
	DEVMAP_MODE2,		/* x8 x8 / x4 x4 */
	DEVMAP_MODE3,		/* x8 x4 x4 / x4 x2 x2 */
	DEVMAP_MODE4,		/* x4 x4 x4 x4 / x2 x2 x2 x2 */
};

enum ac01_rc_type {
	RC_TYPE_A,
	RC_TYPE_B,
};

/* Limited link speed errata of early Altra steppings */
#define PCIE_ERRATA_SPEED1		BIT(0)

struct ac01_pcie {
	uintptr_t csr_base;		/* controller CSR block */
	uint8_t max_gen;		/* LINK_SPEED_* */
	uint8_t max_width;		/* LINK_WIDTH_* */
	uint8_t dev_num;		/* device number on bus 0 */
	bool active;			/* enabled by the bifurcation */
	bool link_up;
	bool hotplug;			/* hot plug capable slot */
};

struct ac01_rc {
	uintptr_t csr_base;
	uintptr_t host_bridge_base;
	uintptr_t serdes_base;
	uintptr_t ecam_base;
	uint64_t mmio_base;		/* 64-bit MMIO window */
	uint64_t mmio_size;
	uint64_t mmio32_base;		/* 32-bit MMIO window */
	uint64_t mmio32_size;
	struct ac01_pcie pcie[AC01_MAX_PCIE_PER_RCB];
	uint8_t max_pcie;		/* number of controllers */
	enum ac01_rc_type type;
	uint8_t id;			/* 0-7 */
	enum ac01_devmap devmap_low;
	enum ac01_devmap devmap_high;	/* type B only: root ports 4-7 */
	bool active;
	uint16_t segment;		/* PCI segment number reported to the OS */
	uint32_t flags;			/* PCIE_ERRATA_* */
	uint8_t aspm;			/* PCIE_ASPM_* */
	uint8_t preset_gen3[AC01_MAX_PCIE_PER_RCB];
	uint8_t preset_gen4[AC01_MAX_PCIE_PER_RCB];
};

extern struct ac01_rc ac01_rcs[AC01_MAX_RC];

/* Configure the root complexes from the board settings and train the links. */
struct soc_ampere_altra_config;
void ac01_pcie_init(const struct soc_ampere_altra_config *config);

/* pcie_phy.c: initialize the PHY (SerDes) of a root complex. Return 0 on success. */
int ac01_pcie_phy_init(uintptr_t phy_base);

/* pcie_core.c */
int ac01_pcie_setup_rc(struct ac01_rc *rc, int only_pcie);
void ac01_pcie_post_setup(void);

/*
 * Mainboard hook to drive PERST# of the slot behind root port idx of the root
 * complex (asserted: reset the endpoint). Returns true if PERST# changed to
 * the requested state, so that the caller can skip the reset delays. The
 * default does nothing and returns false, for boards without PERST# control.
 */
bool mb_pcie_perst(const struct ac01_rc *rc, unsigned int idx, bool asserted);

#endif
