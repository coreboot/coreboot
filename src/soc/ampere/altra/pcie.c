/* SPDX-License-Identifier: BSD-2-Clause-Patent */
/* Copyright (c) 2020 - 2023, Ampere Computing LLC. All rights reserved. */

#include <commonlib/helpers.h>
#include <console/console.h>
#include <soc/addressmap.h>
#include <string.h>
#include "chip.h"
#include "hob.h"
#include "nvparam.h"
#include "pcie.h"
#include "pcie_regs.h"

/*
 * Root complex configuration from the board settings (NVPARAM), port of
 * edk2-platforms AmpereAltraPkg Drivers/PcieInitPei (PcieInitPei.c,
 * RootComplexNVParam.c) for a single socket.
 *
 * Unlike EDK2 there is no setup menu, so all root complexes not disabled by
 * the eFuses are used with the bifurcation derived from the board settings.
 * The PCI segment numbers and the highest link speed come from the devicetree.
 */

struct ac01_rc ac01_rcs[AC01_MAX_RC];

/* coreboot segment groups are 4 bits, see PCI_DEV2SEG() */
#define MAX_SEGMENTS	16

/* Lane allocation of a type A root complex that asks for automatic bifurcation */
#define LANE_CFG_AUTO_BIFURCATION	0x0a
#define LANE_CFG_X4_X4_X4_X4		0x02020202

/* Transmitter presets P0 to P10 are defined, 11 to 15 are reserved */
#define MAX_PRESET			10

static const uint64_t csr_base[AC01_MAX_RC] = { AC01_PCIE_CSR_BASE_LIST };
static const uint64_t mmio_base[AC01_MAX_RC] = { AC01_PCIE_MMIO_BASE_LIST };
static const uint64_t mmio32_base[AC01_MAX_RC] = { AC01_PCIE_MMIO32_BASE_1P_LIST };
static const uint64_t mmio32_size[AC01_MAX_RC] = { AC01_PCIE_MMIO32_SIZE_1P_LIST };

static uint8_t max_width_limit(uint8_t width, uint8_t limit)
{
	return width ? MIN(width, limit) : limit;
}

/*
 * Derive the width of the root ports start..start + 3 from the device map
 * (bifurcation) mode, see RootComplexNVParam.c for the tables.
 */
static void set_bifurcation(struct ac01_rc *rc, unsigned int start, enum ac01_devmap devmap)
{
	struct ac01_pcie *p = &rc->pcie[start];
	const bool a = rc->type == RC_TYPE_A;

	if (a && p[0].max_width == LINK_WIDTH_X16) {
		p[1].max_width = LINK_WIDTH_X4;
		p[2].max_width = LINK_WIDTH_X8;
		p[3].max_width = LINK_WIDTH_X4;
	}
	if (!a && p[0].max_width == LINK_WIDTH_X8) {
		p[1].max_width = LINK_WIDTH_X2;
		p[2].max_width = LINK_WIDTH_X4;
		p[3].max_width = LINK_WIDTH_X2;
	}

	switch (devmap) {
	case DEVMAP_MODE2:
		p[0].max_width = max_width_limit(p[0].max_width, a ? LINK_WIDTH_X8 : LINK_WIDTH_X4);
		p[1].active = false;
		p[2].max_width = max_width_limit(p[2].max_width, a ? LINK_WIDTH_X8 : LINK_WIDTH_X4);
		p[2].active = true;
		p[3].active = false;
		break;
	case DEVMAP_MODE3:
		p[0].max_width = max_width_limit(p[0].max_width, a ? LINK_WIDTH_X8 : LINK_WIDTH_X4);
		p[1].active = false;
		p[2].max_width = max_width_limit(p[2].max_width, a ? LINK_WIDTH_X4 : LINK_WIDTH_X2);
		p[2].active = true;
		p[3].max_width = max_width_limit(p[3].max_width, a ? LINK_WIDTH_X4 : LINK_WIDTH_X2);
		p[3].active = true;
		break;
	case DEVMAP_MODE4:
		for (unsigned int i = 0; i < 4; i++) {
			p[i].max_width = max_width_limit(p[i].max_width,
							 a ? LINK_WIDTH_X4 : LINK_WIDTH_X2);
			p[i].active = true;
		}
		break;
	case DEVMAP_MODE1:
	default:
		p[0].max_width = max_width_limit(p[0].max_width, a ? LINK_WIDTH_X16 : LINK_WIDTH_X8);
		p[1].active = false;
		p[2].active = false;
		p[3].active = false;
		break;
	}
}

static enum ac01_devmap default_devmap(const struct ac01_pcie *p)
{
	if (p[1].active)
		return DEVMAP_MODE4;
	if (p[3].active)
		return DEVMAP_MODE3;
	if (p[2].active)
		return DEVMAP_MODE2;
	return DEVMAP_MODE1;
}

/*
 * Lane allocation: one byte per root port, bits 3:0 encode the width as
 * 1 << value (0: disabled), bits 7:4 are reserved. Root ports of type A
 * support x4 to x16 (2-4), the ones of type B x2 to x8 (1-3).
 */
static void apply_lane_cfg(struct ac01_rc *rc, unsigned int start, unsigned int count,
			   uint32_t cfg)
{
	const uint8_t min = rc->type == RC_TYPE_A ? 2 : 1;
	const uint8_t max = rc->type == RC_TYPE_A ? 4 : 3;

	for (unsigned int i = 0; i < count; i++) {
		const uint8_t width = (cfg >> (i * 8)) & 0xf;
		struct ac01_pcie *p = &rc->pcie[start + i];

		if (width >= min && width <= max) {
			p->max_width = 1 << width;
			p->active = true;
		} else {
			if (width)
				printk(BIOS_WARNING, "PCIe: root complex %u: invalid lane "
				       "allocation %u of root port %u\n", rc->id, width, start + i);
			p->max_width = LINK_WIDTH_NONE;
			p->active = false;
		}
	}
}

/*
 * The first root port of the 4 (root port 0, and 4 of type B) has to be
 * enabled whenever one of the others is, the bifurcation is derived from it.
 */
static void check_first_root_port(struct ac01_rc *rc, unsigned int start)
{
	struct ac01_pcie *p = &rc->pcie[start];

	if (p[0].active || !(p[1].active || p[2].active || p[3].active))
		return;

	printk(BIOS_WARNING, "PCIe: root complex %u: root port %u has no lanes allocated, "
	       "enabling it\n", rc->id, start);
	p[0].active = true;
}

static void get_lane_allocation(struct ac01_rc *rc)
{
	uint32_t param, cfg;

	if (rc->type == RC_TYPE_A) {
		if (rc->id < AC01_MAX_RCA)
			param = NV_SI_RO_BOARD_S0_RCA0_CFG + rc->id * NV_PARAM_ENTRYSIZE;
		else
			param = NV_SI_RO_BOARD_S0_RCA4_CFG +
				(rc->id - AC01_MAX_RCA) * NV_PARAM_ENTRYSIZE;
	} else {
		/* Two entries per type B root complex: root ports 0-3 and 4-7 */
		param = NV_SI_RO_BOARD_S0_RCB0_LO_CFG +
			(rc->id - AC01_MAX_RCA) * 2 * NV_PARAM_ENTRYSIZE;
	}

	if (nvparam_get(param, &cfg)) {
		printk(BIOS_WARNING, "PCIe: root complex %u: no lane allocation\n", rc->id);
		cfg = 0;
	}

	/*
	 * EDK2 tries x4 x4 x4 x4 first and then retrains the links with the
	 * bifurcation that matches the endpoints, which isn't implemented.
	 */
	if (rc->type == RC_TYPE_A && cfg == LANE_CFG_AUTO_BIFURCATION) {
		printk(BIOS_WARNING, "PCIe: root complex %u: automatic bifurcation is not "
		       "supported, using x4 x4 x4 x4\n", rc->id);
		cfg = LANE_CFG_X4_X4_X4_X4;
	}

	apply_lane_cfg(rc, 0, AC01_MAX_PCIE_PER_RCA, cfg);
	check_first_root_port(rc, 0);

	if (rc->type == RC_TYPE_B) {
		if (nvparam_get(param + NV_PARAM_ENTRYSIZE, &cfg)) {
			printk(BIOS_WARNING, "PCIe: root complex %u: no lane allocation of "
			       "root ports 4-7\n", rc->id);
			cfg = 0;
		}
		apply_lane_cfg(rc, 4, AC01_MAX_PCIE_PER_RCB - 4, cfg);
		check_first_root_port(rc, 4);
	}

	bool any = false;
	for (unsigned int i = 0; i < rc->max_pcie; i++)
		any |= rc->pcie[i].active;
	if (!any && rc->active) {
		printk(BIOS_INFO, "PCIe: root complex %u: no lanes allocated, disabling it\n",
		       rc->id);
		rc->active = false;
	}
}

/*
 * A Gen3 preset is a single value, a Gen4 preset holds the preset of the
 * downstream port in bits 3:0 and the one of the upstream port in bits 7:4.
 */
static bool preset_valid(uint8_t preset, bool gen4)
{
	if (!gen4)
		return preset <= MAX_PRESET;

	return (preset & 0xf) <= MAX_PRESET && (preset >> 4) <= MAX_PRESET;
}

static void set_presets(const struct ac01_rc *rc, uint8_t *preset, unsigned int start,
			uint32_t val, bool gen4)
{
	if (!val)
		return;

	for (unsigned int i = 0; i < 4; i++) {
		const uint8_t p = (val >> (i * 8)) & 0xff;

		if (!preset_valid(p, gen4)) {
			printk(BIOS_WARNING, "PCIe: root complex %u: invalid Gen%u preset "
			       "0x%x of root port %u\n", rc->id, gen4 ? 4u : 3u, p,
			       start + i);
			continue;
		}

		preset[start + i] = p;
	}
}

static void get_presets(struct ac01_rc *rc, bool gen4)
{
	uint8_t *preset = gen4 ? rc->preset_gen4 : rc->preset_gen3;
	const bool altra = ac01_is_altra();
	uint32_t param, val;

	memset(preset, PRESET_INVALID, AC01_MAX_PCIE_PER_RCB);

	if (rc->type == RC_TYPE_B) {
		/* Two entries per type B root complex: root ports 0-3 and 4-7 */
		param = gen4 ? NV_SI_RO_BOARD_S0_RCB0A_TXRX_G4PRESET
			     : NV_SI_RO_BOARD_S0_RCB0A_TXRX_G3PRESET;
		param += (rc->id - AC01_MAX_RCA) * 2 * NV_PARAM_ENTRYSIZE;
	} else if (rc->id < AC01_MAX_RCA) {
		if (altra)
			param = gen4 ? NV_SI_RO_BOARD_S0_RCA0_TXRX_G4PRESET
				     : NV_SI_RO_BOARD_S0_RCA0_TXRX_G3PRESET;
		else
			param = gen4 ? NV_SI_RO_BOARD_MQ_S0_RCA0_TXRX_G4PRESET
				     : NV_SI_RO_BOARD_MQ_S0_RCA0_TXRX_G3PRESET;
		param += rc->id * NV_PARAM_ENTRYSIZE;
	} else {
		if (altra)
			param = gen4 ? NV_SI_RO_BOARD_S0_RCA4_TXRX_G4PRESET
				     : NV_SI_RO_BOARD_S0_RCA4_TXRX_G3PRESET;
		else
			param = gen4 ? NV_SI_RO_BOARD_MQ_S0_RCA4_TXRX_G4PRESET
				     : NV_SI_RO_BOARD_MQ_S0_RCA4_TXRX_G3PRESET;
		param += (rc->id - AC01_MAX_RCA) * NV_PARAM_ENTRYSIZE;
	}

	if (!nvparam_get(param, &val))
		set_presets(rc, preset, 0, val, gen4);

	if (rc->type == RC_TYPE_B && !nvparam_get(param + NV_PARAM_ENTRYSIZE, &val))
		set_presets(rc, preset, 4, val, gen4);
}

static void get_max_speed(struct ac01_rc *rc, uint8_t max_gen)
{
	/* Speed errata of early Altra steppings, per root port 0-3 (and 4-7) */
	static const uint8_t errata_devmap3[4] = {
		LINK_SPEED_GEN4, LINK_SPEED_GEN4, LINK_SPEED_GEN1, LINK_SPEED_GEN1
	};
	static const uint8_t errata_gen1[4] = {
		LINK_SPEED_GEN1, LINK_SPEED_GEN1, LINK_SPEED_GEN1, LINK_SPEED_GEN1
	};
	const uint8_t *errata = NULL;

	if (rc->flags & PCIE_ERRATA_SPEED1) {
		if (rc->type == RC_TYPE_B || rc->devmap_low == DEVMAP_MODE4)
			errata = errata_gen1;
		else if (rc->devmap_low == DEVMAP_MODE3)
			errata = errata_devmap3;
	}

	for (unsigned int i = 0; i < rc->max_pcie; i++) {
		uint8_t gen = max_gen;

		if (errata)
			gen = MIN(gen, errata[i % 4]);
		rc->pcie[i].max_gen = rc->pcie[i].active ? gen : LINK_SPEED_NONE;
	}
}

static void parse_board_settings(struct ac01_rc *rc, uint8_t max_gen)
{
	const struct ac01_platform_info *info = ac01_platform_info();

	if (info) {
		if (info->rc_disable_mask[0] & BIT(rc->id))
			rc->active = false;

		if (ac01_is_altra() &&
		    (info->ahbc_id[0] == 0x20100 || info->ahbc_id[0] == 0x21100))
			rc->flags |= PCIE_ERRATA_SPEED1;
	}

	get_presets(rc, false);
	get_presets(rc, true);
	get_lane_allocation(rc);

	rc->devmap_low = default_devmap(&rc->pcie[0]);
	set_bifurcation(rc, 0, rc->devmap_low);
	if (rc->type == RC_TYPE_B) {
		rc->devmap_high = default_devmap(&rc->pcie[4]);
		set_bifurcation(rc, 4, rc->devmap_high);
	}

	get_max_speed(rc, max_gen);
}

/*
 * The PCI segment numbers of the root complexes, unique and in 0-15. 0 is a
 * valid segment, but as the segments are unique, a devicetree table of only
 * zeros (the default) can't be a valid assignment and means not set.
 */
static void get_segments(const struct soc_ampere_altra_config *config,
			 uint8_t segment[AC01_MAX_RC])
{
	uint16_t used = 0;
	bool set = false;

	for (unsigned int i = 0; config && i < AC01_MAX_RC; i++) {
		if (config->pcie_segment[i])
			set = true;
	}

	for (unsigned int i = 0; i < AC01_MAX_RC; i++) {
		segment[i] = set ? config->pcie_segment[i] : i;
		if (segment[i] >= MAX_SEGMENTS || used & BIT(segment[i]))
			die("PCIe: invalid segment %u of root complex %u\n", segment[i], i);
		used |= BIT(segment[i]);
	}
}

/* The highest link speed (LINK_SPEED_*) from the PCIe generation in the devicetree */
static uint8_t get_max_gen(const struct soc_ampere_altra_config *config)
{
	const uint8_t gen = config ? config->pcie_max_gen : 0;

	if (gen > 4)
		printk(BIOS_ERR, "PCIe: invalid maximum generation %u\n", gen);
	if (gen < 1 || gen > 4)
		return LINK_SPEED_GEN4;

	return 1 << (gen - 1);
}

static void build_root_complex_data(const struct soc_ampere_altra_config *config)
{
	const bool altra = ac01_is_altra();
	const uint8_t max_gen = get_max_gen(config);
	uint8_t segment[AC01_MAX_RC];

	get_segments(config, segment);

	if (ac01_active_sockets() > 1)
		printk(BIOS_WARNING, "PCIe: only the root complexes of socket 0 are supported\n");

	for (unsigned int i = 0; i < AC01_MAX_RC; i++) {
		struct ac01_rc *rc = &ac01_rcs[i];

		memset(rc, 0, sizeof(*rc));
		rc->id = i;
		rc->active = true;
		rc->csr_base = csr_base[i];
		rc->host_bridge_base = rc->csr_base + HB_CSR_OFFSET;
		rc->serdes_base = rc->csr_base + SERDES_CSR_OFFSET;
		rc->ecam_base = rc->csr_base + AC01_PCIE_ECAM_OFFSET;
		rc->mmio_base = mmio_base[i];
		rc->mmio_size = AC01_PCIE_MMIO_SIZE;
		rc->mmio32_base = mmio32_base[i];
		rc->mmio32_size = mmio32_size[i];
		rc->type = (altra && i >= AC01_MAX_RCA) ? RC_TYPE_B : RC_TYPE_A;
		rc->max_pcie = rc->type == RC_TYPE_B ? AC01_MAX_PCIE_PER_RCB : AC01_MAX_PCIE_PER_RCA;
		rc->segment = segment[i];
		if (config)
			rc->aspm = config->pcie_aspm[i] & (PCIE_ASPM_L0S | PCIE_ASPM_L1);

		for (unsigned int p = 0; p < rc->max_pcie; p++) {
			rc->pcie[p].csr_base = rc->csr_base + PCIE0_CSR_OFFSET + p * PCIE_CSR_SIZE;
			rc->pcie[p].dev_num = p + 1;
			rc->pcie[p].hotplug = config && (config->pcie_hotplug_ports[i] & BIT(p));
		}

		parse_board_settings(rc, max_gen);

		printk(BIOS_DEBUG, "PCIe: root complex %u (%c): %s, ECAM 0x%lx, segment %u, "
		       "devmap 0x%x/0x%x\n", i, rc->type == RC_TYPE_A ? 'A' : 'B',
		       rc->active ? "enabled" : "disabled", rc->ecam_base, rc->segment,
		       rc->devmap_low, rc->devmap_high);
		for (unsigned int p = 0; p < rc->max_pcie; p++) {
			if (rc->pcie[p].active)
				printk(BIOS_DEBUG, "PCIe:   root port %u: x%u, max speed 0x%x\n",
				       p, rc->pcie[p].max_width, rc->pcie[p].max_gen);
		}
	}
}

void ac01_pcie_init(const struct soc_ampere_altra_config *config)
{
	build_root_complex_data(config);

	for (unsigned int i = 0; i < AC01_MAX_RC; i++) {
		struct ac01_rc *rc = &ac01_rcs[i];

		if (!rc->active)
			continue;

		if (ac01_pcie_setup_rc(rc, -1)) {
			printk(BIOS_ERR, "PCIe: root complex %u: initialization failed\n", i);
			rc->active = false;
		}
	}

	ac01_pcie_post_setup();
}
