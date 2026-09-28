/* SPDX-License-Identifier: GPL-2.0-only */

#ifndef __SOC_QUALCOMM_CESTA_H__
#define __SOC_QUALCOMM_CESTA_H__

#include <types.h>

/* Register block stride constants */
#define CRMC_VCD_STRIDE         0x360  /* VCD register block size */
#define CRMC_PERF_LVL_STRIDE    0x038  /* perf level block size within a VCD */
#define CRMV_RAIL_STRIDE        0x040  /* voltage rail register block size */
#define CRMV_TCS_CMD_STRIDE     0x008  /* TCS command entry size within a rail */
#define CRMBPT_NODE_STRIDE      0x014  /* bus pass-through node block size */

/* CRMC register offsets: vcd=VCD index, perf=perf level, gpr/slot/cbc/thresh=sub-index */
#define CRMC_VCD_EN(vcd)                        (0x0048 + (CRMC_VCD_STRIDE * (vcd)))
#define CRMC_VCD_NUM_CBC(vcd)                   (0x006C + (CRMC_VCD_STRIDE * (vcd)))
#define CRMC_VCD_RCGR_CFG_ADDR(vcd)             (0x0070 + (CRMC_VCD_STRIDE * (vcd)))
#define CRMC_VCD_RCGR_CMD_ADDR(vcd)             (0x0074 + (CRMC_VCD_STRIDE * (vcd)))
#define CRMC_VCD_PWR_OVRD_MASK(vcd)             (0x009C + (CRMC_VCD_STRIDE * (vcd)))
#define CRMC_VCD_PWR_OVRD_VAL(vcd)              (0x00A0 + (CRMC_VCD_STRIDE * (vcd)))
#define CRMC_VCD_CLK_GATE_THRESH(vcd, thresh)   (0x00F0 + (CRMC_VCD_STRIDE * (vcd)) + (0x4 * (thresh)))
#define CRMC_VCD_GPR(vcd, gpr)                  (0x0100 + (CRMC_VCD_STRIDE * (vcd)) + (0x4 * (gpr)))
#define CRMC_VCD_PERF_CFG_RCGR(vcd, perf)       (0x01A0 + (CRMC_VCD_STRIDE * (vcd)) + (CRMC_PERF_LVL_STRIDE * (perf)))
#define CRMC_VCD_PERF_VOL_LUT(vcd, perf, slot)  (0x01A8 + (CRMC_VCD_STRIDE * (vcd)) + (CRMC_PERF_LVL_STRIDE * (perf)) + (0x4 * (slot)))
#define CRMC_VCD_CBCn_ADDR(vcd, cbc)            (0x0180 + (CRMC_VCD_STRIDE * (vcd)) + (0x4 * (cbc)))
#define CRMC_SEQ_MEM(word)                      (0x1878 + (0x4 * (word)))
#define CRMC_SEQ_BR_ADDR(branch)                (0x17F8 + (0x4 * (branch)))
#define CRMC_VCD_ENABLE                         0x1

/* CRMV register offsets: rail=rail index (0..10), tcs_cmd=TCS command index */
#define CRMV_RAIL_EN(rail)                      (0x0000 + (CRMV_RAIL_STRIDE * (rail)))
#define CRMV_RAIL_TCS_CMD_ADDR(rail, tcs_cmd)   (0x0038 + (CRMV_RAIL_STRIDE * (rail)) + (CRMV_TCS_CMD_STRIDE * (tcs_cmd)))

#define CRMCOMMON_ENABLE_OFFSET                 0x000C
#define CRMCOMMON_ENABLE                        0x1

/* CRMBPT register offsets: node=pass-through node index (0..3) */
#define CRMBPT_ND_TCS_CMD_ADDR(node)            (0x0004 + (CRMBPT_NODE_STRIDE * (node)))
#define CRMBPT_ND_TCS_CMD_CTRL(node)            (0x0008 + (CRMBPT_NODE_STRIDE * (node)))
#define CRMBPT_ND_TCS_CMD_ENABLE(node)          (0x0010 + (CRMBPT_NODE_STRIDE * (node)))

#define CESTA_VLVL_LOW_SVS  0x0040
#define CESTA_VLVL_NOM      0x0100

#define CESTA_MAX_LDO_SLOTS  6

struct cesta_perf_level {
	u8  ldo_slots[CESTA_MAX_LDO_SLOTS]; /* CRMV slot indices for LDO rails */
	u8  num_ldos;    /* number of active LDO slots */
	u8  cx_slot;     /* CRMV slot for cx.lvl ARC resource */
	u8  mx_slot;     /* CRMV slot for mx.lvl ARC resource */
	u8  xo_slot;     /* CRMV slot for xo.lvl ARC resource */
	u8  ldo_enable;  /* 0=off (D3 Cold/Sleep), 1=on (Active) */
	u16 cx_mx_vlvl;  /* CESTA_VLVL_LOW_SVS or CESTA_VLVL_NOM */
	u32 xo_val;      /* value for xo_slot: 0xFFFFFFFF=sentinel (stop CRMC), 0x0=release xo vote (D3 Cold) */
	u32 rcgr_cfg;    /* PCIe speed: 0x1=Gen1/2, 0x605=Gen3+ */
};

struct cesta_vcd_perf {
	const struct cesta_perf_level *levels;
	size_t count;
};

enum cesta_reg_type {
	CESTA_REG_RAW = 0,
	CESTA_REG_CMD_DB_ADDR,
	CESTA_REG_HLVL,
};

struct cesta_reg_entry {
	uintptr_t base;
	u32 offset;
	enum cesta_reg_type type;
	union {
		u32 raw_val;
		struct {
			const char *res_name;
			u32 res_offset;
		} cmd_db;
		struct {
			const char *res_name;
			u16 vlvl;
		} hlvl;
	};
};

struct cesta_config {
	uintptr_t crmc_base;
	const u32 *seq;
	size_t seq_count;
	const u32 *branches;
	size_t branch_count;
	const struct cesta_reg_entry *regs;
	size_t reg_count;
	const struct cesta_vcd_perf *vcd_perfs;
	size_t num_vcds;
	size_t first_vcd;
	uintptr_t crm_common_base;
};

enum cb_err cesta_init(const struct cesta_config *cfg);

#endif /* __SOC_QUALCOMM_CESTA_H__ */
