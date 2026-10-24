/* SPDX-License-Identifier: GPL-2.0-only */

#ifndef OPENSIL_TURIN_POC_MPIO_CHIP_H
#define OPENSIL_TURIN_POC_MPIO_CHIP_H

#include <stdbool.h>
#include <stdint.h>

#define UBM_SWITCH_COUNT 2

/*
 * TURIN MPIO mapping
 * P0 -> [0-15]
 * P3 -> [16-31]
 * P1 -> [32-47]
 * P2 -> [48-63]
 * G1 -> [64-79]
 * G3 -> [80-95]
 * G0 -> [96-111]
 * G2 -> [112-127]
 * P4 -> [128-131]
 * P5 -> [132-136]
 */

enum mpio_type {
	IFTYPE_UNUSED,
	IFTYPE_PCIE,
	IFTYPE_SATA,
	IFTYPE_UBM_HFC,
	IFTYPE_OCP3,
	/* Enumerate this root port; its topology comes from UBM/OCP discovery. */
	IFTYPE_DISCOVERED,
};

/* Sync with PCIE_HOTPLUG_TYPE */
enum mpio_hotplug {
	HotplugDisabled,                             ///< Hotplug disable
	Basic,                                       ///< Basic Hotplug
	ServerExpress,                               ///< Server Hotplug Express Module
	Enhanced,                                    ///< Enhanced
	Inboard,                                     ///< Inboard
	ServerEntSSD,                                ///< Server Hotplug Enterprise SSD
	UBM,                                         ///< UBM Backplane
	OCP,                                         ///< OCP NIC 3.0
};

enum pcie_link_speed {
	MaxSupported,
	Gen1,
	Gen2,
	Gen3,
	Gen4,
	Gen5,
};

/* Sync with PCIE_ASPM_TYPE */
enum pcie_aspm {
	aspm_disabled,
	L0s,
	L1,
	L0sL1,
};

struct drivers_amd_opensil_mpio_config {
	enum mpio_type type;
	uint8_t start_lane;
	uint8_t end_lane;
	uint8_t gpio_group;
	enum mpio_hotplug hotplug;
	enum pcie_link_speed speed;
	/* Initial target speed, independent of the capability cap; 0 keeps automatic policy. */
	enum pcie_link_speed target_speed;
	enum pcie_aspm aspm;
	/*
	 * Physical slot number advertised in PCIe Slot Capabilities, which is what
	 * an OS reports as the slot a card sits in. Leave at 0 to fall back to a
	 * running counter above the largest explicit slot number. Explicit numbers
	 * must be unique. Set this for ports whose number should match the board
	 * silkscreen; automatic numbers can change when the topology changes.
	 */
	uint8_t slot_num;
	uint8_t aspm_l1_1 : 1;
	uint8_t aspm_l1_2 : 1;
	uint8_t clock_pm : 1;
	uint8_t bmc : 1;
	/* UBM host connectors through up to two PCA9545 switches; not PCI endpoints. */
	uint8_t ubm_switch_address[UBM_SWITCH_COUNT];
	uint8_t ubm_switch_select[UBM_SWITCH_COUNT];
	/* Standard x4 HFCs may not implement NPEM. Default retains x16 policy. */
	bool ubm_disable_npem;
	/* OCP 3.0 single-host/single-socket connector policy. */
	uint8_t ocp_expander_address;
	uint8_t ocp_expander_type;
	uint8_t ocp_present_start;
	uint8_t ocp_bif_primary;
	uint8_t ocp_bif_secondary;
	uint8_t ocp_form_factor;
	uint8_t ocp_default_valid;
	uint8_t ocp_default_primary;
	uint8_t ocp_default_secondary;
};

#endif /* OPENSIL_TURIN_POC_MPIO_CHIP_H */
