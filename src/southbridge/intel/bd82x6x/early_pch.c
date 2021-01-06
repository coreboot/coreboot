/* SPDX-License-Identifier: GPL-2.0-only */

#include <device/mmio.h>
#include <device/pci_ops.h>
#include <cf9_reset.h>
#include <device/pci_def.h>
#include <device/smbus_host.h>
#include <southbridge/intel/common/gpio.h>
#include <southbridge/intel/common/lpc_def.h>
#include <southbridge/intel/common/pmbase.h>
#include <southbridge/intel/common/rcba.h>

/* For DMI bar.  */
#include <northbridge/intel/sandybridge/sandybridge.h>

#include "pch.h"
#include "chip.h"

#define SOUTHBRIDGE PCI_DEV(0, 0x1f, 0)
#define PCI_DEVICE_ID_INTEL_UM77 0x1e58

void early_pch_init_native_dmi_pre(void)
{
	/* Link Capabilities Register */
	RCBA32(LCAP) = (RCBA32(LCAP) & ~0x3fc00) |
			 (3 << 10) | // L0s and L1 entry supported
			 (2 << 12) | // L0s 128 ns to less than 256 ns
			 (2 << 15);  // L1 2 us to less than 4 us

	RCBA32(0x2340) = (RCBA32(0x2340) & ~0xff0000) | (0x3a << 16);
	RCBA8(DLCTL2) = (RCBA8(DLCTL2) & ~0xf) | 2;
}

void early_pch_init_native_dmi_post(void)
{
	u32 reg32;

	reg32 = RCBA32(CIR0);
	reg32 &= ~(0xff << 16 | 0xfff);
	reg32 |= 0x654;		/* Set the recommended TC encoding */
	reg32 |= 0x20 << 16;
	reg32 |= 0x0a << 16;	/* VCp enabled */
	RCBA32(CIR0) = reg32;
	RCBA32(CIR0);		/* Read back for posted write to take effect */

	RCBA8(UPDCR) = RCBA8(UPDCR) | 1 << 2 | 1 << 0;

	/*
	 * Virtual Channel resources must match settings in DMIBAR!
	 *
	 * Some of the following settings are taken from
	 * "Intel Core i5-600, i3-500 Desktop Processor Series and Intel
	 * Pentium Desktop Processor 6000 Series Vol. 2" datasheet and
	 * serialice traces.
	 */

	/* Virtual Channel 0 Resource Control Register.
	 * Enable channel.
	 * Set Virtual Channel Identifier.
	 * Map TC0 and TC3 and TC4 to VC0.
	 */

	RCBA32(V0CTL) = (1 << 31) | (0 << 24) | (0x0c << 1) | 1;

	/* Virtual Channel 1 Resource Control Register.
	 * Enable channel.
	 * Set Virtual Channel Identifier.
	 * Map TC1 and TC5 to VC1.
	 */
	RCBA32(V1CTL) = (1 << 31) | (1 << 24) | (0x11 << 1);
	/* Read back register */
	RCBA32(V1CTL);

	/* Virtual Channel private Resource Control Register.
	 * Enable channel.
	 * Set Virtual Channel Identifier.
	 * Map TC2 and TC6 to VCp.
	 */
	RCBA32(CIR31) = (1 << 31) | (2 << 24) | (0x22 << 1);
	/* Read back register */
	RCBA32(CIR31);

	/* Virtual Channel ME Resource Control Register.
	 * Enable channel.
	 * Set Virtual Channel Identifier.
	 * Map TC7 to VCm.
	 */
	RCBA32(CIR32) = (1 << 31) | (7 << 24) | (0x40 << 1);

	/* Lock Virtual Channel Resource control register. */
	RCBA32(CIR0) |= TCLOCKDN;
	/* Read back register */
	RCBA32(CIR0);

	/* Wait for virtual channels negotiation pending */
	while (RCBA16(V0STS) & VCNEGPND)
		;
	while (RCBA16(V1STS) & VCNEGPND)
		;
	while (RCBA16(0x2036) & VCNEGPND)
		;
	while (RCBA16(0x2046) & VCNEGPND)
		;
}

static void pch_assign_pcie_lane_mapping(void)
{
	const u32 rpc = RCBA32(RPC);

	for (unsigned int group = 0; group < 2; group++) {
		const u32 group_base = 0xec000403 + 0x400 * group;
		const unsigned int group_offset = 22 - 2 * group;

		switch (rpc >> (2 * group) & 3) {
		case 3:	/* x4 */
			RCBA32_AND_OR(0x2310, ~(3 << group_offset), 2 << group_offset);

			pch_iobp_update(group_base + 0x100, ~(0x1f << 27), (1 << 2 | 1) << 27);
			pch_iobp_update(group_base + 0x200, ~(0x1f << 27), (2 << 2 | 1) << 27);
			pch_iobp_update(group_base + 0x300, ~(0x1f << 27), (3 << 2 | 1) << 27);
			break;

		case 2:	/* x2, x2 */
			RCBA32_AND_OR(0x2310, ~(3 << group_offset), 1 << group_offset);

			pch_iobp_update(group_base + 0x100, ~(0x1f << 27), (1 << 2 | 1) << 27);
			pch_iobp_update(group_base + 0x300, ~(0x1f << 27), (1 << 2 | 1) << 27);
			break;

		case 1:	/* x2, x1, x1 */
		case 0:	/* x1, x1, x1, x1 */
		default:
			RCBA32_AND_OR(0x2310, ~(3 << group_offset), 0);
		}
	}
}

struct iobp_config {
	uint32_t address;
	uint32_t mask;
	uint32_t val;
};

void early_pch_init_native(void)
{
	const u16 dev_id = pci_read_config16(PCH_LPC_DEV, PCI_DEVICE_ID);
	u8 pcie_ports = (dev_id == PCI_DEVICE_ID_INTEL_UM77) ? 4 : 8;

	/* Clear this bit early for PCIe device detection */
	for (uint8_t i = 0; i < pcie_ports; i++)
		pci_update_config32(PCH_PCIE_DEV(i), 0x338, ~(1 << 26), 0);

	/* Lock down PMBASE */
	pci_or_config8(PCH_LPC_DEV, GEN_PMCON_LOCK, 1 << 1);

	RCBA32(CIR1) = 0x00109000;	/* Mask some errors */
	RCBA32_OR(REC, 1 << 30);
	RCBA32(0x100c) = 0x01110000;
	RCBA8(0x2340) = 0x1b;		/* Set Gen 1 Common Clock N_FTS */
	RCBA32_OR(CIR6, 1 << 21);
	RCBA32_AND_OR(0x2310, ~(3 << 29), 1 << 29);
	RCBA32(DMC2) = 0x00854c74;

	pch_assign_pcie_lane_mapping();

	static const struct iobp_config cfg_generic0[] = {
		{0xea007f62, ~(0xff << 16), 0x59 << 16},
		{0xec007f62, ~(0xff << 16), 0x59 << 16},
		{0xec007f64, ~(0xf << 24), 0x9 << 24},
		{0xea0040b9, ~0xffff, 0x051c},
		{0xeb0040a1, ~(0x3ff << 3), 0x9f << 3},
		{0xec0040a1, ~(0x3ff << 3), 0x9f << 3},
	};

	/* CPT-only writes */
	static const struct iobp_config cfg_cpt[] = {
		{0xec004086, ~0, 1 << 30},
		{0xec004086, ~0, 1 << 31},
	};

	static const struct iobp_config cfg_generic1[] = {
		{0xea004001, ~(3 << 10), 1 << 10},
		{0xeb004002, ~0, 1 << 30 | 1 << 21},
		{0xec004002, ~0, 1 << 30 | 1 << 21},
		{0xea004002, ~0, 1 << 22 | 1 << 21},
		{0xea0040a1, ~0, 1 << 24},
		{0xeb0040b1, ~0xffff, 0xc598},
		{0xec0040b1, ~0xffff, 0xc598},
		{0xeb0040b6, ~0xffff, 0xc598},
		{0xea0000a9, ~(3 << 14), 2 << 14},
		{0xea0001a9, ~(3 << 14), 2 << 14},
		{0xeb0040b2, ~0xffff, 0xc396},
		{0xeb0040b3, ~0xffff, 0xc396},
		{0xec0040b2, ~0xffff, 0xc396},

		/* Assumes SATA direct connect, trace length <= 3.5" */
		{0xea0001a9, ~(0x3ff << 3), 0x29f << 3},
		{SATA_IOBP_SP0G3IR, ~(0xff << 16 | 0x3f << 8), 0x88 << 16 | 3 << 8},
		{0xea0000a9, ~(0x3ff << 3), 0x29f << 3},
		{SATA_IOBP_SP1G3IR, ~(0xff << 16 | 0x3f << 8), 0x88 << 16 | 3 << 8},

		/* TODO: Needs special handling */
		{0xea007f05, 0, 0x00010642},

		{0xea0040b7, ~0xffff, 0xc91c},
		{0xea0040b8, ~0xffff, 0xc91c},
		{0xeb0040a1, ~0, 1 << 25},
		{0xec0040a1, ~0, 1 << 25},
		{0xea007f0a, ~0, 3 << 30},
	};

	/* PPT A0 resume-only xHCI workaround goes here */

	/* PPT-only */
	static const struct iobp_config cfg_ppt[] = {
		{0xec00404d, ~(0xff3f << 8), 0xff17 << 8},
		{0xec000084, ~(1 << 31), 0},
		{0xec000184, ~(1 << 31), 0},
		{0xec000284, ~(1 << 31), 0},
		{0xec000384, ~(1 << 31), 0},
		{0xec000094, ~0, 0xf << 16},
		{0xec000194, ~0, 0xf << 16},
		{0xec000294, ~0, 0xf << 16},
		{0xec000394, ~0, 0xf << 16},
		{0xec000096, ~0x3ff, 1},
		{0xec000196, ~0x3ff, 1},
		{0xec000296, ~0x3ff, 1},
		{0xec000396, ~0x3ff, 1},
		{0xec000001, ~0, 3 << 10 | 1 << 3},
		{0xec000101, ~0, 3 << 10 | 1 << 3},
		{0xec000201, ~0, 3 << 10 | 1 << 3},
		{0xec000301, ~0, 3 << 10 | 1 << 3},
		{0xec0040b5, ~0xffff, 0xc518},
		{0xec000087, ~(0xf << 8), 5 << 8},
		{0xec000187, ~(0xf << 8), 5 << 8},
		{0xec000287, ~(0xf << 8), 5 << 8},
		{0xec000387, ~(0xf << 8), 5 << 8},
		{0xea000050, ~(0xff << 16), 0xbb << 16},
		{0xea000150, ~(0xff << 16), 0xbb << 16},
		{0xec007f60, ~(0xf << 8), 0xd << 8},
		{0xea00008d, ~0, 3 << 20},
		{0xea00018d, ~0, 3 << 20},
	};

	for (int i = 0; i < ARRAY_SIZE(cfg_generic0); i++)
		pch_iobp_update(cfg_generic0[i].address,
				cfg_generic0[i].mask,
				cfg_generic0[i].val);

	if (pch_silicon_type() == PCH_TYPE_CPT) {
		for (int i = 0; i < ARRAY_SIZE(cfg_cpt); i++)
			pch_iobp_update(cfg_cpt[i].address,
					cfg_cpt[i].mask,
					cfg_cpt[i].val);
	}

	for (int i = 0; i < ARRAY_SIZE(cfg_generic1); i++)
		pch_iobp_update(cfg_generic1[i].address,
				cfg_generic1[i].mask,
				cfg_generic1[i].val);

	if (pch_silicon_type() == PCH_TYPE_PPT) {
		for (int i = 0; i < ARRAY_SIZE(cfg_ppt); i++)
			pch_iobp_update(cfg_ppt[i].address,
					cfg_ppt[i].mask,
					cfg_ppt[i].val);
	}

	const uint32_t rpc = RCBA32(RPC);
	/* GBE over PCIe root port enabled? */
	if (rpc & BIT(11)) {
		const uint32_t gbepcierpsel = (rpc & 0x700);

		/* Set PCIe PHY IOBPs used by GBE */
		pch_iobp_update(0xec0004b2 + gbepcierpsel, 0, 0x04514b5e);
		pch_iobp_update(0xec00048c + gbepcierpsel, 0, 0x40000200);

		if (pch_silicon_type() == PCH_TYPE_PPT)
			pch_iobp_update(0xec000480 + gbepcierpsel, 0, 0x02000020);
	}
}

static void pch_enable_bars(void)
{
	pci_write_config32(PCH_LPC_DEV, RCBA, CONFIG_FIXED_RCBA_MMIO_BASE | 1);

	pci_write_config32(PCH_LPC_DEV, PMBASE, DEFAULT_PMBASE | 1);

	pci_write_config8(PCH_LPC_DEV, ACPI_CNTL, ACPI_EN);

	pci_write_config32(PCH_LPC_DEV, GPIOBASE, DEFAULT_GPIOBASE | 1);

	/* Enable GPIO functionality. */
	pci_write_config8(PCH_LPC_DEV, GPIO_CNTL, 0x10);
}

static void pch_generic_setup(void)
{
	RCBA32(GCS) = RCBA32(GCS) | (1 << 5);	/* No reset */
	write_pmbase16(TCO1_CNT, 1 << 11);	/* halt timer */
}

static void pch_enable_gbe(void)
{
	uint8_t wanted_buc;

	/* Don't do this in the bootblock, it might be RO. So one
	   couldn't change the setting later in an updated romstage. */
	if (ENV_BOOTBLOCK)
		return;

	const struct device *const gbe = pcidev_on_root(0x19, 0);
	if (gbe && gbe->enabled)
		wanted_buc = RCBA8(BUC) & ~PCH_DISABLE_GBE;
	else
		wanted_buc = RCBA8(BUC) | PCH_DISABLE_GBE;

	if (RCBA8(BUC) != wanted_buc) {
		RCBA8(BUC) = wanted_buc;
		/* Be double sure not to reset for naught. */
		if (RCBA8(BUC) != wanted_buc)
			return;
		full_reset();
	}
}

static void pch_enable_lpc_decode(void)
{
	/*
	 * Enable some common LPC IO ranges:
	 * - 0x2e/0x2f, 0x4e/0x4f often SuperIO
	 * - 0x60/0x64, 0x62/0x66 often KBC/EC
	 * - 0x3f0-0x3f5/0x3f7 FDD
	 * - 0x378-0x37f and 0x778-0x77f LPT
	 * - 0x2f8-0x2ff COMB
	 * - 0x3f8-0x3ff COMA
	 */
	pci_write_config16(PCH_LPC_DEV, LPC_IO_DEC, 0x0010);
	pci_write_config16(PCH_LPC_DEV, LPC_EN, CNF2_LPC_EN | CNF1_LPC_EN | MC_LPC_EN
		| KBC_LPC_EN | FDD_LPC_EN | LPT_LPC_EN | COMB_LPC_EN | COMA_LPC_EN);

	const struct device *dev = pcidev_on_root(0x1f, 0);
	const struct southbridge_intel_bd82x6x_config *config = NULL;

	/* Set up generic decode ranges */
	if (!dev)
		return;
	if (dev->chip_info)
		config = dev->chip_info;
	if (!config)
		return;

	pci_write_config32(PCH_LPC_DEV, LPC_GEN1_DEC, config->gen1_dec);
	pci_write_config32(PCH_LPC_DEV, LPC_GEN2_DEC, config->gen2_dec);
	pci_write_config32(PCH_LPC_DEV, LPC_GEN3_DEC, config->gen3_dec);
	pci_write_config32(PCH_LPC_DEV, LPC_GEN4_DEC, config->gen4_dec);
}

__weak void mainboard_pch_lpc_setup(void)
{
}

void early_pch_init(void)
{
	pch_enable_lpc_decode();

	mainboard_pch_lpc_setup();

	pch_enable_bars();

	pch_generic_setup();

	pch_enable_gbe();

	setup_pch_gpios(&mainboard_gpio_map);

	if (ENV_RAMINIT || (CONFIG(CONSOLE_I2C_SMBUS) && ENV_INITIAL_STAGE))
		enable_smbus();
}
