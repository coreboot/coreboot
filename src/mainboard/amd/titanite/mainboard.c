/* SPDX-License-Identifier: GPL-2.0-only */

#include <amdblocks/smn.h>
#include <console/console.h>
#include <device/device.h>
#include <static.h>
#include "pcie.h"

static void mainboard_init(void *unused)
{
	struct amd_server_board_id id;
	struct device *risers[] = {
		DEV_PTR(gpp_bridge_7_0_a), DEV_PTR(gpp_bridge_7_0_a_s1),
		DEV_PTR(gpp_bridge_0_0_a_s1),
	};
	bool valid = amd_server_read_board_id(&id);
	if (!valid)
		id.board = 0;

	uint32_t cat = valid ? smn_read32_at(PCI_DEV(0, 0, 0), TURIN_PCIE_CAT_REGISTER) :
		UINT32_MAX;
	enum pcie_link_speed speed = titanite_riser_speed(&id, cat);

	printk(BIOS_INFO, "Titanite: board ID %#04x revision %#04x\n", id.board, id.revision);
	for (unsigned int i = 0; i < ARRAY_SIZE(risers); i++) {
		struct drivers_amd_opensil_mpio_config *config = risers[i]->chip_info;
		config->speed = speed;
	}
}

struct chip_operations mainboard_ops = { .init = mainboard_init };
