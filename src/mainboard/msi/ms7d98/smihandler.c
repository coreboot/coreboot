/* SPDX-License-Identifier: GPL-2.0-only */

#include <cpu/x86/smm.h>
#include <intelblocks/pmclib.h>
#include <option.h>
#include <soc/pm.h>

void mainboard_smi_sleep_finalize(u8 slp_typ)
{
	u16 pm1_en = pmc_read_pm1_enable();

	if (get_uint_option("wake_on_lan", 0))
		pm1_en &= ~PCIEXPWAK_DIS;
	else
		pm1_en |= PCIEXPWAK_DIS;

	pmc_enable_pm1(pm1_en);
}
