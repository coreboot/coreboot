/* SPDX-License-Identifier: GPL-2.0-only */

#include <string.h>
#include "backplane.h"

/* Host connector configuration is independent of drive-connector occupancy. */
bool titanite_hfc_config(const struct amd_server_board_id *id, bool full_nvme,
			unsigned int socket, unsigned int connector,
			struct drivers_amd_opensil_mpio_config *config)
{
	memset(config, 0, sizeof(*config));
	if (socket > 1 || connector >= TITANITE_HFCS_PER_SOCKET ||
	    (id->board != TITANITE_4G && id->board != TITANITE_2P2G))
		return false;

	/* 2P2G always uses standard; 4G revision 3 overrides a high GPIO6. */
	full_nvme = full_nvme && id->board == TITANITE_4G && id->revision != 3;
	if (connector >= 2 &&
	    (full_nvme ? connector != 2 : socket != 1))
		return false;

	config->type = IFTYPE_UBM_HFC;
	config->gpio_group = 1;
	config->speed = Gen4;
	config->target_speed = Gen4;
	config->aspm = L1;
	config->ubm_switch_address[0] = 0x72;
	config->ubm_switch_select[0] = 1;
	if (connector < 2) {
		config->start_lane = id->board == TITANITE_2P2G ?
			64 + 16 * connector : (connector ? 16 : 32);
		config->end_lane = config->start_lane + 15;
		config->slot_num = 10 + 8 * socket + 4 * connector;
		config->ubm_switch_address[1] = 0x70;
		config->ubm_switch_select[1] = 2 * socket + connector;
	} else {
		config->start_lane = full_nvme ? (socket ? 64 : 80) :
			8 + 4 * (connector - 2);
		config->end_lane = config->start_lane + (full_nvme ? 15 : 3);
		config->ubm_switch_address[1] = 0x71;
		config->ubm_switch_select[1] = full_nvme ? socket : connector - 2;
		config->slot_num = 26 + 4 * config->ubm_switch_select[1];
		/* NPEM is available on x16 backplanes, not the standard P0 HFCs. */
		config->ubm_disable_npem = !full_nvme;
	}
	return true;
}
