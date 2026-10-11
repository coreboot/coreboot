/* SPDX-License-Identifier: GPL-2.0-or-later */

#ifndef SOC_AMPERE_ALTRA_CHIP_H
#define SOC_AMPERE_ALTRA_CHIP_H

#include "pcie.h"
#include <stdint.h>

struct soc_ampere_altra_config {
	/*
	 * PCI segment number of each root complex (= domain), as reported to
	 * the OS and used as coreboot segment group (0-15). The segments have
	 * to be unique, so all zero (the default) can't be a valid assignment
	 * and means not set: root complex n gets segment n then.
	 */
	uint8_t pcie_segment[AC01_MAX_RC];

	/* Highest PCIe generation of all root ports (1-4). Default: 4 */
	uint8_t pcie_max_gen;

	/*
	 * ASPM support (PCIE_ASPM_L0S | PCIE_ASPM_L1) the root ports of each
	 * root complex advertise. Default: none, ASPM is broken on many
	 * Altra systems.
	 */
	uint8_t pcie_aspm[AC01_MAX_RC];

	/*
	 * Root ports of each root complex that are hot plug capable slots
	 * (bit n: root port n). Only these advertise hot plug in the Slot
	 * Capabilities. Default: none.
	 */
	uint8_t pcie_hotplug_ports[AC01_MAX_RC];
};

#endif
