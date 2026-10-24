/* SPDX-License-Identifier: GPL-2.0-only */

#include <console/console.h>
#include <device/i2c_simple.h>
#include <string.h>
#include "board_id.h"

#define BOARD_ID_BUS 5
#define BOARD_ID_EEPROM 0x50

bool amd_server_read_board_id(struct amd_server_board_id *id)
{
	static const uint8_t signature[16] = {
		0xff, 0x72, 0x82, 0x98, 0x5a, 0xb6, 0x61, 0x4e,
		0x8a, 0x5c, 0x1d, 0x66, 0x83, 0x40, 0x2d, 0x1d,
	};
	uint8_t table[32];
	uint8_t mux_address = 0x70, mux_saved, channel;
	bool valid = false;

	memset(id, 0, sizeof(*id));
	if (i2c_read_raw(BOARD_ID_BUS, mux_address, &mux_saved, 1)) {
		mux_address = 0x71;
		if (i2c_read_raw(BOARD_ID_BUS, mux_address, &mux_saved, 1))
			return false;
	}

	channel = 1 << 2;
	if (i2c_write_raw(BOARD_ID_BUS, mux_address, &channel, 1))
		goto restore_mux;
	if (i2c_2ba_read_bytes(BOARD_ID_BUS, BOARD_ID_EEPROM, 0, table, sizeof(table))) {
		channel = 1 << 0;
		if (i2c_write_raw(BOARD_ID_BUS, mux_address, &channel, 1) ||
		    i2c_2ba_read_bytes(BOARD_ID_BUS, BOARD_ID_EEPROM, 0, table, sizeof(table)))
			goto restore_mux;
	}
	if (memcmp(table, signature, sizeof(signature))) {
		printk(BIOS_ERR, "AMD board ID: invalid board ID EEPROM signature\n");
		goto restore_mux;
	}
	id->board = table[16];
	id->revision = table[18];
	valid = true;

restore_mux:
	if (i2c_write_raw(BOARD_ID_BUS, mux_address, &mux_saved, 1)) {
		printk(BIOS_ERR, "AMD board ID: failed to restore board ID mux\n");
		valid = false;
	}
	return valid;
}
