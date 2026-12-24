/* SPDX-License-Identifier: GPL-2.0-only */

#include <assert.h>
#include <arch/cache.h>
#include <arch/mmu.h>
#include <cbfs.h>
#include <console/console.h>
#include <device/mmio.h>
#include <program_loading.h>
#include <soc/addressmap.h>
#include <soc/aop_common.h>
#include <soc/mmu.h>
#include <soc/mmu_common.h>
#include <soc/qclib_common.h>
#include <soc/symbols_common.h>

__weak int qclib_mainboard_override(struct qclib_cb_if_table *table) { return 0; }

void aop_mmu_config_after_fw_load(void)
{
	dcache_clean_by_mva(_dram_aop, REGION_SIZE(dram_aop));
	dcache_clean_by_mva(_spel_rvss_dram, REGION_SIZE(spel_rvss_dram));
	dcache_clean_by_mva(_spel_rvss_iram, REGION_SIZE(spel_rvss_iram));
	dcache_clean_by_mva(_aop_sdi, REGION_SIZE(aop_sdi));
	dcache_clean_by_mva(_aop_imem, REGION_SIZE(aop_imem));

	mmu_config_range((void *)_aop_data_ram, REGION_SIZE(aop_data_ram), DEV_MEM);
	mmu_config_range((void *)_spel_rvss_dram, REGION_SIZE(spel_rvss_dram), DEV_MEM);
	mmu_config_range((void *)_spel_rvss_iram, REGION_SIZE(spel_rvss_iram), DEV_MEM);
	mmu_config_range((void *)_dram_aop, REGION_SIZE(dram_aop), DEV_MEM);
	mmu_config_range((void *)_aop_sdi, REGION_SIZE(aop_sdi), DEV_MEM);
	mmu_config_range((void *)_aop_imem, REGION_SIZE(aop_imem), DEV_MEM);

	mmu_config_range((void *)_dram_aop_config, REGION_SIZE(dram_aop_config), DEV_MEM);
}

void qc_mmu_dram_config_post_dram_init_soc(void)
{
	if (REGION_SIZE(dram_tme_log))
		mmu_config_range((void *)_dram_tme_log, REGION_SIZE(dram_tme_log), DEV_MEM);

	if (REGION_SIZE(dram_smmu_pt))
		mmu_config_range((void *)_dram_smmu_pt, REGION_SIZE(dram_smmu_pt), DEV_MEM);

	if (REGION_SIZE(dram_smem))
		mmu_config_range((void *)_dram_smem, REGION_SIZE(dram_smem), UNCACHED_RAM);
}

void qupv3_fw_load(void)
{
	struct prog qupv3_fw_prog =
		PROG_INIT(PROG_PAYLOAD, CONFIG_CBFS_PREFIX "/qupv3_fw");

	printk(BIOS_INFO, "Loading QUPv3 firmware\n");
	if (!selfload(&qupv3_fw_prog))
		die("SOC image: QUPv3 FW load failed");

	printk(BIOS_INFO, "QUPv3 firmware loaded successfully\n");
}

bool qclib_check_dload_mode(void)
{
	uint32_t boot_misc_detect = read32((void *)TCSR_BOOT_MISC_DETECT);

	if (boot_misc_detect & DLOAD_BOTH) {
		printk(BIOS_DEBUG, "Download mode detected: 0x%x\n", boot_misc_detect);
		return true;
	}

	printk(BIOS_DEBUG, "Download mode not enabled (TCSR value: 0x%x)\n",
			boot_misc_detect);
	return false;
}

bool qclib_shrm_load_required(void)
{
	if (!qclib_check_dload_mode())
		return true;

	bool fp_complete = !!(read32((void *)AOSS_CC_RESET_FSM_CTRL) &
			      AOSS_CC_RESET_FSM_CTRL_FIRST_PASS_COMPLETE);
	bool alt_ares = !!(read32((void *)AOSS_CC_ALT_RESET_ENABLE) &
			   AOSS_CC_ALT_RESET_ENABLE_ALLOW_BIMC_ALT_ARES);
	bool fp_expire = !!(read32((void *)AOSS_CC_RESET_FSM_STATUS) &
			    AOSS_CC_RESET_FSM_STATUS_FIRST_PASS_EXPIRE);

	/*
	 * If SDI Pass 1 failed (BIMC_ALT_ARES set), expired, or did not run, QcLib falls
	 * back to full HAL_DDR_FW_Init() which requires shrm.elf to run.
	 */
	bool required = (fp_complete && alt_ares) || fp_expire || !fp_complete;

	if (required)
		printk(BIOS_INFO, "SHRM reload required in dload mode "
		       "(fp_complete=%d, alt_ares=%d, fp_expire=%d)\n",
		       fp_complete, alt_ares, fp_expire);

	return required;
}

int qclib_soc_override(struct qclib_cb_if_table *table)
{
	size_t data_size;

	/* Attempt to load DCB Blob */
	data_size = cbfs_load(qclib_file(QCLIB_CBFS_DCB), _dcb, REGION_SIZE(dcb));
	if (!data_size) {
		printk(BIOS_ERR, "[%s] /dcb failed\n", __func__);
		return -1;
	}
	qclib_add_if_table_entry(QCLIB_TE_DCB_SETTINGS, _dcb, data_size, 0);

	/* Attempt to load DTB Blob */
	data_size = cbfs_load(qclib_file(QCLIB_CBFS_DTB), _dtb, REGION_SIZE(dtb));
	if (!data_size) {
		printk(BIOS_ERR, "[%s] /dtb failed\n", __func__);
		return -1;
	}
	qclib_add_if_table_entry(QCLIB_TE_DTB_SETTINGS, _dtb, data_size, 0);

	/* Attempt to load CPR Blob */
	data_size = cbfs_load(qclib_file(QCLIB_CBFS_CPR), _cpr_settings, REGION_SIZE(cpr_settings));
	if (!data_size) {
		printk(BIOS_ERR, "[%s] /cpr failed\n", __func__);
		return -1;
	}
	qclib_add_if_table_entry(QCLIB_TE_CPR_SETTINGS, _cpr_settings, data_size, 0);

	if (qclib_shrm_load_required()) {
		/* Attempt to load shrm_meta Blob */
		data_size = cbfs_load(qclib_file(QCLIB_CBFS_SHRM_META),
				_qc_blob_meta, REGION_SIZE(qc_blob_meta));
		if (!data_size) {
			printk(BIOS_ERR, "[%s] /shrm_meta failed\n", __func__);
			return -1;
		}

		qclib_add_if_table_entry(QCLIB_TE_SHRM_META_SETTINGS, _qc_blob_meta, data_size, 0);
	}

	/* hook for platform specific policy configuration */
	if (qclib_mainboard_override(table)) {
		printk(BIOS_ERR, "qclib_mainboard_override failed\n");
		return -1;
	}

	return 0;
}
