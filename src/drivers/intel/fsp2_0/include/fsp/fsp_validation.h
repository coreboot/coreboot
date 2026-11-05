/* SPDX-License-Identifier: GPL-2.0-only */

#ifndef FSP_VALIDATION_H
#define FSP_VALIDATION_H

#include <fsp/api.h>

#define FSP_VALIDATION_INFO_GUID { \
	0x2a, 0x28, 0x07, 0xcf, 0xd4, 0x85, 0x63, 0x46, \
	0x8a, 0x1f, 0xfe, 0x14, 0x93, 0x08, 0x3f, 0x34  \
}

/**
 * Parse FSP-V result HOBs (gFspVInfoGuid) and log per-test PASS/FAIL summary.
 */
void fspv_display_info(void);

/**
 * Populate FSP-M validation UPD pointer with the pre-memory FSP-V config block.
 *
 * @param mupd Pointer to the FSP-M UPD structure to update.
 */
void fsp_fill_fspm_validation_params(FSPM_UPD *mupd);

/**
 * Populate FSP-S validation UPD pointer with the post-memory FSP-V config block.
 *
 * @param supd Pointer to the FSP-S UPD structure to update.
 */
void fsp_fill_fsps_validation_params(FSPS_UPD *supd);

#endif /* FSP_VALIDATION_H */
