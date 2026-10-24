/* SPDX-License-Identifier: GPL-2.0-only */

#ifndef TITANITE_BACKPLANE_H
#define TITANITE_BACKPLANE_H

#include <stdbool.h>
#include <stdint.h>
#include "board_id.h"
#include <vendorcode/amd/opensil/turin_poc/mpio/chip.h>

#define TITANITE_HFCS_PER_SOCKET 4

bool titanite_full_nvme_strap(void);
bool titanite_hfc_config(const struct amd_server_board_id *id, bool full_nvme,
			unsigned int socket, unsigned int connector,
			struct drivers_amd_opensil_mpio_config *config);

#endif
