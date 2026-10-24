/* SPDX-License-Identifier: GPL-2.0-only */

#ifndef AMD_TURIN_BOARD_PCIE_H
#define AMD_TURIN_BOARD_PCIE_H

#include <stdbool.h>
#include <stdint.h>

/* Socket-zero CAT identification field used by the board's riser policy. */
#define TURIN_PCIE_CAT_REGISTER	0x5d268
#define TURIN_PCIE_CAT_ID_SHIFT	22
#define TURIN_PCIE_CAT_ID_MASK	3

/* Early board revisions require the Gen4 riser limit. */
static inline bool turin_riser_needs_gen4(uint8_t revision, uint32_t cat)
{
	return cat == UINT32_MAX || revision == 0 ||
		(revision == 1 &&
		 ((cat >> TURIN_PCIE_CAT_ID_SHIFT) & TURIN_PCIE_CAT_ID_MASK) == 1);
}

#endif
