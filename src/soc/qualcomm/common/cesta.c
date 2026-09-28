/* SPDX-License-Identifier: GPL-2.0-only */

#include <console/console.h>
#include <device/mmio.h>
#include <soc/cesta.h>
#include <soc/cmd_db.h>
#include <types.h>

static int cesta_get_hlvl(const char *res_name, u16 vlvl)
{
	const u16 *vlvl_table;
	size_t len;
	int i;

	vlvl_table = cmd_db_read_aux_data(res_name, &len);
	if (!vlvl_table || len < sizeof(u16)) {
		printk(BIOS_ERR, "CESTA: no aux data for %s\n", res_name);
		return -1;
	}

	for (i = 0; i < len / sizeof(u16); i++) {
		if (vlvl_table[i] >= vlvl)
			return i;
	}

	printk(BIOS_ERR, "CESTA: vlvl 0x%x exceeds max 0x%x for %s\n",
	       vlvl, vlvl_table[len / sizeof(u16) - 1], res_name);
	return -1;
}

static enum cb_err cesta_write_perf_levels(uintptr_t crmc_base, size_t vcd,
					   const struct cesta_perf_level *levels,
					   size_t count)
{
	for (size_t perf = 0; perf < count; perf++) {
		const struct cesta_perf_level *lvl = &levels[perf];

		for (u8 i = 0; i < lvl->num_ldos; i++)
			write32((void *)(crmc_base + CRMC_VCD_PERF_VOL_LUT(vcd, perf,
				lvl->ldo_slots[i])), lvl->ldo_enable);

		int cx_hlvl = cesta_get_hlvl("cx.lvl", lvl->cx_mx_vlvl);
		int mx_hlvl = cesta_get_hlvl("mx.lvl", lvl->cx_mx_vlvl);
		if (cx_hlvl < 0 || mx_hlvl < 0)
			return CB_ERR;

		write32((void *)(crmc_base + CRMC_VCD_PERF_VOL_LUT(vcd, perf, lvl->cx_slot)),
			(u32)cx_hlvl);
		write32((void *)(crmc_base + CRMC_VCD_PERF_VOL_LUT(vcd, perf, lvl->mx_slot)),
			(u32)mx_hlvl);
		write32((void *)(crmc_base + CRMC_VCD_PERF_VOL_LUT(vcd, perf, lvl->xo_slot)),
			lvl->xo_val);
		write32((void *)(crmc_base + CRMC_VCD_PERF_CFG_RCGR(vcd, perf)),
			lvl->rcgr_cfg);
	}

	printk(BIOS_DEBUG, "CESTA: VCD %zu perf complete\n", vcd);

	write32((void *)(crmc_base + CRMC_VCD_EN(vcd)), CRMC_VCD_ENABLE);

	printk(BIOS_DEBUG, "CESTA: VCD %zu enabled\n", vcd);

	return CB_SUCCESS;
}

enum cb_err cesta_init(const struct cesta_config *cfg)
{
	uintptr_t addr;
	u32 db_addr;
	int hlvl;
	size_t i;

	if (!cfg) {
		printk(BIOS_ERR, "CESTA: null config\n");
		return CB_ERR;
	}

	for (i = 0; i < cfg->seq_count; i++)
		write32((void *)(cfg->crmc_base + CRMC_SEQ_MEM(i)), cfg->seq[i]);

	for (i = 0; i < cfg->branch_count; i++)
		write32((void *)(cfg->crmc_base + CRMC_SEQ_BR_ADDR(i)), cfg->branches[i]);

	for (i = 0; i < cfg->reg_count; i++) {
		const struct cesta_reg_entry *e = &cfg->regs[i];

		addr = e->base + e->offset;

		switch (e->type) {
		case CESTA_REG_RAW:
			write32((void *)addr, e->raw_val);
			break;

		case CESTA_REG_CMD_DB_ADDR:
			db_addr = cmd_db_read_addr(e->cmd_db.res_name);
			if (!db_addr) {
				printk(BIOS_ERR, "CESTA: no addr for %s\n",
				       e->cmd_db.res_name);
				return CB_ERR;
			}
			write32((void *)addr, db_addr + e->cmd_db.res_offset);
			break;

		case CESTA_REG_HLVL:
			hlvl = cesta_get_hlvl(e->hlvl.res_name, e->hlvl.vlvl);
			if (hlvl < 0)
				return CB_ERR;
			write32((void *)addr, (u32)hlvl);
			break;

		default:
			printk(BIOS_ERR, "CESTA: unknown type %d at entry %zu\n",
			       e->type, i);
			return CB_ERR;
		}
	}

	printk(BIOS_DEBUG, "CESTA: VCD regs programmed\n");

	for (i = cfg->first_vcd; i < cfg->num_vcds; i++) {
		if (cesta_write_perf_levels(cfg->crmc_base, i,
					    cfg->vcd_perfs[i].levels,
					    cfg->vcd_perfs[i].count) != CB_SUCCESS)
			return CB_ERR;
	}

	write32((void *)(cfg->crm_common_base + CRMCOMMON_ENABLE_OFFSET), CRMCOMMON_ENABLE);

	printk(BIOS_INFO, "CESTA: initialized\n");

	return CB_SUCCESS;
}
