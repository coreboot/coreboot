/* SPDX-License-Identifier: BSD-2-Clause-Patent */
/* Copyright (c) 2020 - 2023, Ampere Computing LLC. All rights reserved. */

#include <commonlib/helpers.h>
#include <console/console.h>
#include <delay.h>
#include <device/mmio.h>
#include <device/pci_def.h>
#include "pcie.h"
#include "pcie_regs.h"
#include "smpro.h"

/*
 * Root complex and PCIe controller (Synopsys DWC) setup. Port of
 * edk2-platforms AmpereAltraPkg Library/Ac01PcieLib/PcieCore.c in the
 * version of the ADLINK firmware (edk2-aadp), which uses a link timeout of
 * 2 ms. PERST# of the slots is board specific, see mb_pcie_perst().
 */

#define BUS_SHIFT		20
#define DEV_SHIFT		15

/* Upper bounds of the capability lists, against loops in broken lists */
#define MAX_CAPABILITIES	((0x100 - 0x40) / 4)
#define MAX_EXT_CAPABILITIES	((0x1000 - 0x100) / 8)

/* Fix for hangs when the bifurcation is programmed right before the PHY init */
#define PHY_INIT_DELAY_MS	100

/* PERST# is held low for this long and the endpoint gets the same time to recover */
#define PERST_DELAY_MS		100

#define MAX_REINIT		3
#define MEMRDY_TIMEOUT_US	10
#define PIPE_CLOCK_TIMEOUT_US	20000
#define LTSSM_TIMEOUT_US	100000
#define EP_LINKUP_TIMEOUT_US	500000
#define LINK_WAIT_INTERVAL_US	50
#define LINK_TRAINING_DELAY_MS	1000

enum link_check {
	LINK_CHECK_SUCCESS = 0,
	LINK_CHECK_FAILED = -1,
	LINK_CHECK_WRONG_PARAMETER = 1,
};

enum pfa_mode {
	PFA_MODE_ENABLE,
	PFA_MODE_CLEAR,
	PFA_MODE_READ,
};

__weak bool mb_pcie_perst(const struct ac01_rc *rc, unsigned int idx, bool asserted)
{
	return false;
}

/* Configuration space of the root port */
static uintptr_t rp_cfg(const struct ac01_rc *rc, unsigned int idx)
{
	return rc->ecam_base + ((uintptr_t)rc->pcie[idx].dev_num << DEV_SHIFT);
}

/* Configuration space of the endpoint, while the secondary bus of the root port is dev_num */
static uintptr_t ep_cfg(const struct ac01_rc *rc, unsigned int idx)
{
	return rc->ecam_base + ((uintptr_t)rc->pcie[idx].dev_num << BUS_SHIFT);
}

static uintptr_t get_capability_base(const struct ac01_rc *rc, unsigned int idx,
				     bool root_port, uint16_t cap_id)
{
	const uintptr_t cfg = root_port ? rp_cfg(rc, idx) : ep_cfg(rc, idx);
	bool extended = false;
	unsigned int ttl = MAX_CAPABILITIES;

	/* The ECAM only supports 32-bit reads */
	if (!((read32p(cfg + PCI_COMMAND) >> 16) & PCI_STATUS_CAP_LIST))
		return 0;

	uint32_t ptr = read32p(cfg + TYPE1_CAP_PTR_REG) & 0xff;

	while (1) {
		if (ptr & 0x3 || ttl-- == 0)
			return 0;

		const uint32_t val = read32p(cfg + ptr);
		const uint32_t id = (ptr < EXT_CAPABILITY_START_BASE) ? (val & 0xff)
								      : (val & 0xffff);
		if (id == cap_id)
			return cfg + ptr;

		if (ptr < EXT_CAPABILITY_START_BASE)
			ptr = (val >> 8) & 0xff;
		else
			ptr = (val >> 20) & 0xfff;

		if (ptr == 0) {
			if (extended)
				return 0;
			extended = true;
			ttl = MAX_EXT_CAPABILITIES;
			ptr = EXT_CAPABILITY_START_BASE;
		}
	}
}

static void configure_equalization(const struct ac01_rc *rc, unsigned int idx)
{
	const uintptr_t related = rp_cfg(rc, idx) + GEN3_RELATED_OFF;
	const uintptr_t eq_control = rp_cfg(rc, idx) + GEN3_EQ_CONTROL_OFF;

	/*
	 * Gen3 and Gen4 use the same (shadowed) registers, selected by
	 * RATE_SHADOW_SEL.
	 */
	for (uint32_t rate = GEN3_DATA_RATE; rate <= GEN4_DATA_RATE; rate++) {
		uint32_t val = read32p(related);
		val = (val & ~RATE_SHADOW_SEL_MASK) | (rate << RATE_SHADOW_SEL_SHIFT);
		write32p(related, val);

		val &= ~EQ_PHASE_2_3_DISABLE;
		val |= RXEQ_REGRDLESS;
		write32p(related, val);

		val = read32p(eq_control);
		val = (val & ~GEN3_EQ_FB_MODE_MASK) | FOM_METHOD;
		val = (val & ~GEN3_EQ_PRESET_VEC_MASK) |
		      (EQ_DEFAULT_PRESET_VECTOR << GEN3_EQ_PRESET_VEC_SHIFT);
		val |= GEN3_EQ_INIT_EVAL;
		write32p(eq_control, val);
	}
}

static void configure_preset_gen3(const struct ac01_rc *rc, unsigned int idx)
{
	const uintptr_t cap = get_capability_base(rc, idx, true, SPCIE_CAPABILITY_ID);
	const uint8_t preset = rc->preset_gen3[idx] == PRESET_INVALID ? DEFAULT_GEN3_PRESET
								     : rc->preset_gen3[idx];

	if (!cap) {
		printk(BIOS_ERR, "PCIE%u.%u: no Secondary PCIe capability\n", rc->id, idx);
		return;
	}

	/* Each register holds the presets of 2 lanes */
	for (unsigned int i = 0; i < rc->pcie[idx].max_width / 2; i++)
		clrsetbits32p(cap + SPCIE_CAP_OFF_0C_REG + i * 4,
			      DSP_TX_PRESET0_MASK | DSP_TX_PRESET1_MASK,
			      preset | preset << DSP_TX_PRESET1_SHIFT);
}

static void configure_preset_gen4(const struct ac01_rc *rc, unsigned int idx)
{
	const uintptr_t cap = get_capability_base(rc, idx, true, PL16G_CAPABILITY_ID);
	const uint8_t preset = rc->preset_gen4[idx] == PRESET_INVALID ? DEFAULT_GEN4_PRESET
								     : rc->preset_gen4[idx];

	if (!cap) {
		printk(BIOS_ERR, "PCIE%u.%u: no Physical Layer 16 GT/s capability\n", rc->id,
		       idx);
		return;
	}

	if (rc->pcie[idx].max_width == LINK_WIDTH_X2) {
		clrsetbits32p(cap + PL16G_CAP_OFF_20H_REG, 0xffff, preset | preset << 8);
		return;
	}

	/* Each register holds the presets of 4 lanes */
	for (unsigned int i = 0; i < rc->pcie[idx].max_width / 4; i++)
		write32p(cap + PL16G_CAP_OFF_20H_REG + i * 4,
			 preset | preset << 8 | preset << 16 | (uint32_t)preset << 24);
}

static void program_host_bridge(const struct ac01_rc *rc)
{
	const uintptr_t hb = rc->host_bridge_base;
	uint32_t val;

	/* Bifurcation */
	if (rc->active) {
		if (rc->type == RC_TYPE_A) {
			if (!smpro_reg_read(hb + HB_RCA_DEV_MAP_REG, &val)) {
				val = (val & ~RCA_DEV_MAP_MASK) | rc->devmap_low;
				smpro_reg_write(hb + HB_RCA_DEV_MAP_REG, val);
			}
		} else {
			if (!smpro_reg_read(hb + HB_RCB_DEV_MAP_REG, &val)) {
				val &= ~(RCB_DEV_MAP_LOW_MASK | RCB_DEV_MAP_HIGH_MASK);
				val |= rc->devmap_low | rc->devmap_high << 4;
				smpro_reg_write(hb + HB_RCB_DEV_MAP_REG, val);
			}
		}
	}

	if (!smpro_reg_read(hb + HB_VENDOR_DEVICE_ID_REG, &val)) {
		const uint32_t device = rc->type == RC_TYPE_A ? AC01_HOST_BRIDGE_DEVICE_ID_RCA
							      : AC01_HOST_BRIDGE_DEVICE_ID_RCB;
		smpro_reg_write(hb + HB_VENDOR_DEVICE_ID_REG,
				device << 16 | AMPERE_PCIE_VENDOR_ID);
	}
}

static void program_root_port_info(const struct ac01_rc *rc, unsigned int idx)
{
	const uintptr_t cfg = rp_cfg(rc, idx);
	const uint32_t device = (rc->type == RC_TYPE_A ? AC01_PCIE_BRIDGE_DEVICE_ID_RCA
						       : AC01_PCIE_BRIDGE_DEVICE_ID_RCB) + idx;

	clrsetbits32p(cfg + TYPE1_CLASS_CODE_REV_ID_REG, 0xffff00ff,
		      DEFAULT_BASE_CLASS_CODE << 24 | DEFAULT_SUB_CLASS_CODE << 16 |
		      DEFAULT_REVISION_ID);
	write32p(cfg + TYPE1_DEV_ID_VEND_ID_REG, device << 16 | AMPERE_PCIE_VENDOR_ID);
}

static uint32_t link_speed_value(uint8_t gen)
{
	switch (gen) {
	case LINK_SPEED_GEN1:
		return MAX_LINK_SPEED_25;
	case LINK_SPEED_GEN2:
		return MAX_LINK_SPEED_50;
	case LINK_SPEED_GEN3:
		return MAX_LINK_SPEED_80;
	default:
		return MAX_LINK_SPEED_160;
	}
}

static void program_link_capabilities(const struct ac01_rc *rc, unsigned int idx)
{
	const uintptr_t cfg = rp_cfg(rc, idx);
	const uint8_t width = rc->pcie[idx].max_width;
	uint32_t link_capable, lanes;

	switch (width) {
	case LINK_WIDTH_X2:
		link_capable = LINK_CAPABLE_X2;
		lanes = 2;
		break;
	case LINK_WIDTH_X4:
		link_capable = LINK_CAPABLE_X4;
		lanes = 4;
		break;
	case LINK_WIDTH_X8:
		link_capable = LINK_CAPABLE_X8;
		lanes = 8;
		break;
	case LINK_WIDTH_X16:
	default:
		link_capable = LINK_CAPABLE_X16;
		lanes = 16;
		break;
	}

	clrsetbits32p(cfg + PORT_LINK_CTRL_OFF, LINK_CAPABLE_MASK,
		      link_capable << LINK_CAPABLE_SHIFT);
	clrsetbits32p(cfg + GEN2_CTRL_OFF, NUM_OF_LANES_MASK, lanes << NUM_OF_LANES_SHIFT);

	/* Only advertise the ASPM states the devicetree enables */
	clrsetbits32p(cfg + PCIE_CAPABILITY_BASE + LINK_CAPABILITIES_REG,
		      CAP_MAX_LINK_WIDTH_MASK | CAP_MAX_LINK_SPEED_MASK | CAP_ASPM_SUPPORT_MASK,
		      lanes << CAP_MAX_LINK_WIDTH_SHIFT |
		      link_speed_value(rc->pcie[idx].max_gen) |
		      (uint32_t)rc->aspm << CAP_ASPM_SUPPORT_SHIFT);

	clrsetbits32p(cfg + PCIE_CAPABILITY_BASE + LINK_CONTROL2_LINK_STATUS2_REG,
		      CAP_TARGET_LINK_SPEED_MASK, link_speed_value(rc->pcie[idx].max_gen));
}

static void mask_completion_timeout(const struct ac01_rc *rc, unsigned int idx, bool mask)
{
	clrsetbits32p(rp_cfg(rc, idx) + AER_CAPABILITY_BASE + UNCORR_ERR_MASK_OFF,
		      CMPLT_TIMEOUT_ERR_MASK, mask ? CMPLT_TIMEOUT_ERR_MASK : 0);
}

static bool enable_its_memory(const struct ac01_rc *rc, unsigned int idx)
{
	const uintptr_t csr = rc->pcie[idx].csr_base;

	clrsetbits32p(csr + CORE_RAM_SHUTDOWN_REG, RAM_SHUTDOWN, 0);

	for (unsigned int i = 0; i < MEMRDY_TIMEOUT_US; i++) {
		if (read32p(csr + CORE_MEM_READY_REG) & MEMORY_READY)
			return true;
		udelay(1);
	}

	return false;
}

static bool enable_axi_pipe_clock(const struct ac01_rc *rc, unsigned int idx)
{
	const uintptr_t csr = rc->pcie[idx].csr_base;

	/* Enable the subsystem clock and release the reset */
	clrsetbits32p(csr + CORE_CLOCK_REG, AXIPIPE, AXIPIPE);
	clrsetbits32p(csr + CORE_RESET_REG, DWC_PCIE_RESET, 0);

	/* There is no indicator for the reset release, wait at least 1 us */
	udelay(1);

	for (unsigned int i = 0; i < PIPE_CLOCK_TIMEOUT_US; i++) {
		if (!(read32p(csr + CORE_LINK_STAT_REG) & PHY_STATUS))
			return true;
		udelay(1);
	}

	return false;
}

static void set_link_timeout(const struct ac01_rc *rc, unsigned int idx, uint32_t ms)
{
	clrsetbits32p(rp_cfg(rc, idx) + AMBA_LINK_TIMEOUT_OFF,
		      LINK_TIMEOUT_PERIOD_DEFAULT_MASK, ms);
}

static void start_link_training(const struct ac01_rc *rc, unsigned int idx, bool start)
{
	clrsetbits32p(rc->pcie[idx].csr_base + CORE_LINK_CTRL_REG, LTSSMENB,
		      start ? LTSSMENB : 0);
}

static void enable_dbi_access(const struct ac01_rc *rc, unsigned int idx, bool enable)
{
	clrsetbits32p(rp_cfg(rc, idx) + MISC_CONTROL_1_OFF, DBI_RO_WR_EN,
		      enable ? DBI_RO_WR_EN : 0);
}

static int setup_controller(struct ac01_rc *rc, unsigned int idx)
{
	const uintptr_t csr = rc->pcie[idx].csr_base;
	const uintptr_t cfg = rp_cfg(rc, idx);

	printk(BIOS_DEBUG, "PCIE%u.%u: initializing controller\n", rc->id, idx);

	/* Put the controller into reset if it isn't already */
	if (!(read32p(csr + CORE_RESET_REG) & DWC_PCIE_RESET)) {
		clrsetbits32p(csr + CORE_RESET_REG, DWC_PCIE_RESET, DWC_PCIE_RESET);
		mdelay(50);
	}

	if (!enable_its_memory(rc, idx)) {
		printk(BIOS_ERR, "PCIE%u.%u: ITS memory is not ready\n", rc->id, idx);
		return -1;
	}

	start_link_training(rc, idx, false);

	/*
	 * Let a config request that got a CRS complete with 0xFFFFFFFF instead of
	 * 0xFFFF0001, as the PCIe specification requires. Otherwise drivers
	 * misbehave on devices that take long to become ready.
	 */
	clrsetbits32p(csr + CORE_BUS_CONTROL_REG, BUS_CTL_CFG_UR_MASK, 0);

	if (!enable_axi_pipe_clock(rc, idx)) {
		printk(BIOS_ERR, "PCIE%u.%u: PIPE clock is not stable\n", rc->id, idx);
		return -1;
	}

	mb_pcie_perst(rc, idx, false);

	enable_dbi_access(rc, idx, true);

	/*
	 * Hot plug capable slots (devicetree), so that an OS can detect an
	 * NVMe inserted later. And the slot power limit.
	 */
	clrsetbits32p(cfg + PCIE_CAPABILITY_BASE + SLOT_CAPABILITIES_REG,
		      SLOT_HPC | SLOT_POWER_LIMIT_VALUE_MASK,
		      (rc->pcie[idx].hotplug ? SLOT_HPC : 0) |
		      SLOT_POWER_LIMIT_75W << SLOT_POWER_LIMIT_VALUE_SHIFT);

	/* DTI for ATS support */
	clrsetbits32p(cfg + DTIM_CTRL0_OFF, DTIM_CTRL0_ROOT_PORT_ID_MASK, 0);

	program_link_capabilities(rc, idx);

	/* Zero byte request handling */
	clrsetbits32p(cfg + FILTER_MASK_2_OFF,
		      CX_FLT_MASK_VENMSG0_DROP | CX_FLT_MASK_VENMSG1_DROP |
		      CX_FLT_MASK_DABORT_4UCPL, 0);
	clrsetbits32p(cfg + AMBA_ORDERING_CTRL_OFF, AX_MSTR_ZEROLREAD_FW, 0);

	/*
	 * Complete config requests that got a CRS (and non-config requests
	 * that got a CA/UR) with OKAY and 0xFFFF0001 / 0xFFFFFFFF.
	 */
	clrsetbits32p(cfg + AMBA_ERROR_RESPONSE_DEFAULT_OFF, AMBA_ERROR_RESPONSE_CRS_MASK,
		      0x2 << AMBA_ERROR_RESPONSE_CRS_SHIFT);

	/* Legacy interrupt: INTA */
	clrsetbits32p(cfg + BRIDGE_CTRL_INT_PIN_INT_LINE_REG, INT_PIN_MASK,
		      IRQ_INT_A << INT_PIN_SHIFT);
	clrsetbits32p(csr + CORE_IRQ_SEL_REG, INTPIN_MASK, IRQ_INT_A << INTPIN_SHIFT);

	if (rc->pcie[idx].max_gen >= LINK_SPEED_GEN2) {
		configure_equalization(rc, idx);
		if (rc->pcie[idx].max_gen >= LINK_SPEED_GEN3) {
			configure_preset_gen3(rc, idx);
			if (rc->pcie[idx].max_gen >= LINK_SPEED_GEN4)
				configure_preset_gen4(rc, idx);
		}
	}

	/* The AMBA link timeout also delays the hot-plug removal in the OS */
	set_link_timeout(rc, idx, 2);

	mask_completion_timeout(rc, idx, true);

	program_root_port_info(rc, idx);

	/* Common clock for downstream */
	clrsetbits32p(cfg + PCIE_CAPABILITY_BASE + LINK_CONTROL_LINK_STATUS_REG,
		      CAP_SLOT_CLK_CONFIG | CAP_COMMON_CLK,
		      CAP_SLOT_CLK_CONFIG | CAP_COMMON_CLK);

	clrsetbits32p(cfg + AUX_CLK_FREQ_OFF, AUX_CLK_FREQ_MASK, AUX_CLK_500MHZ);

	/*
	 * Reset the endpoint, PERST# has to be low for at least 100 ms. On
	 * boards without PERST# control there is nothing to wait for.
	 */
	if (mb_pcie_perst(rc, idx, true)) {
		mdelay(PERST_DELAY_MS);
		if (mb_pcie_perst(rc, idx, false))
			mdelay(PERST_DELAY_MS);
	}

	start_link_training(rc, idx, true);

	enable_dbi_access(rc, idx, false);

	return 0;
}

/*
 * Initialize the root complex, its PHY and all its active controllers, or only
 * controller only_pcie (>= 0) when re-initializing a link.
 */
int ac01_pcie_setup_rc(struct ac01_rc *rc, int only_pcie)
{
	if (only_pcie >= 0)
		return setup_controller(rc, only_pcie);

	printk(BIOS_INFO, "PCIe: initializing root complex %u\n", rc->id);

	program_host_bridge(rc);

	mdelay(PHY_INIT_DELAY_MS);

	if (ac01_pcie_phy_init(rc->serdes_base)) {
		printk(BIOS_ERR, "PCIe: root complex %u: PHY initialization failed\n", rc->id);
		return -1;
	}

	for (unsigned int idx = 0; idx < rc->max_pcie; idx++) {
		if (!rc->pcie[idx].active)
			continue;

		if (setup_controller(rc, idx))
			return -1;
	}

	return 0;
}

static bool link_up_check(const struct ac01_pcie *pcie)
{
	uint32_t link_stat = read32p(pcie->csr_base + CORE_LINK_STAT_REG);

	/* No card present */
	if (!(link_stat & (SMLH_LTSSM_STATE_MASK | PHY_STATUS | SMLH_LINK_UP | RDLH_LINK_UP)))
		return false;

	const uint32_t block_event = read32p(pcie->csr_base + CORE_BLOCK_EVENT_STAT_REG);
	link_stat = read32p(pcie->csr_base + CORE_LINK_STAT_REG);

	return (block_event & LINKUP_MASK) &&
	       ((link_stat & SMLH_LTSSM_STATE_MASK) >> SMLH_LTSSM_STATE_SHIFT) == LTSSM_STATE_L0;
}

static enum link_check link_check(const struct ac01_rc *rc, unsigned int idx,
				  uint8_t ep_max_width, uint8_t ep_max_gen)
{
	const uintptr_t cfg = rp_cfg(rc, idx);
	uint32_t val = read32p(cfg + PCIE_CAPABILITY_BASE + LINK_CAPABILITIES_REG);
	uint32_t rp_width = (val & CAP_MAX_LINK_WIDTH_MASK) >> CAP_MAX_LINK_WIDTH_SHIFT;
	uint32_t rp_gen = val & CAP_MAX_LINK_SPEED_MASK;

	if (!rp_width || !rp_gen) {
		printk(BIOS_DEBUG, "PCIE%u.%u: wrong root port capabilities\n", rc->id, idx);
		return LINK_CHECK_WRONG_PARAMETER;
	}

	if (!ep_max_width || !ep_max_gen) {
		printk(BIOS_DEBUG, "PCIE%u.%u: wrong endpoint capabilities\n", rc->id, idx);
		return LINK_CHECK_FAILED;
	}

	const uint32_t max_width = MIN(rp_width, ep_max_width);
	const uint32_t max_gen = MIN(rp_gen, ep_max_gen);
	const uint32_t link_stat = read32p(rc->pcie[idx].csr_base + CORE_LINK_STAT_REG);

	val = read32p(cfg + PCIE_CAPABILITY_BASE + LINK_CONTROL_LINK_STATUS_REG);
	const uint32_t width = (val & CAP_NEGO_LINK_WIDTH_MASK) >> CAP_NEGO_LINK_WIDTH_SHIFT;
	const uint32_t gen = (val & CAP_LINK_SPEED_MASK) >> CAP_LINK_SPEED_SHIFT;

	printk(BIOS_DEBUG, "PCIE%u.%u: link x%u Gen%u (expected x%u Gen%u), link status 0x%x\n",
	       rc->id, idx, width, gen, max_width, max_gen, link_stat);

	if (width != max_width || gen != max_gen ||
	    (link_stat & (SMLH_LINK_UP | RDLH_LINK_UP)) != (SMLH_LINK_UP | RDLH_LINK_UP))
		return LINK_CHECK_FAILED;

	return LINK_CHECK_SUCCESS;
}

static enum link_check pfa_counter_read(const struct ac01_rc *rc, unsigned int idx,
					uintptr_t ras_des)
{
	static const uint16_t err_ctrl_cfg[] = {
		0x000, 0x001, 0x002, 0x003, 0x004, 0x005, 0x006, 0x007, 0x008, 0x009, 0x00A,
		0x105, 0x106, 0x107, 0x108, 0x109, 0x10A,
		0x200, 0x201, 0x202, 0x203, 0x204, 0x205, 0x206, 0x207,
		0x300, 0x301, 0x302, 0x303, 0x304, 0x305,
		0x400, 0x401,
		0x500, 0x501, 0x502, 0x503, 0x504, 0x505, 0x506, 0x507, 0x508, 0x509, 0x50A,
		0x50B, 0x50C, 0x50D,
	};
	enum link_check ret = LINK_CHECK_SUCCESS;

	for (unsigned int i = 0; i < ARRAY_SIZE(err_ctrl_cfg); i++) {
		const unsigned int group = err_ctrl_cfg[i] >> 8;

		/* Only the common (not per lane) groups, they contain the AER errors */
		if (group == 0 || group == 4)
			continue;

		/* One type A controller handles 4 lanes, one type B controller 2 */
		const uint32_t lane = idx * (rc->type == RC_TYPE_A ? 4 : 2);
		clrsetbits32p(ras_des + EVENT_COUNTER_CONTROL_REG,
			      ECCR_LANE_SEL_MASK | ECCR_GROUP_EVENT_SEL_MASK,
			      lane << ECCR_LANE_SEL_SHIFT |
			      (uint32_t)err_ctrl_cfg[i] << ECCR_GROUP_EVENT_SEL_SHIFT);

		/* Give the counter data register time to update */
		udelay(1);

		const uint32_t count = read32p(ras_des + EVENT_COUNTER_DATA_REG);
		if (count) {
			ret = LINK_CHECK_FAILED;
			printk(BIOS_ERR, "PCIE%u.%u: %u errors, group %u event %u\n", rc->id, idx,
			       count, group, err_ctrl_cfg[i] & 0xff);
		}
	}

	return ret;
}

/* Predictive failure analysis through the RAS D.E.S. event counters */
static enum link_check pfa_command(const struct ac01_rc *rc, unsigned int idx,
				   enum pfa_mode mode)
{
	enum link_check ret = LINK_CHECK_SUCCESS;

	enable_dbi_access(rc, idx, true);

	const uintptr_t ras_des = get_capability_base(rc, idx, true, RAS_DES_CAPABILITY_ID);
	if (!ras_des) {
		printk(BIOS_DEBUG, "PCIE%u.%u: no RAS D.E.S. capability\n", rc->id, idx);
		enable_dbi_access(rc, idx, false);
		return LINK_CHECK_WRONG_PARAMETER;
	}

	switch (mode) {
	case PFA_MODE_ENABLE:
		clrsetbits32p(ras_des + EVENT_COUNTER_CONTROL_REG,
			      ECCR_EVENT_COUNTER_ENABLE_MASK | ECCR_EVENT_COUNTER_CLEAR_MASK,
			      EVENT_COUNTER_ENABLE_ALL);
		break;
	case PFA_MODE_CLEAR:
		clrsetbits32p(ras_des + EVENT_COUNTER_CONTROL_REG,
			      ECCR_EVENT_COUNTER_ENABLE_MASK | ECCR_EVENT_COUNTER_CLEAR_MASK,
			      EVENT_COUNTER_CLEAR_ALL);
		break;
	case PFA_MODE_READ:
		ret = pfa_counter_read(rc, idx, ras_des);
		break;
	}

	enable_dbi_access(rc, idx, false);

	return ret;
}

static bool endpoint_cfg_ready(const struct ac01_rc *rc, unsigned int idx)
{
	for (unsigned int t = 0; t < EP_LINKUP_TIMEOUT_US; t += LINK_WAIT_INTERVAL_US) {
		const uint32_t val = read32p(ep_cfg(rc, idx));
		if (val != 0xFFFF0001 && val != 0xFFFFFFFF)
			return true;
		udelay(LINK_WAIT_INTERVAL_US);
	}

	return false;
}

static void get_endpoint_info(const struct ac01_rc *rc, unsigned int idx, uint8_t *max_width,
			      uint8_t *max_gen)
{
	const uintptr_t bus_reg = rp_cfg(rc, idx) + SEC_LAT_TIMER_SUB_BUS_SEC_BUS_PRI_BUS_REG;

	*max_width = 0;
	*max_gen = 0;

	enable_dbi_access(rc, idx, true);

	/* Temporarily route bus dev_num to the endpoint */
	const uint32_t saved = read32p(bus_reg);
	write32p(bus_reg, (saved & 0xff000000) | 0xff << 16 |
		 (uint32_t)rc->pcie[idx].dev_num << 8 | 0x00);

	if (endpoint_cfg_ready(rc, idx)) {
		const uintptr_t cap = get_capability_base(rc, idx, false, PCIE_CAPABILITY_ID);
		if (!cap) {
			printk(BIOS_ERR, "PCIE%u.%u: endpoint has no PCIe capability\n", rc->id,
			       idx);
		} else {
			const uint32_t val = read32p(cap + LINK_CAPABILITIES_REG);
			*max_width = (val & CAP_MAX_LINK_WIDTH_MASK) >> CAP_MAX_LINK_WIDTH_SHIFT;
			*max_gen = val & CAP_MAX_LINK_SPEED_MASK;
			printk(BIOS_DEBUG, "PCIE%u.%u: endpoint supports x%u Gen%u\n", rc->id,
			       idx, *max_width, *max_gen);

			/* Common clock for upstream */
			clrsetbits32p(cap + LINK_CONTROL_LINK_STATUS_REG,
				      CAP_SLOT_CLK_CONFIG | CAP_COMMON_CLK,
				      CAP_SLOT_CLK_CONFIG | CAP_COMMON_CLK);
		}
	}

	write32p(bus_reg, saved);

	enable_dbi_access(rc, idx, false);
}

static void poll_link_up(struct ac01_rc *rc, unsigned int idx)
{
	/* Give the LTSSM time to go from DETECT to L0 */
	for (unsigned int t = 0; t < LTSSM_TIMEOUT_US; t += 100) {
		if (link_up_check(&rc->pcie[idx])) {
			rc->pcie[idx].link_up = true;
			printk(BIOS_DEBUG, "PCIE%u.%u: link re-initialization passed\n", rc->id,
			       idx);
			return;
		}
		udelay(100);
	}

	printk(BIOS_ERR, "PCIE%u.%u: link re-initialization timed out\n", rc->id, idx);
}

/* Check the trained link and soft reset the controller if it is not as expected. */
static void link_check_recovery(struct ac01_rc *rc, unsigned int idx)
{
	for (unsigned int retry = 0; retry < MAX_REINIT; retry++) {
		if (rc->pcie[idx].link_up) {
			uint8_t ep_width, ep_gen;

			pfa_command(rc, idx, PFA_MODE_ENABLE);
			get_endpoint_info(rc, idx, &ep_width, &ep_gen);
			const enum link_check status = link_check(rc, idx, ep_width, ep_gen);

			/* Let the link report errors of the initial training */
			mdelay(100);

			const enum link_check errors = pfa_command(rc, idx, PFA_MODE_READ);
			pfa_command(rc, idx, PFA_MODE_CLEAR);

			if (status != LINK_CHECK_FAILED && errors != LINK_CHECK_FAILED &&
			    link_up_check(&rc->pcie[idx]))
				return;

			rc->pcie[idx].link_up = false;
		}

		printk(BIOS_DEBUG, "PCIE%u.%u: re-initializing the link\n", rc->id, idx);
		ac01_pcie_setup_rc(rc, idx);
		poll_link_up(rc, idx);
	}
}

/* The hardware clears LTSSMENB once a link partner is connected. */
static bool card_present(const struct ac01_pcie *pcie)
{
	return !(read32p(pcie->csr_base + CORE_LINK_CTRL_REG) & LTSSMENB);
}

/*
 * Check the links of the controllers that are not up yet. Returns true if one
 * of them has a card that might only need more time to train.
 */
static bool update_links(struct ac01_rc *rc)
{
	bool retry = false;

	for (unsigned int idx = 0; idx < rc->max_pcie; idx++) {
		struct ac01_pcie *pcie = &rc->pcie[idx];

		if (!pcie->active || pcie->link_up)
			continue;

		if (!link_up_check(pcie)) {
			retry |= card_present(pcie);
			continue;
		}

		pcie->link_up = true;
		const uint32_t val = read32p(rp_cfg(rc, idx) + PCIE_CAPABILITY_BASE +
					     LINK_CONTROL_LINK_STATUS_REG);
		printk(BIOS_INFO, "PCIE%u.%u: link up, x%u Gen%u\n", rc->id, idx,
		       (val & CAP_NEGO_LINK_WIDTH_MASK) >> CAP_NEGO_LINK_WIDTH_SHIFT,
		       (val & CAP_LINK_SPEED_MASK) >> CAP_LINK_SPEED_SHIFT);

		link_check_recovery(rc, idx);

		mask_completion_timeout(rc, idx, false);
	}

	return retry;
}

/* Re-initialize the controllers that have a card but no link. */
static void reinit_links(struct ac01_rc *rc)
{
	for (unsigned int idx = 0; idx < rc->max_pcie; idx++) {
		const struct ac01_pcie *pcie = &rc->pcie[idx];

		if (!pcie->active || pcie->link_up || !card_present(pcie))
			continue;

		printk(BIOS_DEBUG, "PCIE%u.%u: retrying the link\n", rc->id, idx);
		ac01_pcie_setup_rc(rc, idx);
	}
}

/*
 * Wait for the links to train and check them. Controllers with a card that did
 * not train are initialized again, for endpoints that need more time.
 */
void ac01_pcie_post_setup(void)
{
	for (unsigned int reinit = 0; reinit <= MAX_REINIT; reinit++) {
		bool retry = false;

		mdelay(LINK_TRAINING_DELAY_MS);

		for (unsigned int i = 0; i < AC01_MAX_RC; i++) {
			if (ac01_rcs[i].active)
				retry |= update_links(&ac01_rcs[i]);
		}

		if (!retry || reinit == MAX_REINIT)
			break;

		for (unsigned int i = 0; i < AC01_MAX_RC; i++) {
			if (ac01_rcs[i].active)
				reinit_links(&ac01_rcs[i]);
		}
	}

	for (unsigned int i = 0; i < AC01_MAX_RC; i++) {
		const struct ac01_rc *rc = &ac01_rcs[i];

		if (!rc->active)
			continue;

		for (unsigned int idx = 0; idx < rc->max_pcie; idx++) {
			if (rc->pcie[idx].active && !rc->pcie[idx].link_up)
				printk(BIOS_INFO, "PCIE%u.%u: no link\n", rc->id, idx);
		}
	}
}
