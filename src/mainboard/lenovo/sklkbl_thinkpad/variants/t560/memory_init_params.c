/* SPDX-License-Identifier: GPL-2.0-only */

#include <assert.h>
#include <console/console.h>
#include <device/device.h>
#include <soc/romstage.h>
#include <spd_bin.h>
#include <string.h>
#include "mainboard/lenovo/sklkbl_thinkpad/variant.h"

void mainboard_memory_init_params(FSPM_UPD *mupd)
{
	/* Rcomp values confirmed working on hardware */
	const u16 rcomp_resistors[3] = { 121, 81, 100 };
	const u16 rcomp_targets[5]   = { 100, 40, 20, 20, 26 };

	FSP_M_CONFIG *mem_cfg = &mupd->FspmConfig;

	struct spd_block blk = {
		.addr_map = { 0x50, 0x51 },
	};

	assert(sizeof(mem_cfg->RcompResistor) == sizeof(rcomp_resistors));
	assert(sizeof(mem_cfg->RcompTarget)   == sizeof(rcomp_targets));

	get_spd_smbus(&blk);
	dump_spd_info(&blk);

	memcpy(mem_cfg->RcompResistor, rcomp_resistors, sizeof(mem_cfg->RcompResistor));
	memcpy(mem_cfg->RcompTarget,   rcomp_targets,   sizeof(mem_cfg->RcompTarget));

	mem_cfg->DqPinsInterleaved = 0;	/* non-interleave pin map */
	mem_cfg->CaVrefConfig      = 0;	/* VREF_CA shared by both channels */
	mem_cfg->MemorySpdDataLen  = blk.len;

	/* Channel 0 (MemorySpdPtr00) must be populated first for single-channel */
	if (blk.spd_array[0]) {
		mem_cfg->MemorySpdPtr00 = (uintptr_t)blk.spd_array[0];
		mem_cfg->MemorySpdPtr10 = (uintptr_t)blk.spd_array[1];
	} else {
		mem_cfg->MemorySpdPtr00 = (uintptr_t)blk.spd_array[1];
		mem_cfg->MemorySpdPtr10 = (uintptr_t)blk.spd_array[0];
	}
}

/* Required by variant.h. T560 reads all SPDs from SMBus, so no SKU GPIO. */
uint8_t variant_memory_sku(void)
{
	return 0;
}
