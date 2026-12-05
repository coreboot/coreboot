/* SPDX-License-Identifier: GPL-2.0-only */

#include <device/device.h>
#include <fsp/api.h>
#include <soc/ramstage.h>

/*
 * Root ports used by the board: RP1-RP4 and RP7 carry the five Intel
 * I226-V NICs; RP5 is the M.2 M-key SSD slot. RP6 is not used.
 */
static const unsigned int used_root_ports[] = { 0, 1, 2, 3, 4, 6 };

void mainboard_silicon_init_params(FSP_S_CONFIG *silconfig)
{
	/* Limit the package C-state to C6, the configuration validated on this board */
	silconfig->PkgCStateLimit = 3;

	/*
	 * Keep C1E disabled. FSP enables it by default; Linux turns it off
	 * at boot but not after S3 resume, where it cost about 8% of the
	 * throughput with all Ethernet ports under load.
	 */
	silconfig->C1e = 0;

	/*
	 * The factory firmware disables ASPM and L1 substates on these
	 * root ports; do the same and keep clock power management off.
	 */
	for (size_t i = 0; i < ARRAY_SIZE(used_root_ports); i++) {
		const unsigned int rp = used_root_ports[i];

		silconfig->PcieRpAspm[rp] = 0;
		silconfig->PcieRpL1Substates[rp] = 0;
		silconfig->PcieRpEnableCpm[rp] = 0;
	}
}

struct chip_operations mainboard_ops = {
};
