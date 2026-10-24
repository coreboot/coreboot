/* SPDX-License-Identifier: GPL-2.0-only */

#ifndef TITANITE_PCIE_H
#define TITANITE_PCIE_H

#include "board_id.h"
#include <mainboard/amd/common/turin/pcie.h>
#include <vendorcode/amd/opensil/turin_poc/mpio/chip.h>


enum pcie_link_speed titanite_riser_speed(const struct amd_server_board_id *id,
					uint32_t cat_register);

#endif
