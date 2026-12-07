/* SPDX-License-Identifier: GPL-2.0-only */

#include <acpi/acpi.h>
DefinitionBlock (
	"dsdt.aml",
	"DSDT",
	ACPI_DSDT_REV_2,
	OEM_ID,
	ACPI_TABLE_CREATOR,
	0x00010001	/* OEM Revision */
	)
{
	#include <acpi/dsdt_top.asl>

	#include <soc.asl>
	#include "acpi/acp.asl"

	// ATPX skeleton
	Scope(\_SB.PCI0.GP19) // PCI 0:3.1
	{
		#include <soc/amd/common/acpi/dgpu_boco_atpx.asl>
	}

	Scope(\_SB.PCI0.LPCB)
	{
		#include "acpi/ec.asl"
	}

	Scope(\_SB) {
		/* Called from _WAK */
		Method (MWAK, 1)
		{
			\_SB.PCI0.LPCB.EC0.EWAK (Arg0)
		}

		/* Called from _PTS */
		Method (MPTS, 1)
		{
			\_SB.PCI0.LPCB.EC0.EPTS (Arg0)
		}

		/* uPEP _DSM notification */
		Method (MPHK, 1)
		{
			\_SB.PCI0.LPCB.EC0.EPHK (Arg0)
		}
	}
}
