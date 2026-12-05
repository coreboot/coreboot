/* SPDX-License-Identifier: GPL-2.0-only */

#include <console/console.h>
#include <soc/meminit.h>
#include <soc/romstage.h>
#include <spd.h>
#include <spd_bin.h>
#include "gpio.h"

static const struct mb_cfg ddr4_mem_config = {
	.UserBd = BOARD_TYPE_MOBILE,
	.dq_pins_interleaved = 0,
	.vref_ca_config = 2,
	.ect = 0,
};

void mainboard_memory_init_params(FSPM_UPD *memupd)
{
	FSP_M_CONFIG *mem_cfg = &memupd->FspmConfig;

	struct spd_info module_spd_info = {
		.read_type = READ_SPD_MEMPTR,
	};

	/* The only SO-DIMM slot is routed to channel 0, SPD at 0x50 */
	struct spd_block blk = {
		.addr_map = { 0x50 },
	};

	gpio_configure_pads(gpio_table, ARRAY_SIZE(gpio_table));

	get_spd_smbus(&blk);
	dump_spd_info(&blk);

	if (blk.spd_array[0] == NULL)
		die("No memory detected. Insert DIMM module");

	if (blk.spd_array[0][SPD_MEMORY_TYPE] != SPD_MEMORY_TYPE_DDR4_SDRAM)
		die("Unsupported memory type 0x%02x, DDR4 SO-DIMM required",
		    blk.spd_array[0][SPD_MEMORY_TYPE]);

	module_spd_info.spd_spec.spd_data_ptr_info.spd_data_ptr = (uintptr_t)blk.spd_array[0];
	module_spd_info.spd_spec.spd_data_ptr_info.spd_data_len = blk.len;

	/* Only channel 0 is populated */
	memcfg_init(mem_cfg, &ddr4_mem_config, &module_spd_info, true);

	/* Return to coreboot if memory training fails */
	mem_cfg->ExitOnFailure = 1;

	/* Disable DIMM 1 on channel 0 */
	mem_cfg->DisableDimmChannel0 = 2;
	/* Disable both DIMMs on channel 1 */
	mem_cfg->DisableDimmChannel1 = 3;

	mem_cfg->Lp4DqsOscEn = 0;
}
