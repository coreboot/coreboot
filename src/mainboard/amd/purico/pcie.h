/* SPDX-License-Identifier: GPL-2.0-only */

#ifndef PURICO_PCIE_H
#define PURICO_PCIE_H

#include <mainboard/amd/common/turin/board_id.h>
#include <mainboard/amd/common/turin/pcie.h>
#include <vendorcode/amd/opensil/turin_poc/mpio/chip.h>

/* Board IDs used by the Purico PCIe policy. */
#define PURICO_BOARD_6A 0x6a
#define PURICO_BOARD_72 0x72
#define PURICO_BOARD_73 0x73

bool purico_board_supported(const struct amd_server_board_id *id);
void purico_pcie_policy(const struct amd_server_board_id *id, uint32_t cat_register,
			struct drivers_amd_opensil_mpio_config *config);

#endif
