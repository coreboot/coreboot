/* SPDX-License-Identifier: GPL-2.0-only */

#include <amdblocks/smn.h>
#include <console/console.h>
#include <device/device.h>
#include <static.h>
#include <types.h>
#include "pcie.h"

static void mainboard_init(void *unused)
{
	struct amd_server_board_id id;
	bool valid = amd_server_read_board_id(&id);
	if (!valid)
		id.board = 0;

	uint32_t cat = valid && purico_board_supported(&id) ?
		smn_read32_at(PCI_DEV(0, 0, 0), TURIN_PCIE_CAT_REGISTER) : UINT32_MAX;
	struct device *common_links[] = { DEV_PTR(gpp_bridge_0_0_a), DEV_PTR(gpp_bridge_1_0_a) };
	printk(BIOS_INFO, "Purico: board ID %#04x revision %#04x, CAT register %#010x\n",
		id.board, id.revision, cat);
	for (unsigned int i = 0; i < ARRAY_SIZE(common_links); i++)
		purico_pcie_policy(&id, cat, common_links[i]->chip_info);
}

struct chip_operations mainboard_ops = { .init = mainboard_init };
