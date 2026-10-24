/* SPDX-License-Identifier: GPL-2.0-only */

#include <bootstate.h>
#include <cbmem.h>
#include <cpu/amd/mtrr.h>
#include <string.h>
#include <vendorcode/amd/opensil/opensil.h>

#include "opensil.h"

/*
 * This structure definition must align exactly with the MEMORY_HOLE_DESCRIPTOR structure
 * defined in openSIL to ensure accurate casting.
 */
typedef struct {
	uint64_t base;
	uint64_t size;
	uint32_t type;
	uint32_t reserved;
} HOLE_INFO;

enum memory_kind {
	USABLE_RAM,
	RESERVED_RAM,
	MMIO,
};

static void publish_interval(struct device *dev, unsigned long *idx, uint64_t start,
			     uint64_t end, enum memory_kind kind)
{
	if (kind == MMIO)
		mmio_range(dev, (*idx)++, start, end - start);
	else if (kind == RESERVED_RAM)
		reserved_ram_range(dev, (*idx)++, start, end - start);
	else
		ram_from_to(dev, (*idx)++, start, end);
}

/* Publish upper DRAM as RAM/reserved/MMIO intervals derived from the openSIL hole map. */
void amd_opensil_add_memmap(struct device *dev, unsigned long *idx)
{
	uint64_t top_of_mem = 0;
	uint32_t n_holes = 0;
	void *hole_info = NULL;

	/* Account for UMA and TSEG */
	const uint32_t mem_usable = cbmem_top();
	const uint32_t top_mem = ALIGN_DOWN(get_top_of_mem_below_4gb(), 1 * MiB);
	if (mem_usable != top_mem)
		reserved_ram_from_to(dev, (*idx)++, mem_usable, top_mem);

	/* Holes in upper DRAM */
	opensil_get_hole_info(&n_holes, &top_of_mem, &hole_info);
	if (n_holes > CONFIG_OPENSIL_MAX_HOLES || (hole_info == NULL && n_holes)) {
		printk(BIOS_ERR, "OpenSIL: invalid memory hole map; omitting upper DRAM\n");
		return;
	}

	/* Check if we're done */
	if (top_of_mem <= 4ULL * GiB)
		return;

	const HOLE_INFO *holes = hole_info;

	/* Reject wrapping extents before advertising any upper memory as usable. */
	for (size_t hole = 0; hole < n_holes; hole++) {
		if (holes[hole].size > UINT64_MAX - holes[hole].base) {
			printk(BIOS_ERR, "OpenSIL: memory hole wraps; omitting upper DRAM\n");
			return;
		}
	}

	/*
	 * Sweep the hole boundaries without modifying openSIL's array.
	 * Splitting at every boundary handles unsorted and overlapping holes;
	 * MMIO takes precedence over reserved RAM where their extents overlap.
	 * Bound every emitted interval to installed memory above 4 GiB.
	 */
	uint64_t cursor = 4ULL * GiB;
	uint64_t start = cursor;
	enum memory_kind previous = USABLE_RAM;
	while (cursor < top_of_mem) {
		uint64_t next = top_of_mem;
		bool reserved = false, mmio = false;

		for (size_t hole = 0; hole < n_holes; hole++) {
			const uint64_t base = holes[hole].base;
			const uint64_t end = base + holes[hole].size;

			if (!holes[hole].size || end <= cursor || base >= top_of_mem)
				continue;
			if (base > cursor) {
				next = MIN(next, base);
				continue;
			}
			next = MIN(next, end);
			reserved = true;
			const char *type = opensil_get_hole_info_type(holes[hole].type);
			if (!strcmp(type, "MMIO") || !strcmp(type, "UMA"))
				mmio = true;
		}

		const enum memory_kind kind = mmio ? MMIO : reserved ? RESERVED_RAM : USABLE_RAM;

		if (kind != previous && cursor > start) {
			publish_interval(dev, idx, start, cursor, previous);
			start = cursor;
		}
		previous = kind;
		cursor = next;
	}
	publish_interval(dev, idx, start, cursor, previous);
}

static void print_memory_holes(void *unused)
{
	uint64_t top_of_mem = 0;
	uint32_t n_holes = 0;
	void *hole_info = NULL;

	opensil_get_hole_info(&n_holes, &top_of_mem, &hole_info);
	if (n_holes > CONFIG_OPENSIL_MAX_HOLES || (hole_info == NULL && n_holes))
		return;

	HOLE_INFO *holes = (HOLE_INFO *)hole_info;

	printk(BIOS_DEBUG, "APOB: top of memory 0x%016llx\n", top_of_mem);
	printk(BIOS_DEBUG, "The following holes are reported in APOB\n");
	for (size_t hole = 0; hole < n_holes; hole++) {
		printk(BIOS_DEBUG, "  Base: 0x%016llx, Size: 0x%016llx, Type: %02d:%s\n",
			holes[hole].base, holes[hole].size, holes[hole].type,
			opensil_get_hole_info_type(holes[hole].type));
	}
}

BOOT_STATE_INIT_ENTRY(BS_DEV_RESOURCES, BS_ON_ENTRY, print_memory_holes, NULL);
