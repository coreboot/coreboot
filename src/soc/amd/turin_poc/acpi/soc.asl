/* SPDX-License-Identifier: GPL-2.0-only */

#include <soc/amd/common/acpi/cxl_root.asl>
#include "globalnvs.asl"

#define TURIN_ROOT_BRIDGE(acpi_name, uid, status) \
	CXL_ROOT_BRIDGE(acpi_name, uid) \
	Scope(acpi_name) { \
		Name(RBEN, status) \
		Method(_STA, 0, NotSerialized) { Return(RBEN) } \
	}

Scope(\_SB) {
	/* global utility methods expected within the \_SB scope */
	#include <arch/x86/acpi/globutil.asl>

	#include <soc/amd/common/acpi/gpio_bank_lib.asl>

	#include <soc/amd/common/acpi/osc.asl>

	#include "pci_int_defs.asl"

	#include "mmio.asl"

	/* The primary FCH is on the first root bridge. Keep it visible if its
	 * SSDT fragment is unavailable; other roots follow fabric discovery.
	 */
	TURIN_ROOT_BRIDGE(S0B0, 0, 0x0f)
	TURIN_ROOT_BRIDGE(S0B1, 1, Zero)
	TURIN_ROOT_BRIDGE(S0B2, 2, Zero)
	TURIN_ROOT_BRIDGE(S0B3, 3, Zero)
	TURIN_ROOT_BRIDGE(S0B4, 4, Zero)
	TURIN_ROOT_BRIDGE(S0B5, 5, Zero)
	TURIN_ROOT_BRIDGE(S0B6, 6, Zero)
	TURIN_ROOT_BRIDGE(S0B7, 7, Zero)
	#if CONFIG_MAX_SOCKET > 1
	TURIN_ROOT_BRIDGE(S1B0, 8, Zero)
	TURIN_ROOT_BRIDGE(S1B1, 9, Zero)
	TURIN_ROOT_BRIDGE(S1B2, 10, Zero)
	TURIN_ROOT_BRIDGE(S1B3, 11, Zero)
	TURIN_ROOT_BRIDGE(S1B4, 12, Zero)
	TURIN_ROOT_BRIDGE(S1B5, 13, Zero)
	TURIN_ROOT_BRIDGE(S1B6, 14, Zero)
	TURIN_ROOT_BRIDGE(S1B7, 15, Zero)
	#endif

	#include "cxl_root_dev.asl"

	Scope(S0B0) {
		#include "resources.asl"
		#include <soc/amd/common/acpi/lpc.asl>
	} /* End S0B0 scope */

	#include "ioapic_routing.asl"
} /* End \_SB scope */

#include <soc/amd/common/acpi/alib.asl>

#include <soc/amd/common/acpi/platform.asl>

#include <soc/amd/common/acpi/sleepstates.asl>

/*
 * Platform Notify
 *
 * This is called by soc/amd/common/acpi/platform.asl.
 */
Method (PNOT)
{
}
