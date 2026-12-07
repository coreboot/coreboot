/* SPDX-License-Identifier: GPL-2.0-only */

#include <commonlib/helpers.h>
#include <console/console.h>
#include <device/mmio.h>
#include <soc/clock.h>
#include <types.h>

static struct clock_freq_config qspi_core_cfg[] = {
	{
		.hz = SRC_XO_HZ,	/* 19.2MHz */
		.src = SRC_XO_19_2MHZ,
		.div = QCOM_CLOCK_DIV(1),
	},
	{
		.hz = 100 * MHz,
		.src = SRC_GPLL0_MAIN_600MHZ,
		.div = QCOM_CLOCK_DIV(6),
	},
	{
		.hz = 150 * MHz,
		.src = SRC_GPLL0_MAIN_600MHZ,
		.div = QCOM_CLOCK_DIV(4),
	},
	{
		.hz = 200 * MHz,
		.src = SRC_GPLL0_MAIN_600MHZ,
		.div = QCOM_CLOCK_DIV(3),
	},
	{
		.hz = 300 * MHz,
		.src = SRC_GPLL0_MAIN_600MHZ,
		.div = QCOM_CLOCK_DIV(2),
	},
	{
		.hz = 400 * MHz,
		.src = SRC_GPLL0_MAIN_600MHZ,
		.div = QCOM_CLOCK_DIV(1.5),
	},
};

static struct clock_freq_config qupv3_wrap_cfg[] = {
	{  /* Perf 0: 19.2 MHz */
		.hz = SRC_XO_HZ,
		.src = SRC_XO_19_2MHZ,
		.div = QCOM_CLOCK_DIV(1),
	},
	{  /* Perf 1: 32 MHz */
		.hz = 32 * MHz,
		.src = SRC_GPLL0_EVEN_300MHZ,
		.div = QCOM_CLOCK_DIV(1),
		.m = 8,
		.n = 75,
		.d_2 = 75,
	},
	{  /* Perf 2: 48 MHz */
		.hz = 48 * MHz,
		.src = SRC_GPLL0_EVEN_300MHZ,
		.div = QCOM_CLOCK_DIV(1),
		.m = 4,
		.n = 25,
		.d_2 = 25,
	},
	{  /* Perf 3: 64 MHz */
		.hz = 64 * MHz,
		.src = SRC_GPLL0_EVEN_300MHZ,
		.div = QCOM_CLOCK_DIV(1),
		.m = 16,
		.n = 75,
		.d_2 = 75,
	},
	{  /* Perf 4: 96 MHz */
		.hz = 96 * MHz,
		.src = SRC_GPLL0_EVEN_300MHZ,
		.div = QCOM_CLOCK_DIV(1),
		.m = 8,
		.n = 25,
		.d_2 = 25,
	},
	{  /* Perf 5: 100 MHz */
		.hz = 100 * MHz,
		.src = SRC_GPLL0_MAIN_600MHZ,
		.div = QCOM_CLOCK_DIV(6),
	},
};

static u32 *disp_gdsc[MAX_DISP_GDSC] = {
	[DISP_CC_CORE_GDSC] = &disp_cc->mdss_core_gdscr,
};

static u32 *mdss_cbcr[MDSS_CLK_COUNT] = {
	[GCC_DISP_AHB_CBCR] = &gcc->gcc_disp_ahb_cbcr,
	[GCC_DISP_HF_AXI_CBCR] = &gcc->gcc_disp_hf_axi_cbcr,
	[DISP_CC_MDSS_AHB_CBCR] = &disp_cc->mdss_ahb_cbcr,
	[DISP_CC_MDSS_MDP_CBCR] = &disp_cc->mdss_mdp_cbcr,
	[DISP_CC_MDSS_VSYNC_CBCR] = &disp_cc->mdss_vsync_cbcr,
	[DISP_CC_MDSS_RSCC_AHB_CBCR] = &disp_cc->mdss_rscc_ahb_cbcr,
	[DISP_CC_MDSS_RSCC_VSYNC_CBCR] = &disp_cc->mdss_rscc_vsync_cbcr,
	[DISP_CC_XO_CBCR] = &disp_cc->xo_cbcr,
	[DISP_CC_MDSS_DPTX3_PIXEL0_CBCR] = &disp_cc->mdss_dptx3_pixel0_cbcr,
	[DISP_CC_MDSS_DPTX3_LINK_CBCR] = &disp_cc->mdss_dptx3_link_cbcr,
	[DISP_CC_MDSS_DPTX3_AUX_CBCR] = &disp_cc->mdss_dptx3_aux_cbcr,
	[DISP_CC_MDSS_DPTX3_LINK_INTF_CBCR] = &disp_cc->mdss_dptx3_link_intf_cbcr,
};

void clock_configure_qspi(uint32_t hz)
{
	clock_configure(&gcc->qspi_core, qspi_core_cfg, hz,
			ARRAY_SIZE(qspi_core_cfg));
	clock_enable(&gcc->qspi_cnoc_ahb_cbcr);
	clock_enable(&gcc->qspi_core_cbcr);
}

/* Helper function to get SE index within a wrap */
static inline int get_qup_se_index(int qup)
{
	return qup % QUP_WRAP1_S0;
}

static struct calypso_qupv3_wrap *get_wrap(int qup)
{
	if (qup < QUP_WRAP0_S0)
		return NULL;
	if (qup <= QUP_WRAP0_S7)
		return qup_wrap0_clk;
	if (qup <= QUP_WRAP1_S7)
		return qup_wrap1_clk;
	if (qup <= QUP_WRAP2_S7)
		return qup_wrap2_clk;

	return NULL;
}

static u32 *get_qup_cbcr(int qup)
{
	struct calypso_qupv3_wrap *wrap;

	if (qup == QUP_WRAP3_S0)
		return &qup_oob_clk->qupv3_s0.cbcr;
	if (qup == QUP_WRAP3_S1)
		return &qup_oob_clk->qupv3_s1.cbcr;

	wrap = get_wrap(qup);
	if (!wrap) {
		printk(BIOS_ERR, "%s: invalid QUP index %d\n", __func__, qup);
		return NULL;
	}

	switch (get_qup_se_index(qup)) {
	case 0:
		return &wrap->qupv3_s0.cbcr;
	case 1:
		return &wrap->qupv3_s1.cbcr;
	case 2:
		return &wrap->qupv3_s2.cbcr;
	case 3:
		return &wrap->qupv3_s3.cbcr;
	case 4:
		return &wrap->qupv3_s4.cbcr;
	case 5:
		return &wrap->qupv3_s5.cbcr;
	case 6:
		return &wrap->qupv3_s6.cbcr;
	case 7:
		return &wrap->qupv3_s7.cbcr;
	default:
		return NULL;
	}
}

void clock_enable_qup(int qup)
{
	u32 *cbcr = get_qup_cbcr(qup);
	void *clk_br_en_ptr = NULL;
	int clk_en_off = 0;
	int s;

	if (!cbcr)
		return;

	s = get_qup_se_index(qup);

	if (qup <= QUP_WRAP0_S7) {
		clk_en_off = QUPV3_WRAP0_CLK_ENA_S(s);
		clk_br_en_ptr = &gcc->apcs_clk_br_en4;
	} else if (qup <= QUP_WRAP1_S7) {
		clk_en_off = QUPV3_WRAP1_CLK_ENA_S(s);
		clk_br_en_ptr = &gcc->apcs_clk_br_en3;
	} else if (qup <= QUP_WRAP2_S1) {
		clk_en_off = (qup == QUP_WRAP2_S0) ?
			QUPV3_WRAP2_SE0_CLK_ENA :
			QUPV3_WRAP2_SE1_CLK_ENA;
		clk_br_en_ptr = &gcc->apcs_clk_br_en3;
	} else if (qup <= QUP_WRAP2_S7) {
		clk_en_off = QUPV3_WRAP2_CLK_ENA_S(s);
		clk_br_en_ptr = &gcc->apcs_clk_br_en4;
	} else if (qup <= QUP_WRAP3_S1) {
		clk_en_off = QUPV3_OOB_CLK_ENA_S(s);
		clk_br_en_ptr = &gcc->apcs_clk_br_en3;
	}

	if (clk_br_en_ptr)
		clock_enable_vote(cbcr, clk_br_en_ptr, clk_en_off);
}

struct clock_rcg_dfsr *clock_get_qup_dfsr(int qup)
{
	struct calypso_qupv3_wrap *wrap;

	if (qup == QUP_WRAP3_S0)
		return &qup_oob_clk->qupv3_s0_qspi.dfsr_clk;
	if (qup == QUP_WRAP3_S1)
		return &qup_oob_clk->qupv3_s1_qspi.dfsr_clk;

	wrap = get_wrap(qup);
	if (!wrap) {
		printk(BIOS_ERR, "%s: invalid QUP index %d\n", __func__, qup);
		return NULL;
	}

	switch (get_qup_se_index(qup)) {
	case 0:
		return &wrap->qupv3_s0.dfsr_clk;
	case 1:
		return &wrap->qupv3_s1.dfsr_clk;
	case 2:
		return &wrap->qupv3_s2_qspi.dfsr_clk;
	case 3:
		return &wrap->qupv3_s3_qspi.dfsr_clk;
	case 4:
		return &wrap->qupv3_s4.dfsr_clk;
	case 5:
		return &wrap->qupv3_s5.dfsr_clk;
	case 6:
		return &wrap->qupv3_s6_qspi.dfsr_clk;
	case 7:
		return &wrap->qupv3_s7.dfsr_clk;
	default:
		return NULL;
	}
}

void clock_configure_dfsr(int qup)
{
	clock_configure_dfsr_table(qup, qupv3_wrap_cfg, ARRAY_SIZE(qupv3_wrap_cfg));
}

enum cb_err pll_init_and_set(struct calypso_ncc0_clock *ncc0, u32 l_val)
{
	int ret;
	struct alpha_pll_reg_val_config ncc0_pll_cfg = {0};

	setbits64p(NCC0_NCC_CMU_NCC_CLK_CFG,
		   BIT(PLLSWCTL) | BIT(OVRCKMUXPLLFASTCLK));

	setbits64p(NCC0_NCC_CMU_NCC_PLL_CFG,
		   ((uint64_t)(LOCKTMOUTCNT_VAL & LOCKTMOUTCNT_BMSK)
		    << LOCKTMOUTCNT) |
		   ((uint64_t)(LOCKDEASSERTTMOUTCNT_VAL & LOCKDEASSERTTMOUTCNT_BMSK)
		    << LOCKDEASSERTTMOUTCNT));

	ncc0_pll_cfg.reg_config_ctl = &ncc0->pll0_config_ctl;
	ncc0_pll_cfg.config_ctl_val = read32(ncc0_pll_cfg.reg_config_ctl) |
				      PFA_MSB_VAL << PFA_MSB |
				      RON_DEGEN_MULTIPLY_VAL << RON_DEGEN_MULTIPLY |
				      FBC_ALPHA_CAL_VAL << FBC_ALPHA_CAL |
				      PLL_COUNTER_ENABLE_VAL << PLL_COUNTER_ENABLE;

	ncc0_pll_cfg.reg_config_ctl_hi = &ncc0->pll0_config_ctl_u;
	ncc0_pll_cfg.config_ctl_hi_val = read32(ncc0_pll_cfg.reg_config_ctl_hi) |
					 CHP_REF_CUR_TRIM_VAL << CHP_REF_CUR_TRIM |
					 ADC_KLSB_VALUE_VAL << ADC_KLSB_VALUE |
					 ADC_KMSB_VALUE_VAL << ADC_KMSB_VALUE;

	ncc0_pll_cfg.reg_l = &ncc0->pll0_l;
	ncc0_pll_cfg.l_val = l_val;

	ncc0_pll_cfg.reg_alpha = &ncc0->pll0_alpha;
	ncc0_pll_cfg.alpha_val = 0x00;
	ncc0_pll_cfg.reg_user_ctl = &ncc0->pll0_user_ctl;
	ncc0_pll_cfg.user_ctl_val = (1 << PLL_PLLOUT_EVEN_SHFT |
			1 << PLL_PLLOUT_MAIN_SHFT);

	if (clock_configure_enable_gpll(&ncc0_pll_cfg, false, 0) != CB_SUCCESS)
		return CB_ERR;

	ncc0_pll_cfg.reg_mode = &ncc0->pll0_mode;
	ncc0_pll_cfg.reg_opmode = &ncc0->pll0_opmode;
	ret = zondaole_pll_enable(&ncc0_pll_cfg);
	if (ret != CB_SUCCESS)
		return CB_ERR;

	setbits64p(NCC0_NCC_CMU_NCC_CLK_CFG, BIT(SELCKMUXPLLFASTCLK));

	return CB_SUCCESS;
}

static enum cb_err clock_configure_gpll0(void)
{
	struct alpha_pll_reg_val_config gpll0_cfg = {0};

	gpll0_cfg.reg_user_ctl = &gcc->gpll0.user_ctl;
	gpll0_cfg.user_ctl_val = read32(gpll0_cfg.reg_user_ctl) |
				 BIT(PLL_PLLOUT_MAIN_SHFT_CALYPSO) |
				 BIT(PLL_PLLOUT_EVEN_SHFT_CALYPSO) |
				 BIT(PLL_PLLOUT_ODD_SHFT_CALYPSO) |
				 1 << PLL_POST_DIV_EVEN_SHFT_CALYPSO |
				 2 << PLL_POST_DIV_ODD_SHFT_CALYPSO;

	return clock_configure_enable_gpll(&gpll0_cfg, false, 0);
}

static void speed_up_boot_cpu(void)
{
	/* 3 GHz */
	if (!pll_init_and_set(apss_ncc0, L_VAL_2995P2MHz))
		printk(BIOS_DEBUG, "NCC Frequency bumped to 3.0(GHz)\n");
	else
		printk(BIOS_ERR, "NCC PLL initialization failed\n");
}

void clock_init(void)
{
	if (clock_configure_gpll0() != CB_SUCCESS)
		printk(BIOS_ERR, "GPLL0 configuration failed\n");

	clock_enable_vote(&gcc->qup_wrap0_core_2x_cbcr,
			  &gcc->apcs_clk_br_en4,
			  QUPV3_WRAP0_CORE_2X_CLK_ENA);
	clock_enable_vote(&gcc->qup_wrap0_core_cbcr,
			  &gcc->apcs_clk_br_en4,
			  QUPV3_WRAP0_CORE_CLK_ENA);
	clock_enable_vote(&gcc->qup_wrap0_m_ahb_cbcr,
			  &gcc->apcs_clk_br_en4,
			  QUPV3_WRAP_0_M_AHB_CLK_ENA);
	clock_enable_vote(&gcc->qup_wrap0_s_ahb_cbcr,
			  &gcc->apcs_clk_br_en4,
			  QUPV3_WRAP_0_S_AHB_CLK_ENA);

	clock_enable_vote(&gcc->qup_wrap1_core_2x_cbcr,
			  &gcc->apcs_clk_br_en3,
			  QUPV3_WRAP1_CORE_2X_CLK_ENA);
	clock_enable_vote(&gcc->qup_wrap1_core_cbcr,
			  &gcc->apcs_clk_br_en3,
			  QUPV3_WRAP1_CORE_CLK_ENA);
	clock_enable_vote(&gcc->qup_wrap1_m_ahb_cbcr,
			  &gcc->apcs_clk_br_en3,
			  QUPV3_WRAP_1_M_AHB_CLK_ENA);
	clock_enable_vote(&gcc->qup_wrap1_s_ahb_cbcr,
			  &gcc->apcs_clk_br_en3,
			  QUPV3_WRAP_1_S_AHB_CLK_ENA);

	clock_enable_vote(&gcc->qup_wrap2_core_2x_cbcr,
			  &gcc->apcs_clk_br_en3,
			  QUPV3_WRAP2_CORE_2X_CLK_ENA);
	clock_enable_vote(&gcc->qup_wrap2_core_cbcr,
			  &gcc->apcs_clk_br_en3,
			  QUPV3_WRAP2_CORE_CLK_ENA);
	clock_enable_vote(&gcc->qup_wrap2_m_ahb_cbcr,
			  &gcc->apcs_clk_br_en3,
			  QUPV3_WRAP_2_M_AHB_CLK_ENA);
	clock_enable_vote(&gcc->qup_wrap2_s_ahb_cbcr,
			  &gcc->apcs_clk_br_en3,
			  QUPV3_WRAP_2_S_AHB_CLK_ENA);

	clock_enable_vote(&gcc->qup_oob_core_2x_cbcr,
			  &gcc->apcs_clk_br_en3,
			  QUPV3_OOB_CORE_2X_CLK_ENA);
	clock_enable_vote(&gcc->qup_oob_core_cbcr,
			  &gcc->apcs_clk_br_en3,
			  QUPV3_OOB_CORE_CLK_ENA);
	clock_enable_vote(&gcc->qup_oob_s_ahb_cbcr,
			  &gcc->apcs_clk_br_en3,
			  QUPV3_OOB_S_AHB_CLK_ENA);

	speed_up_boot_cpu();
}

static struct pcie pcie_cfg[] = {
	[GCC_AGGRE_NOC_PCIE_5_EAST_SF_AXI_CLK] = {
		.clk = &gcc->pcie_5.aggre_noc_pcie_5_east_sf_axi_cbcr,
		.clk_br_en = &gcc->apcs_clk_br_en1,
		.vote_bit = AGGRE_NOC_PCIE_5_EAST_SF_AXI_CLK_ENA,
	},
	[GCC_AGGRE_NOC_PCIE_EAST_TUNNEL_AXI_CLK] = {
		.clk = &gcc->pcie_noc.aggre_noc_pcie_east_tunnel_axi_cbcr,
		.clk_br_en = &gcc->apcs_clk_br_en2,
		.vote_bit = AGGRE_NOC_PCIE_EAST_TUNNEL_AXI_CLK_ENA,
	},
	[GCC_AGGRE_NOC_PCIE_WEST_TUNNEL_AXI_CLK] = {
		.clk = &gcc->pcie_noc.aggre_noc_pcie_west_tunnel_axi_cbcr,
		.clk_br_en = &gcc->apcs_clk_br_en2,
		.vote_bit = AGGRE_NOC_PCIE_WEST_TUNNEL_AXI_CLK_ENA,
	},
	[GCC_ANOC_PCIE_PWRCTL_CLK] = {
		.clk = &gcc->anoc_pcie_pwrctl_cbcr,
		.clk_br_en = &gcc->apcs_clk_br_en1,
		.vote_bit = ANOC_PCIE_PWRCTL_CLK_ENA,
	},
	[GCC_CNOC_PCIE_EAST_TUNNEL_CLK] = {
		.clk = &gcc->pcie_noc.cnoc_pcie_east_tunnel_cbcr,
		.clk_br_en = &gcc->apcs_clk_br_en1,
		.vote_bit = CNOC_PCIE_EAST_TUNNEL_CLK_ENA,
	},
	[GCC_CNOC_PCIE_WEST_TUNNEL_CLK] = {
		.clk = &gcc->pcie_noc.cnoc_pcie_west_tunnel_cbcr,
		.clk_br_en = &gcc->apcs_clk_br_en1,
		.vote_bit = CNOC_PCIE_WEST_TUNNEL_CLK_ENA,
	},
	[GCC_PCIE_LINK_XO_CLK] = {
		.clk = &gcc->pcie_noc.pcie_link_xo_cbcr,
		.vote_bit = NO_VOTE_BIT,
	},
	[GCC_HSCNOC_PCIE_SF_QTC_CLK] = {
		.clk = &gcc->pcie_noc.hscnoc_pcie_sf_qtc_cbcr,
		.clk_br_en = &gcc->apcs_clk_br_en,
		.vote_bit = HSCNOC_PCIE_SF_QTC_CLK_ENA,
	},
	[GCC_HSCNOC_PCIE_SLAVE_SF_EAST_CLK] = {
		.clk = &gcc->pcie_noc.hscnoc_pcie_slave_sf_east_cbcr,
		.clk_br_en = &gcc->apcs_clk_br_en,
		.vote_bit = HSCNOC_PCIE_SLAVE_SF_EAST_CLK_ENA,
	},
	[GCC_HSCNOC_PCIE_SLAVE_SF_WEST_CLK] = {
		.clk = &gcc->pcie_noc.hscnoc_pcie_slave_sf_west_cbcr,
		.clk_br_en = &gcc->apcs_clk_br_en,
		.vote_bit = HSCNOC_PCIE_SLAVE_SF_WEST_CLK_ENA,
	},
	[GCC_PCIE_NOC_PWRCTL_CLK] = {
		.clk = &gcc->pcie_noc.pcie_noc_pwrctl_cbcr,
		.clk_br_en = &gcc->apcs_clk_br_en1,
		.vote_bit = PCIE_NOC_PWRCTL_CLK_ENA,
	},
	[GCC_PCIE_NOC_SF_CENTER_CLK] = {
		.clk = &gcc->pcie_noc.pcie_noc_sf_center_cbcr,
		.clk_br_en = &gcc->apcs_clk_br_en1,
		.vote_bit = PCIE_NOC_SF_CENTER_CLK_ENA,
	},
	[GCC_PCIE_NOC_SLAVE_SF_EAST_CLK] = {
		.clk = &gcc->pcie_noc.pcie_noc_slave_sf_east_cbcr,
		.clk_br_en = &gcc->apcs_clk_br_en1,
		.vote_bit = PCIE_NOC_SLAVE_SF_EAST_CLK_ENA,
	},
	[GCC_PCIE_NOC_SLAVE_SF_WEST_CLK] = {
		.clk = &gcc->pcie_noc.pcie_noc_slave_sf_west_cbcr,
		.clk_br_en = &gcc->apcs_clk_br_en1,
		.vote_bit = PCIE_NOC_SLAVE_SF_WEST_CLK_ENA,
	},
	[GCC_SMMU_PCIE_QTC_AT_CLK] = {
		.clk = &gcc->smmu_pcie_qtc_at_cbcr,
		.clk_br_en = &gcc->apcs_clk_br_en,
		.vote_bit = SMMU_PCIE_QTC_AT_CLK_ENA,
	},
	[GCC_TCU_PCIE_SF_QTC_CLK] = {
		.clk = &gcc->pcie_noc.tcu_pcie_sf_qtc_cbcr,
		.clk_br_en = &gcc->apcs_clk_br_en,
		.vote_bit = TCU_PCIE_SF_QTC_CLK_ENA,
	},
	[GCC_TRACE_NOC_PCIE_3B_AT_CLK] = {
		.clk = &gcc->pcie_noc.trace_noc_pcie_3b_at_cbcr,
		.clk_br_en = &gcc->apcs_clk_br_en2,
		.vote_bit = TRACE_NOC_PCIE_3B_AT_CLK_ENA,
	},
	[GCC_TRACE_NOC_PCIE_5_AT_CLK] = {
		.clk = &gcc->pcie_noc.trace_noc_pcie_5_at_cbcr,
		.clk_br_en = &gcc->apcs_clk_br_en2,
		.vote_bit = TRACE_NOC_PCIE_5_AT_CLK_ENA,
	},
	[GCC_TRACE_NOC_TCU_PCIE_QTC_AT_CLK] = {
		.clk = &gcc->trace_noc_tcu_pcie_qtc_at_cbcr,
		.clk_br_en = &gcc->apcs_clk_br_en2,
		.vote_bit = TRACE_NOC_TCU_PCIE_QTC_AT_CLK_ENA,
	},
	[GCC_PCIE_5_AT_CLK] = {
		.clk = &gcc->pcie_5.at_cbcr,
		.clk_br_en = &gcc->apcs_clk_br_en6,
		.vote_bit = PCIE_5_AT_CLK_ENA,
	},
	[GCC_PCIE_5_AUX_CLK] = {
		.clk = &gcc->pcie_5.aux_cbcr,
		.clk_br_en = &gcc->apcs_clk_br_en6,
		.vote_bit = PCIE_5_AUX_CLK_ENA,
	},
	[GCC_PCIE_5_CFG_AHB_CLK] = {
		.clk = &gcc->pcie_5_cfg_ahb_cbcr,
		.clk_br_en = &gcc->apcs_clk_br_en6,
		.vote_bit = PCIE_5_CFG_AHB_CLK_ENA,
	},
	[GCC_PCIE_5_MSTR_AXI_CLK] = {
		.clk = &gcc->pcie_5.mstr_axi_cbcr,
		.clk_br_en = &gcc->apcs_clk_br_en6,
		.vote_bit = PCIE_5_MSTR_AXI_CLK_ENA,
	},
	[GCC_PCIE_5_PHY_RCHNG_CLK] = {
		.clk = &gcc->pcie_5.phy_rchng_cbcr,
		.clk_br_en = &gcc->apcs_clk_br_en6,
		.vote_bit = PCIE_5_PHY_RCHNG_CLK_ENA,
	},
	[GCC_PCIE_5_PIPE_DIV2_CLK] = {
		.clk = &gcc->pcie_5.pipe_div2_cbcr,
		.clk_br_en = &gcc->apcs_clk_br_en6,
		.vote_bit = PCIE_5_PIPE_DIV2_CLK_ENA,
	},
	[GCC_PCIE_5_SLV_AXI_CLK] = {
		.clk = &gcc->pcie_5.slv_axi_cbcr,
		.clk_br_en = &gcc->apcs_clk_br_en6,
		.vote_bit = PCIE_5_SLV_AXI_CLK_ENA,
	},
	[GCC_PCIE_5_SLV_Q2A_AXI_CLK] = {
		.clk = &gcc->pcie_5.slv_q2a_axi_cbcr,
		.clk_br_en = &gcc->apcs_clk_br_en6,
		.vote_bit = PCIE_5_SLV_Q2A_AXI_CLK_ENA,
	},
	[GCC_PCIE_PHY_5_AUX_CLK] = {
		.clk = &gcc->pcie_phy_5_aux_cbcr,
		.clk_br_en = &gcc->apcs_clk_br_en6,
		.vote_bit = PCIE_PHY_5_AUX_CLK_ENA,
	},
	[GCC_PCIE_5_PIPE_CLK] = {
		.clk = &gcc->pcie_5.pipe_cbcr,
		.clk_br_en = &gcc->apcs_clk_br_en6,
		.vote_bit = PCIE_5_PIPE_CLK_ENA,
	},
	[GCC_PCIE_5_PIPE_MUXR] = {
		.clk = &gcc->pcie_5.pipe_muxr,
		.vote_bit = NO_VOTE_BIT,
	},
	[GCC_QMIP_PCIE_5_AHB_CLK] = {
		.clk = &gcc->pcie_5.qmip_pcie_5_ahb_cbcr,
		.clk_br_en = &gcc->apcs_clk_br_en6,
		.vote_bit = QMIP_PCIE_5_AHB_CLK_ENA,
	},
};

static u32 *gdsc_regs[MAX_GDSC] = {
	[PCIE_5_GDSC]     = &gcc->pcie_5.gdscr,
	[PCIE_5_PHY_GDSC] = &gcc->pcie_phy_5_gdscr,
};

enum cb_err clock_enable_pcie(enum clk_pcie clk_type)
{
	int clk_vote_bit;

	if (clk_type >= PCIE_CLK_COUNT) {
		printk(BIOS_ERR, "%s: invalid PCIe clock %d\n", __func__, clk_type);
		return CB_ERR;
	}

	clk_vote_bit = pcie_cfg[clk_type].vote_bit;
	if (clk_vote_bit < 0)
		return clock_enable(pcie_cfg[clk_type].clk);

	return clock_enable_vote(pcie_cfg[clk_type].clk,
			pcie_cfg[clk_type].clk_br_en, pcie_cfg[clk_type].vote_bit);
}

enum cb_err clock_configure_mux(enum clk_pcie clk_type, u32 src_type)
{
	if (clk_type >= PCIE_CLK_COUNT)
		return CB_ERR;

	/* Set clock src */
	write32(pcie_cfg[clk_type].clk, src_type);

	return CB_SUCCESS;
}

enum cb_err clock_enable_gdsc(enum clk_gdsc gdsc_type)
{
	if (gdsc_type >= MAX_GDSC) {
		printk(BIOS_ERR, "%s: invalid GDSC %d\n", __func__, gdsc_type);
		return CB_ERR;
	}

	return enable_and_poll_gdsc_status(gdsc_regs[gdsc_type]);
}

static struct clock_freq_config usb_core_cfg[] = {
	{
		.hz = CLK_200MHZ,
		.src = SRC_GPLL0_MAIN_600MHZ,
		.div = QCOM_CLOCK_DIV(3),
	},
};

static u32 *usb_gdsc[MAX_USB_GDSC] = {
	[USB30_MP_GDSC]      = &gcc->gcc_usb30_mp_gdscr,
	[USB3_SS0_PHY_GDSC]  = &gcc->gcc_usb3_mp_ss0_phy_gdscr,
	[USB3_SS1_PHY_GDSC]  = &gcc->gcc_usb3_mp_ss1_phy_gdscr,
	[USB30_PRIM_GDSC]    = &gcc->gcc_usb30_prim_gdscr,
	[USB30_SEC_GDSC]     = &gcc->gcc_usb30_sec_gdscr,
	[USB30_TERT_GDSC]    = &gcc->gcc_usb30_tert_gdscr,
};

static u32 *usb_mp_cbcr[USB_CLK_COUNT] = {
	[USB30_MP_MASTER_CBCR]            = &gcc->gcc_usb30_mp_master_cbcr,
	[USB30_MP_SLEEP_CBCR]             = &gcc->gcc_usb30_mp_sleep_cbcr,
	[USB30_MP_MOCK_UTMI_CBCR]         = &gcc->gcc_usb30_mp_mock_utmi_cbcr,
	[USB3_MP_PHY_AUX_CBCR]            = &gcc->gcc_usb3_mp_phy_aux_cbcr,
	[USB3_MP_PHY_COM_AUX_CBCR]        = &gcc->gcc_usb3_mp_phy_com_aux_cbcr,
	[USB3_MP_PHY_PIPE_0_CBCR]         = &gcc->gcc_usb3_mp_phy_pipe_0_cbcr,
	[USB3_MP_PHY_PIPE_1_CBCR]         = &gcc->gcc_usb3_mp_phy_pipe_1_cbcr,
	[CFG_NOC_USB3_MP_AXI_CBCR]        = &gcc->gcc_cfg_noc_usb3_mp_axi_cbcr,
	[AGGRE_USB3_MP_AXI_CBCR]          = &gcc->gcc_aggre_usb3_mp_axi_cbcr,
	[CFG_NOC_USB_ANOC_SOUTH_AHB_CBCR] = &gcc->gcc_cfg_noc_usb_anoc_south_ahb_cbcr,
};

static u32 *usb_prim_cbcr[USB_PRIM_CLK_COUNT] = {
	[USB_PRIM_CFG_NOC_USB_ANOC_AHB_CBCR]       = &gcc->gcc_cfg_noc_usb_anoc_ahb_cbcr,
	[USB_PRIM_CFG_NOC_USB_ANOC_SOUTH_AHB_CBCR] = &gcc->gcc_cfg_noc_usb_anoc_south_ahb_cbcr,
	[USB_PRIM_AGGRE_USB3_PRIM_AXI_CBCR]        = &gcc->gcc_aggre_usb3_prim_axi_cbcr,
	[USB_PRIM_USB30_PRIM_MASTER_CBCR]          = &gcc->gcc_usb30_prim_master_cbcr,
	[USB_PRIM_USB30_PRIM_SLEEP_CBCR]           = &gcc->gcc_usb30_prim_sleep_cbcr,
	[USB_PRIM_USB30_PRIM_MOCK_UTMI_CBCR]       = &gcc->gcc_usb30_prim_mock_utmi_cbcr,
	[USB_PRIM_USB3_PRIM_PHY_AUX_CBCR]          = &gcc->gcc_usb3_prim_phy_aux_cbcr,
	[USB_PRIM_USB3_PRIM_PHY_COM_AUX_CBCR]      = &gcc->gcc_usb3_prim_phy_com_aux_cbcr,
	[USB_PRIM_USB3_PRIM_PHY_PIPE_CBCR]         = &gcc->gcc_usb3_prim_phy_pipe_cbcr,
	[USB_PRIM_CFG_NOC_USB3_PRIM_AXI_CBCR]      = &gcc->gcc_cfg_noc_usb3_prim_axi_cbcr,
};

static u32 *usb_sec_cbcr[USB_SEC_CLK_COUNT] = {
	[USB_SEC_CFG_NOC_USB3_SEC_AXI_CBCR] = &gcc->gcc_cfg_noc_usb3_sec_axi_cbcr,
	[USB_SEC_AGGRE_USB3_SEC_AXI_CBCR]   = &gcc->gcc_aggre_usb3_sec_axi_cbcr,
	[USB_SEC_USB30_SEC_MASTER_CBCR]     = &gcc->gcc_usb30_sec_master_cbcr,
	[USB_SEC_USB30_SEC_SLEEP_CBCR]      = &gcc->gcc_usb30_sec_sleep_cbcr,
	[USB_SEC_USB30_SEC_MOCK_UTMI_CBCR]  = &gcc->gcc_usb30_sec_mock_utmi_cbcr,
	[USB_SEC_USB3_SEC_PHY_AUX_CBCR]     = &gcc->gcc_usb3_sec_phy_aux_cbcr,
	[USB_SEC_USB3_SEC_PHY_COM_AUX_CBCR] = &gcc->gcc_usb3_sec_phy_com_aux_cbcr,
	[USB_SEC_USB3_SEC_PHY_PIPE_CBCR]    = &gcc->gcc_usb3_sec_phy_pipe_cbcr,
};

/*
 * The ANOC AHB clocks are shared with the primary port; they are re-voted
 * here so that the tertiary port does not depend on the primary port being
 * brought up first.
 */
static u32 *usb_tert_cbcr[USB_TERT_CLK_COUNT] = {
	[USB_TERT_CFG_NOC_USB3_TERT_AXI_CBCR]      = &gcc->gcc_cfg_noc_usb3_tert_axi_cbcr,
	[USB_TERT_AGGRE_USB3_TERT_AXI_CBCR]        = &gcc->gcc_aggre_usb3_tert_axi_cbcr,
	[USB_TERT_USB30_TERT_MASTER_CBCR]          = &gcc->gcc_usb30_tert_master_cbcr,
	[USB_TERT_USB30_TERT_SLEEP_CBCR]           = &gcc->gcc_usb30_tert_sleep_cbcr,
	[USB_TERT_USB30_TERT_MOCK_UTMI_CBCR]       = &gcc->gcc_usb30_tert_mock_utmi_cbcr,
	[USB_TERT_USB3_TERT_PHY_AUX_CBCR]          = &gcc->gcc_usb3_tert_phy_aux_cbcr,
	[USB_TERT_USB3_TERT_PHY_COM_AUX_CBCR]      = &gcc->gcc_usb3_tert_phy_com_aux_cbcr,
	[USB_TERT_USB3_TERT_PHY_PIPE_CBCR]         = &gcc->gcc_usb3_tert_phy_pipe_cbcr,
	[USB_TERT_CFG_NOC_USB_ANOC_AHB_CBCR]       = &gcc->gcc_cfg_noc_usb_anoc_ahb_cbcr,
	[USB_TERT_CFG_NOC_USB_ANOC_SOUTH_AHB_CBCR] = &gcc->gcc_cfg_noc_usb_anoc_south_ahb_cbcr,
};

enum cb_err clock_enable_usb_gdsc(enum clk_usb_gdsc gdsc_type)
{
	if (gdsc_type >= MAX_USB_GDSC)
		return CB_ERR;

	return enable_and_poll_gdsc_status(usb_gdsc[gdsc_type]);
}

enum cb_err usb_mp_clock_enable(enum clk_usb_mp clk_type)
{
	if (clk_type >= USB_CLK_COUNT) {
		printk(BIOS_ERR, "USB MP clock enable failed: "
			"clock type %d out of range\n", clk_type);
		return CB_ERR;
	}

	return clock_enable(usb_mp_cbcr[clk_type]);
}

void usb_mp_clock_reset(enum clk_usb_mp clk_type, bool assert)
{
	clock_reset(usb_mp_cbcr[clk_type], assert);
}

enum cb_err usb_prim_clock_enable(enum clk_usb_prim clk_type)
{
	if (clk_type >= USB_PRIM_CLK_COUNT) {
		printk(BIOS_ERR, "USB PRIM clock enable failed: "
			"clock type %d out of range\n", clk_type);
		return CB_ERR;
	}

	return clock_enable(usb_prim_cbcr[clk_type]);
}

enum cb_err usb_sec_clock_enable(enum clk_usb_sec clk_type)
{
	if (clk_type >= USB_SEC_CLK_COUNT) {
		printk(BIOS_ERR, "USB SEC clock enable failed: "
			"clock type %d out of range\n", clk_type);
		return CB_ERR;
	}

	return clock_enable(usb_sec_cbcr[clk_type]);
}

enum cb_err usb_tert_clock_enable(enum clk_usb_tert clk_type)
{
	if (clk_type >= USB_TERT_CLK_COUNT) {
		printk(BIOS_ERR, "USB TERT clock enable failed: "
			"clock type %d out of range\n", clk_type);
		return CB_ERR;
	}

	return clock_enable(usb_tert_cbcr[clk_type]);
}

void clock_configure_usb(void)
{
	clock_configure(&gcc->usb30_mp_master_rcg,
		usb_core_cfg, CLK_200MHZ, ARRAY_SIZE(usb_core_cfg));
	clock_configure(&gcc->usb30_prim_master_rcg,
		usb_core_cfg, CLK_200MHZ, ARRAY_SIZE(usb_core_cfg));
	clock_configure(&gcc->usb30_sec_master_rcg,
		usb_core_cfg, CLK_200MHZ, ARRAY_SIZE(usb_core_cfg));
	clock_configure(&gcc->usb30_tert_master_rcg,
		usb_core_cfg, CLK_200MHZ, ARRAY_SIZE(usb_core_cfg));
}

enum cb_err usb_clock_configure_mux(enum clk_pipe_usb clk_type, u32 src_type)
{
	switch (clk_type) {
	case USB3_PHY_PIPE_0:
		write32(&gcc->gcc_usb3_mp_phy_pipe_0_muxr, src_type);
		break;
	case USB3_PHY_PIPE_1:
		write32(&gcc->gcc_usb3_mp_phy_pipe_1_muxr, src_type);
		break;
	case USB3_PRIM_PHY_PIPE:
		write32(&gcc->gcc_usb3_prim_phy_pipe_muxr, src_type);
		break;
	case USB3_SEC_PHY_PIPE:
		write32(&gcc->gcc_usb3_sec_phy_pipe_muxr, src_type);
		break;
	case USB3_TERT_PHY_PIPE:
		write32(&gcc->gcc_usb3_tert_phy_pipe_muxr, src_type);
		break;
	default:
		return CB_ERR;
	}

	return CB_SUCCESS;
}

/* Configure gcc_pcie_5_phy_rchng_clk to 100 MHz */
static struct clock_freq_config pcie5_phy_rchng_cfg[] = {
	{
		.hz  = 100 * MHz,
		.src = SRC_GPLL0_MAIN_600MHZ,
		.div = QCOM_CLOCK_DIV(6),
	},
};

enum cb_err clock_configure_pcie(void)
{
	enum cb_err ret;

	/* Configure the RCG to 100 MHz */
	ret = clock_configure(&gcc->pcie_5.phy_rchng_rcg, pcie5_phy_rchng_cfg,
			      100 * MHz, ARRAY_SIZE(pcie5_phy_rchng_cfg));
	if (ret != CB_SUCCESS) {
		printk(BIOS_ERR, "%s: failed to configure PCIE5 PHY RCHNG clock\n",
		       __func__);
	}

	return ret;
}

enum cb_err clock_enable_disp_gdsc(enum clk_disp_gdsc gdsc_type)
{
	if (gdsc_type >= MAX_DISP_GDSC)
		return CB_ERR;

	return enable_and_poll_gdsc_status(disp_gdsc[gdsc_type]);
}

enum cb_err disp_pll_init_and_set(struct calypso_disp_pll_clock *disp_pll, u32 l_val, u32 alpha_val)
{
	int ret;
	struct alpha_pll_reg_val_config disp_pll_cfg = {0};

	disp_pll_cfg.reg_l = &disp_pll->pll_l;
	disp_pll_cfg.l_val = l_val;

	disp_pll_cfg.reg_alpha = &disp_pll->pll_alpha;
	disp_pll_cfg.alpha_val = alpha_val;

	disp_pll_cfg.reg_user_ctl = &disp_pll->pll_user_ctl;
	disp_pll_cfg.user_ctl_val = 0x1;

	clock_configure_enable_gpll(&disp_pll_cfg, false, 0);

	disp_pll_cfg.reg_mode = &disp_pll->pll_mode;
	disp_pll_cfg.reg_opmode = &disp_pll->pll_opmode;
	ret = lucidole_pll_enable(&disp_pll_cfg);
	if (ret != CB_SUCCESS)
		return CB_ERR;

	return CB_SUCCESS;
}

enum cb_err mdss_clock_enable(enum clk_mdss clk_type)
{
	if (clk_type >= MDSS_CLK_COUNT)
		return CB_ERR;

	/* Enable clock */
	return clock_enable(mdss_cbcr[clk_type]);
}

void enable_disp_clock_tcsr(void)
{
	write32(TCSR_GCC_EDP_CLKREF_EN_ADDR, 0x1);
}
