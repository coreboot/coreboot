/* SPDX-License-Identifier: GPL-2.0-only */

#include <FCH/FchMultiFch-api.h>
#include <console/console.h>

#include "../opensil.h"

enum cb_err opensil_get_fch_acpimmio_base(unsigned int socket, uint64_t *base)
{
	const FCHMULTIFCH_OUTPUT_BLK *fch =
		SilFindStructure(SilId_MultiFchClass, SIL_RESERVED_0358);

	if (!fch || !fch->NumberOfSockets || fch->NumberOfSockets > CONFIG_MAX_SOCKET ||
	    fch->NumberOfDiePerSocket != 1 || fch->ArraySize != fch->NumberOfSockets ||
	    socket >= fch->NumberOfSockets || socket >= ARRAY_SIZE(fch->HasFchModule) ||
	    !fch->HasFchModule[socket]) {
		printk(BIOS_ERR, "OpenSIL: missing or invalid FCH data for socket %u\n", socket);
		return CB_ERR;
	}

	*base = fch->FchAcpiMmioBase[socket];
	return CB_SUCCESS;
}
