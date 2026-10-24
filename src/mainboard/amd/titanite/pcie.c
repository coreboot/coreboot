/* SPDX-License-Identifier: GPL-2.0-only */

#include "pcie.h"

enum pcie_link_speed titanite_riser_speed(const struct amd_server_board_id *id,
					uint32_t cat_register)
{
	if ((id->board != TITANITE_4G && id->board != TITANITE_2P2G) ||
	    turin_riser_needs_gen4(id->revision, cat_register))
		return Gen4;
	return MaxSupported;
}
