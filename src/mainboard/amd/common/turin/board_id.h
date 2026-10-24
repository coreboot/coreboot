/* SPDX-License-Identifier: GPL-2.0-only */

#ifndef AMD_SERVER_BOARD_ID_H
#define AMD_SERVER_BOARD_ID_H

#include <stdbool.h>
#include <stdint.h>

struct amd_server_board_id {
	uint8_t board;
	uint8_t revision;
};

bool amd_server_read_board_id(struct amd_server_board_id *id);

#endif
