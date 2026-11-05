/* SPDX-License-Identifier: GPL-2.0-only */

#include <fsp/fsp_validation.h>
#include <fsp/util.h>

#define FSPV_CONFIG_REVISION	1

#define FSPV_PREMEM_CONFIG_GUID { \
	0x54, 0xf6, 0xd4, 0x26, 0xa1, 0x70, 0x61, 0x43, \
	0x88, 0x43, 0x5d, 0xd1, 0xe5, 0xc5, 0x59, 0x42  \
}

#define FSPV_POSTMEM_CONFIG_GUID { \
	0x51, 0xda, 0xf4, 0x19, 0x3e, 0xc9, 0xf4, 0x4c, \
	0xa0, 0x78, 0x7d, 0xf5, 0x90, 0x7d, 0xce, 0xc9  \
}

enum fspv_test_id {
	FSPV_RUN_NO_TESTS	= 0x0000,
	FSPV_RUN_ALL_TESTS	= 0xffff,
};

/*
 * Matches Intel OneSiliconPkg CONFIG_BLOCK_HEADER (28 bytes) +
 * FSPV_PREMEM_CONFIG / FSPV_POSTMEM_CONFIG (16 bytes) = 44 bytes.
 */
struct fspv_config_block_header {
	struct hob_header hob;
	uint32_t hob_reserved;
	uint8_t guid[16];
	uint8_t revision;
	uint8_t attributes;
	uint8_t reserved_bytes[2];
};

struct fspv_config {
	struct fspv_config_block_header header;
	uint32_t test_id;
	uint8_t reserved_bytes[12];
};

_Static_assert(sizeof(struct fspv_config_block_header) == 28,
	       "FSP-V config block header size mismatch");
_Static_assert(sizeof(struct fspv_config) == 44,
	       "FSP-V config block size mismatch");

static const struct fspv_config fspm_validation_cfg = {
	.header = {
		.hob = {
			.type = HOB_TYPE_GUID_EXTENSION,
			.length = sizeof(struct fspv_config),
		},
		.guid = FSPV_PREMEM_CONFIG_GUID,
		.revision = FSPV_CONFIG_REVISION,
	},
	.test_id = FSPV_RUN_ALL_TESTS,
};

static const struct fspv_config fsps_validation_cfg = {
	.header = {
		.hob = {
			.type = HOB_TYPE_GUID_EXTENSION,
			.length = sizeof(struct fspv_config),
		},
		.guid = FSPV_POSTMEM_CONFIG_GUID,
		.revision = FSPV_CONFIG_REVISION,
	},
	.test_id = FSPV_RUN_ALL_TESTS,
};

void fsp_fill_fspm_validation_params(FSPM_UPD *mupd)
{
	mupd->FspmConfig.FspmValidationPtr = (uintptr_t)&fspm_validation_cfg;
}

void fsp_fill_fsps_validation_params(FSPS_UPD *supd)
{
	supd->FspsConfig.FspsValidationPtr = (uintptr_t)&fsps_validation_cfg;
}
