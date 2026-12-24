/* SPDX-License-Identifier: GPL-2.0-only */

#ifndef _SOC_QUALCOMM_QCLIB_COMMON_H__
#define _SOC_QUALCOMM_QCLIB_COMMON_H__

#include <stdbool.h>

/* coreboot & QCLib I/F definitions */

/* string field lengths */
#define QCLIB_MAGIC_NUMBER_LENGTH 8
#define QCLIB_FMAP_NAME_LENGTH 24
#define QCLIB_TE_NAME_LENGTH 24

/* FMAP_REGION names */
#define QCLIB_FR_LIMITS_CFG_DATA   "RO_LIMITS_CFG"

/* TE_NAME (table entry name) */
#define QCLIB_TE_DDR_INFORMATION   "ddr_information"
#define QCLIB_TE_QCLIB_LOG_BUFFER  "qclib_log_buffer"
#define QCLIB_TE_DCB_SETTINGS      "dcb_settings"
#define QCLIB_TE_DELTA_DCB_SETTINGS "delta_dcb_settings"
#define QCLIB_TE_CDT_SETTINGS      "cdt_settings"
#define QCLIB_TE_PMIC_SETTINGS     "pmic_settings"
#define QCLIB_TE_DDR_TRAINING_DATA "ddr_training_data"
#define QCLIB_TE_LIMITS_CFG_DATA   "limits_cfg_data"
#define QCLIB_TE_QCSDI             "qcsdi"
#define QCLIB_TE_MEM_CHIP_INFO     "mem_chip_info"
#define QCLIB_TE_DTB_SETTINGS      "dtb"
#define QCLIB_TE_CPR_SETTINGS	   "cpr_settings"
#define QCLIB_TE_SHRM_META_SETTINGS	"shrm_metadata"
#define QCLIB_TE_AOP_META_SETTINGS      "aop_metadata"
#define QCLIB_TE_AOP_DEVCFG_META_SETTINGS	"aop_cfg_metadata"
#define QCLIB_TE_APDP_META_SETTINGS	"apdp_metadata"
#define QCLIB_TE_RAMDUMP_META_SETTINGS	"ramdump_metadata"
#define QCLIB_TE_CBMEM_META_SETTINGS  "ddr_encryption_exclude"
#define QCLIB_TE_HYP_AC_META_SETTINGS	"hyp_ac_metadata"
#define QCLIB_TE_SOCCP_META_SETTINGS	"soccp_metadata"
#define QCLIB_TE_SOCCP_DTB_META_SETTINGS	"soccp_dtb_metadata"
#define QCLIB_TE_SDI_META_SETTINGS	"sdi_metadata"
#define QCLIB_TE_DCD_META_SETTINGS	"dcd_metadata"

/* BA_BMASK_VALUES (blob_attributes bit mask values) */
#define QCLIB_BA_SAVE_TO_STORAGE 0x00000001

enum qclib_cbfs_file {
	QCLIB_CBFS_PMICCFG,
	QCLIB_CBFS_QCSDI,
	QCLIB_CBFS_QCLIB,
	QCLIB_CBFS_DCB,
	QCLIB_CBFS_DELTA_DCB,
	QCLIB_CBFS_DTB,
	QCLIB_CBFS_CPR,
	QCLIB_CBFS_SHRM_META,
	QCLIB_CBFS_AOP_META,
	QCLIB_CBFS_AOP_DEVCFG_META,
	QCLIB_CBFS_APDP_META,
	QCLIB_CBFS_RAMDUMP_META,
	QCLIB_CBFS_HYP_AC_META,
	QCLIB_CBFS_SOCCP_META,
	QCLIB_CBFS_SOCCP_DTB_META,
	QCLIB_CBFS_SDI_META,
	QCLIB_CBFS_DCD_META,
	QCLIB_CBFS_MAX
};

struct qclib_cb_if_table_entry {
	char       name[QCLIB_TE_NAME_LENGTH];  /* 0x00 TE_NAME */
	uint64_t   blob_address;		/* 0x18 blob addr in SRAM */
	uint32_t   size;                        /* 0x20 blob size in SRAM */
	uint32_t   blob_attributes;		/* 0x24 BA_BMASK_VALUES */
};

/* GA_BMASK_VALUES (global_attributes bit mask values) */
#define QCLIB_GA_ENABLE_UART_LOGGING   BIT(0)
#define QCLIB_GA_ENABLE_PD_NEGOTIATION BIT(1)
#define QCLIB_GA_FORCE_COLD_REBOOT BIT(3)
#define QCLIB_GA_DDR_FMAX_LIMIT_HYNIX8GB BIT(5)

#define QCLIB_INTERFACE_VERSION 0x00000001
#define QCLIB_MAX_NUMBER_OF_ENTRIES 16

#define QCLIB_MAGIC_NUMBER "QCLIB_CB"

struct qclib_cb_if_table {
	char          magic[8];				/* 0x00 */
	uint32_t      version;				/* 0x08 */
	uint32_t      num_entries;			/* 0x0C */
	uint32_t      max_entries;			/* 0x10 */
	uint32_t      global_attributes;		/* 0x14 */
	uint64_t      reserved;				/* 0x18 */
	struct qclib_cb_if_table_entry
		te[QCLIB_MAX_NUMBER_OF_ENTRIES];	/* 0x20 */
};

extern struct qclib_cb_if_table qclib_cb_if_table;

void qclib_add_if_table_entry(const char *name, void *base,
			      uint32_t size, uint32_t attrs);
void qclib_load_and_run(void);
void qclib_rerun(void);
int  qclib_soc_override(struct qclib_cb_if_table *table);
const char *qclib_override_soc_file(enum qclib_cbfs_file file);
int  qclib_mainboard_override(struct qclib_cb_if_table *table);
bool qclib_check_dload_mode(void);
bool qclib_shrm_load_required(void);
void qupv3_fw_load(void);
void smem_wipe(void);
bool qclib_do_load_soccp_fw(void);

const char *qclib_file_default(enum qclib_cbfs_file file);
const char *qclib_file(enum qclib_cbfs_file file);

#endif  // _SOC_QUALCOMM_QCLIB_COMMON_H_
