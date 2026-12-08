/* SPDX-License-Identifier: GPL-2.0-only */
#include <soc/platform_descriptors.h>
#include <types.h>

#include "board_config.h"

/* x8:x4 Eval slot / PCIe SLOT-0 (CLK_REQ4) */
#define jaguar_mxm_v0_dxio_descriptor {			\
	.engine_type = UNUSED_ENGINE,				\
	.port_present = false,					\
	.start_logical_lane = 12,				\
	.end_logical_lane = 15,					\
	.device_number = 3,					\
	.function_number = 1,					\
	.link_speed_capability = GEN_MAX,			\
	.turn_off_unused_lanes = true,				\
	.link_aspm = ASPM_L1,					\
	.link_hotplug = HOTPLUG_ENHANCED,			\
	.clk_req = CLK_REQ4,					\
	.port_params = {PP_PSPP_AC, 0x144, PP_PSPP_DC, 0x133},	\
}

/* x4 Eval slot / PCIe SLOT-0 */
#define jaguar_mxm_v1_dxio_descriptor {				\
	.engine_type = UNUSED_ENGINE,				\
	.port_present = false,					\
	.start_logical_lane = 16,				\
	.end_logical_lane = 19,					\
	.device_number = 3,					\
	.function_number = 2,					\
	.link_speed_capability = GEN_MAX,			\
	.turn_off_unused_lanes = true,				\
	.link_aspm = ASPM_L0s,					\
	.link_hotplug = HOTPLUG_DISABLED,			\
	.clk_req = CLK_DISABLE,					\
	.port_params = {PP_PSPP_AC, 0x144, PP_PSPP_DC, 0x133},	\
}

/* 4x or 2x PCIe M.2 SSD0, muxed with GPP1/Wifi (CLKREQ0) */
#define jaguar_nvme0_dxio_descriptor {					\
	.engine_type = UNUSED_ENGINE,					\
	.port_present = false,						\
	.start_logical_lane = 0,					\
	.end_logical_lane = 3,						\
	.device_number = 2,						\
	.function_number = 1,						\
	.link_speed_capability = GEN_MAX,				\
	.turn_off_unused_lanes = true,					\
	.link_aspm = ASPM_L1,						\
	.link_aspm_L1_1 = true,						\
	.link_aspm_L1_2 = true,						\
	.link_hotplug = HOTPLUG_ENHANCED,				\
	.clk_req = CLK_REQ0,						\
	.port_params = {PP_PSPP_AC, 0x144, PP_PSPP_DC, 0x133},		\
}

/* 4x or 2x PCIe GPP1, muxed with NVMe0 (CLKREQ1) */
#define jaguar_gpp1_dxio_descriptor {				\
	.engine_type = UNUSED_ENGINE,				\
	.port_present = false,					\
	.start_logical_lane = 0,				\
	.end_logical_lane = 1,					\
	.device_number = 2,					\
	.function_number = 2,					\
	.link_speed_capability = GEN_MAX,			\
	.turn_off_unused_lanes = true,				\
	.link_aspm = ASPM_L1,					\
	.link_aspm_L1_1 = true,					\
	.link_aspm_L1_2 = true,					\
	.link_hotplug = HOTPLUG_ENHANCED,			\
	.clk_req = CLK_REQ1,					\
	.port_params = {PP_PSPP_AC, 0x144, PP_PSPP_DC, 0x133},	\
}

/* PCIe SLOT-2 muxed with xGBE (CLK_REQ3) */
#define jaguar_gpp2_dxio_descriptor {				\
	.engine_type = PCIE_ENGINE,				\
	.port_present = true,					\
	.start_logical_lane = 4,				\
	.end_logical_lane = 5,					\
	.device_number = 2,					\
	.function_number = 4,					\
	.link_speed_capability = GEN_MAX,			\
	.turn_off_unused_lanes = true,				\
	.link_aspm = ASPM_L1,					\
	.link_aspm_L1_1 = true,					\
	.link_aspm_L1_2 = true,					\
	.link_hotplug = HOTPLUG_ENHANCED,			\
	.clk_req = CLK_REQ3,					\
	.port_params = {PP_PSPP_AC, 0x144, PP_PSPP_DC, 0x133},	\
}

/*
 * 2x PCIe WLAN (CLK_REQ2)
 * only if CONFIG(ENABLE_NVME_WLAN_2LANES)
 */
#define jaguar_wlan_dxio_descriptor {				\
	.engine_type = UNUSED_ENGINE,				\
	.port_present = false,					\
	.start_logical_lane = 0,				\
	.end_logical_lane = 1,					\
	.device_number = 2,					\
	.function_number = 3,					\
	.link_speed_capability = GEN_MAX,			\
	.turn_off_unused_lanes = true,				\
	.link_aspm = ASPM_L1,					\
	.link_aspm_L1_1 = true,					\
	.link_aspm_L1_2 = true,					\
	.clk_req = CLK_REQ2,					\
	.port_params = {PP_PSPP_AC, 0x144, PP_PSPP_DC, 0x133},	\
}

/*
 * XGBE ETHERNET PORTS Entry Port 0
 * XGBE SGMII interface: Physical lane 4, Logical lane 0
 * NOTE: Ancillary data not yet captured here due to FSP
 * limitations
 */
#define jaguar_xgbe0_dxio_descriptor {		\
	       .port_present = true,		\
	       .engine_type = ETHERNET_ENGINE,	\
	       .start_logical_lane = 4,		\
	       .end_logical_lane = 4,		\
}

/*
 * XGBE ETHERNET PORTS Entry Port 1
 * XGBE SGMII interface: Physical lane 5, Logical lane 1
 * NOTE: Ancillary data not yet captured here due to FSP
 * limitations
 */
#define jaguar_xgbe1_dxio_descriptor {		\
	       .port_present = true,		\
	       .engine_type = ETHERNET_ENGINE,	\
	       .start_logical_lane = 5,		\
	       .end_logical_lane = 5,		\
}

static ddi_descriptor jaguar_ddi_descriptors[] = {
	{ /* DDI0 - eDP */
		.connector_type = DDI_EDP,
		.aux_index = DDI_AUX1,
		.hdp_index = DDI_HDP1
	},
	{ /* DDI1 - DP */
		.connector_type = DDI_DP,
		.aux_index = DDI_AUX2,
		.hdp_index = DDI_HDP2
	},
	{ /* DDI2 - DP */
		.connector_type = DDI_DP,
		.aux_index = DDI_AUX3,
		.hdp_index = DDI_HDP3,
	},
	{ /* DDI3 - DP */
		.connector_type = DDI_DP,
		.aux_index = DDI_AUX4,
		.hdp_index = DDI_HDP4,
	},
	{ /* DDI4 - TYPEC */
		.connector_type = CONFIG(DISPLAY_PORT_TYPEC) ? DDI_DP_W_TYPEC : DDI_HDMI,
		.aux_index = DDI_AUX5,
		.hdp_index = DDI_HDP5,
	}
};

void mainboard_get_dxio_ddi_descriptors(
		const dxio_descriptor **dxio_descs, size_t *dxio_num,
		const ddi_descriptor **ddi_descs, size_t *ddi_num)
{
	static dxio_descriptor jaguar_dxio_descriptors[] = {
		jaguar_nvme0_dxio_descriptor,
		jaguar_gpp1_dxio_descriptor,
		jaguar_wlan_dxio_descriptor,
		jaguar_mxm_v0_dxio_descriptor,
		jaguar_mxm_v1_dxio_descriptor,
#if CONFIG(XGBE_EN)
		jaguar_xgbe0_dxio_descriptor,
		jaguar_xgbe1_dxio_descriptor,
#else
		jaguar_gpp2_dxio_descriptor,
#endif
	};
	dxio_descriptor *nvme_desc = &jaguar_dxio_descriptors[0];
	dxio_descriptor *gpp1_desc = &jaguar_dxio_descriptors[1];
	dxio_descriptor *wlan_desc = &jaguar_dxio_descriptors[2];
	dxio_descriptor *mxm0 = &jaguar_dxio_descriptors[3];
	dxio_descriptor *mxm1 = &jaguar_dxio_descriptors[4];

	switch (mb_cfg_pcie_bifurcation()) {
	case EC_PCIE_MUX_NVMEX4:
		nvme_desc->engine_type = PCIE_ENGINE;
		nvme_desc->port_present = true;
		nvme_desc->start_logical_lane = 0;
		break;
	case EC_PCIE_MUX_SLOT1X4:
		gpp1_desc->engine_type = PCIE_ENGINE;
		gpp1_desc->port_present = true;
		gpp1_desc->end_logical_lane = 3;
		break;
	case EC_PCIE_MUX_M2_SLOT_2X2X:
		nvme_desc->engine_type = PCIE_ENGINE;
		nvme_desc->port_present = true;
		nvme_desc->start_logical_lane = 2;

		gpp1_desc->engine_type = PCIE_ENGINE;
		gpp1_desc->port_present = true;
		gpp1_desc->end_logical_lane = 1;
		break;
	case EC_PCIE_MUX_M2_WLAN_2X2X:
		nvme_desc->engine_type = PCIE_ENGINE;
		nvme_desc->port_present = true;
		nvme_desc->start_logical_lane = 2;

		wlan_desc->engine_type = PCIE_ENGINE;
		wlan_desc->port_present = true;
		break;
	default:
		break;
	}

	if (mb_cfg_pcie_slot0_bif_x8()) {
		mxm0->engine_type = PCIE_ENGINE;
		mxm0->port_present = true;
		mxm0->start_logical_lane = 12;
		mxm0->end_logical_lane = 19;
		mxm0->link_aspm_L1_1 = true;
		mxm0->link_aspm_L1_2 = true;
	} else if (mb_cfg_pcie_slot0_bif_x4x4()) {
		mxm0->engine_type = PCIE_ENGINE;
		mxm0->port_present = true;
		mxm0->start_logical_lane = 12;
		mxm0->end_logical_lane = 15;
		/* #CLK_REQ is not shared between two PCIe devices */
		mxm0->link_aspm = ASPM_DISABLED;
		mxm0->clk_req = ASPM_L0s;

		mxm1->engine_type = PCIE_ENGINE;
		mxm1->port_present = true;
		mxm1->start_logical_lane = 16;
		mxm1->end_logical_lane = 19;
	}
	if (mb_cfg_pcie_slot0_force_pwr()) {
		mxm0->link_hotplug = HOTPLUG_DISABLED;
		mxm1->link_hotplug = HOTPLUG_DISABLED;
	}
	*dxio_descs = jaguar_dxio_descriptors;
	*dxio_num = ARRAY_SIZE(jaguar_dxio_descriptors);
	*ddi_descs = jaguar_ddi_descriptors;
	*ddi_num = ARRAY_SIZE(jaguar_ddi_descriptors);
}
