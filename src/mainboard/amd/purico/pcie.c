/* SPDX-License-Identifier: GPL-2.0-only */

#include "pcie.h"

bool purico_board_supported(const struct amd_server_board_id *id)
{

	return id->board == PURICO_BOARD_6A || id->board == PURICO_BOARD_72 ||
		id->board == PURICO_BOARD_73;
}

void purico_pcie_policy(const struct amd_server_board_id *id, uint32_t cat_register,
			struct drivers_amd_opensil_mpio_config *config)
{

	if (config->type != IFTYPE_PCIE || config->speed != MaxSupported ||
	    !((config->start_lane == 48 && config->end_lane == 63 && config->slot_num == 1) ||
	      (config->start_lane == 16 && config->end_lane == 31 && config->slot_num == 9)))
		return;

	if (!purico_board_supported(id) || turin_riser_needs_gen4(id->revision, cat_register))
		config->speed = Gen4;
}
