/* SPDX-License-Identifier: BSD-2-Clause-Patent */
/* Copyright (c) 2020 - 2023, Ampere Computing LLC. All rights reserved. */

#ifndef SOC_AMPERE_ALTRA_PCIE_REGS_H
#define SOC_AMPERE_ALTRA_PCIE_REGS_H

#include <types.h>

/* Register definitions from edk2-platforms AmpereAltraPkg Library/Ac01PcieLib/PcieCore.h */

/* Offsets of the blocks in the CSR window of a root complex */
#define HB_CSR_OFFSET				0x01000000
#define PCIE0_CSR_OFFSET			0x01010000
#define SERDES_CSR_OFFSET			0x01200000
#define PCIE_CSR_SIZE				0x10000

#define AMPERE_PCIE_VENDOR_ID			0x1DEF
#define AC01_HOST_BRIDGE_DEVICE_ID_RCA		0xE100
#define AC01_HOST_BRIDGE_DEVICE_ID_RCB		0xE110
#define AC01_PCIE_BRIDGE_DEVICE_ID_RCA		0xE101
#define AC01_PCIE_BRIDGE_DEVICE_ID_RCB		0xE111

/* Host bridge registers (accessed through the SMpro mailbox) */
#define HB_RCA_DEV_MAP_REG			0x0
#define   RCA_DEV_MAP_MASK			0x7
#define HB_RCB_DEV_MAP_REG			0x4
#define   RCB_DEV_MAP_LOW_MASK			0x7
#define   RCB_DEV_MAP_HIGH_MASK			0x70
#define HB_VENDOR_DEVICE_ID_REG			0x10

/* PCIe controller core registers (CSR) */
#define CORE_LINK_CTRL_REG			0x0
#define   LTSSMENB				BIT(0)
#define CORE_LINK_STAT_REG			0x4
#define   RDLH_LINK_UP				BIT(0)
#define   SMLH_LINK_UP				BIT(1)
#define   PHY_STATUS				BIT(2)
#define   SMLH_LTSSM_STATE_MASK			0x3F00
#define   SMLH_LTSSM_STATE_SHIFT		8
#define   LTSSM_STATE_L0			0x11
#define CORE_IRQ_SEL_REG			0xC
#define   INTPIN_MASK				0xFF00
#define   INTPIN_SHIFT				8
#define CORE_BLOCK_EVENT_STAT_REG		0x3C
#define   LINKUP_MASK				0x1
#define CORE_BUS_CONTROL_REG			0x40
#define   BUS_CTL_CFG_UR_MASK			BIT(3)
#define CORE_RESET_REG				0xC000
#define   DWC_PCIE_RESET			BIT(0)
#define CORE_CLOCK_REG				0xC004
#define   AXIPIPE				BIT(0)
#define CORE_MEM_READY_REG			0xC104
#define   MEMORY_READY				BIT(0)
#define CORE_RAM_SHUTDOWN_REG			0xC10C
#define   RAM_SHUTDOWN				BIT(0)

#define IRQ_INT_A				0x01

/* Root port configuration space */
#define TYPE1_DEV_ID_VEND_ID_REG		0x0
#define TYPE1_CLASS_CODE_REV_ID_REG		0x8
#define   DEFAULT_REVISION_ID			4
#define   DEFAULT_SUB_CLASS_CODE		4
#define   DEFAULT_BASE_CLASS_CODE		6
#define SEC_LAT_TIMER_SUB_BUS_SEC_BUS_PRI_BUS_REG 0x18
#define TYPE1_CAP_PTR_REG			0x34
#define BRIDGE_CTRL_INT_PIN_INT_LINE_REG	0x3C
#define   INT_PIN_MASK				0xFF00
#define   INT_PIN_SHIFT				8
#define PCIE_CAPABILITY_BASE			0x70
#define EXT_CAPABILITY_START_BASE		0x100
#define AER_CAPABILITY_BASE			0x100

/* PCI Express capability */
#define PCIE_CAPABILITY_ID			0x10
#define LINK_CAPABILITIES_REG			0xC
#define   CAP_MAX_LINK_SPEED_MASK		0xF
#define   CAP_MAX_LINK_WIDTH_MASK		0x3F0
#define   CAP_MAX_LINK_WIDTH_SHIFT		4
#define   CAP_ASPM_SUPPORT_MASK			0xC00
#define   CAP_ASPM_SUPPORT_SHIFT		10
#define LINK_CONTROL_LINK_STATUS_REG		0x10
#define   CAP_COMMON_CLK			BIT(6)
#define   CAP_LINK_SPEED_MASK			0xF0000
#define   CAP_LINK_SPEED_SHIFT			16
#define   CAP_NEGO_LINK_WIDTH_MASK		0x3F00000
#define   CAP_NEGO_LINK_WIDTH_SHIFT		20
#define   CAP_SLOT_CLK_CONFIG			BIT(28)
#define SLOT_CAPABILITIES_REG			0x14
#define   SLOT_HPC				BIT(6)
#define   SLOT_POWER_LIMIT_VALUE_MASK		0x7F80
#define   SLOT_POWER_LIMIT_VALUE_SHIFT		7
#define   SLOT_POWER_LIMIT_75W			75
#define LINK_CONTROL2_LINK_STATUS2_REG		0x30
#define   CAP_TARGET_LINK_SPEED_MASK		0xF

#define MAX_LINK_SPEED_25			0x1
#define MAX_LINK_SPEED_50			0x2
#define MAX_LINK_SPEED_80			0x3
#define MAX_LINK_SPEED_160			0x4

/* Advanced Error Reporting capability */
#define UNCORR_ERR_STATUS_OFF			0x04
#define UNCORR_ERR_MASK_OFF			0x08
#define   CMPLT_TIMEOUT_ERR_MASK		BIT(14)

/* Vendor specific RAS D.E.S. capability */
#define RAS_DES_CAPABILITY_ID			0x000B
#define EVENT_COUNTER_CONTROL_REG		0x08
#define   ECCR_EVENT_COUNTER_CLEAR_MASK		0x3
#define   EVENT_COUNTER_CLEAR_ALL		0x3
#define   ECCR_EVENT_COUNTER_ENABLE_MASK	0x1C
#define   EVENT_COUNTER_ENABLE_ALL		(0x7 << 2)
#define   ECCR_LANE_SEL_MASK			0xF00
#define   ECCR_LANE_SEL_SHIFT			8
#define   ECCR_GROUP_EVENT_SEL_MASK		0xFFF0000
#define   ECCR_GROUP_EVENT_SEL_SHIFT		16
#define EVENT_COUNTER_DATA_REG			0x0C

/* Secondary PCI Express capability */
#define SPCIE_CAPABILITY_ID			0x0019
#define SPCIE_CAP_OFF_0C_REG			0x0C
#define   DSP_TX_PRESET0_MASK			0xF
#define   DSP_TX_PRESET1_MASK			0xF0000
#define   DSP_TX_PRESET1_SHIFT			16
#define   DEFAULT_GEN3_PRESET			0x05

/* Physical Layer 16.0 GT/s capability */
#define PL16G_CAPABILITY_ID			0x0026
#define PL16G_CAP_OFF_20H_REG			0x20
#define   DEFAULT_GEN4_PRESET			0x57

/* Synopsys DWC port logic */
#define PORT_LINK_CTRL_OFF			0x710
#define   LINK_CAPABLE_MASK			0x3F0000
#define   LINK_CAPABLE_SHIFT			16
#define   LINK_CAPABLE_X2			0x3
#define   LINK_CAPABLE_X4			0x7
#define   LINK_CAPABLE_X8			0xF
#define   LINK_CAPABLE_X16			0x1F
#define FILTER_MASK_2_OFF			0x720
#define   CX_FLT_MASK_VENMSG0_DROP		BIT(0)
#define   CX_FLT_MASK_VENMSG1_DROP		BIT(1)
#define   CX_FLT_MASK_DABORT_4UCPL		BIT(2)
#define GEN2_CTRL_OFF				0x80C
#define   NUM_OF_LANES_MASK			0x1F00
#define   NUM_OF_LANES_SHIFT			8
#define GEN3_RELATED_OFF			0x890
#define   EQ_PHASE_2_3_DISABLE			BIT(9)
#define   RXEQ_REGRDLESS			BIT(13)
#define   RATE_SHADOW_SEL_MASK			0x3000000
#define   RATE_SHADOW_SEL_SHIFT			24
#define   GEN3_DATA_RATE			0x0
#define   GEN4_DATA_RATE			0x1
#define GEN3_EQ_CONTROL_OFF			0x8A8
#define   GEN3_EQ_FB_MODE_MASK			0xF
#define   FOM_METHOD				0x1
#define   GEN3_EQ_PRESET_VEC_MASK		0xFFFF00
#define   GEN3_EQ_PRESET_VEC_SHIFT		8
#define   EQ_DEFAULT_PRESET_VECTOR		0x370
#define   GEN3_EQ_INIT_EVAL			BIT(24)
#define MISC_CONTROL_1_OFF			0x8BC
#define   DBI_RO_WR_EN				BIT(0)
#define AMBA_ERROR_RESPONSE_DEFAULT_OFF		0x8D0
#define   AMBA_ERROR_RESPONSE_CRS_MASK		0x18
#define   AMBA_ERROR_RESPONSE_CRS_SHIFT		3
#define AMBA_LINK_TIMEOUT_OFF			0x8D4
#define   LINK_TIMEOUT_PERIOD_DEFAULT_MASK	0xFF
#define AMBA_ORDERING_CTRL_OFF			0x8D8
#define   AX_MSTR_ZEROLREAD_FW			BIT(7)
#define DTIM_CTRL0_OFF				0xAB0
#define   DTIM_CTRL0_ROOT_PORT_ID_MASK		0xFFFF
#define AUX_CLK_FREQ_OFF			0xB40
#define   AUX_CLK_FREQ_MASK			0x1FF
#define   AUX_CLK_500MHZ			500

#endif
