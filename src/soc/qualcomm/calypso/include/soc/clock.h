/* SPDX-License-Identifier: GPL-2.0-only */

#include <soc/addressmap.h>
#include <types.h>
#include <soc/clock_common.h>

#ifndef __SOC_QUALCOMM_CALYPSO_CLOCK_H__
#define __SOC_QUALCOMM_CALYPSO_CLOCK_H__

#define SRC_XO_HZ		(19200 * KHz)

#define GPLL0_EVEN_HZ           (300 * MHz)
#define GPLL0_MAIN_HZ           (600 * MHz)
#define CLK_100MHZ              (100 * MHz)
#define CLK_200MHZ              (200 * MHz)
#define CLK_400MHZ              (400 * MHz)
#define CLK_600MHZ              (600 * MHz)
#define CLK_75MHZ               (75 * MHz)
#define CLK_575MHZ              (575 * MHz)
#define CLK_37_5MHZ             (37500 * KHz)

/* CPU PLL */
#define L_VAL_2995P2MHz         0x9C
#define L_VAL_1363P2MHz         0x47
#define L_VAL_710P4MHz          0x25

/* DISP PLL */
#define L_VAL_600MHz		0x1F
#define L_VAL_1800MHz           0x5D
#define DISP_PLL1_ALPHA_VAL	0x4000
#define DISP_PLL0_ALPHA_VAL	0xC000

#define QUPV3_WRAP0_CLK_ENA_S(idx)              (13 + idx)
#define QUPV3_WRAP1_CLK_ENA_S(idx)              (15 + idx)
#define QUPV3_WRAP2_CLK_ENA_S(idx)              (idx - 2)
#define QUPV3_OOB_CLK_ENA_S(idx)                (6 + idx)

#define QUPV3_WRAP2_SE0_CLK_ENA                 30
#define QUPV3_WRAP2_SE1_CLK_ENA                 31

#define LOCKDEASSERTTMOUTCNT_BMSK               0xFFF
#define LOCKTMOUTCNT_BMSK                       0xFFFF

#define LOCKDEASSERTTMOUTCNT_VAL                960LL
#define LOCKTMOUTCNT_VAL                        960LL

#define PFA_MSB_VAL                             2
#define RON_DEGEN_MULTIPLY_VAL                  1
#define FBC_ALPHA_CAL_VAL                       2
#define PLL_COUNTER_ENABLE_VAL                  1

#define CHP_REF_CUR_TRIM_VAL                    1
#define ADC_KLSB_VALUE_VAL                      4
#define ADC_KMSB_VALUE_VAL                      10

void clock_init(void);
void clock_configure_qspi(uint32_t hz);
void clock_enable_qup(int qup);
void clock_configure_dfsr(int qup);

/* Does nothing */
#define clock_reset_aop() do {} while (0)
/* Does nothing */
#define clock_reset_shrm() do {} while (0)

enum apcs_branch_en_vote {
	QUPV3_OOB_S_AHB_CLK_ENA = 3,
	QUPV3_OOB_CORE_CLK_ENA = 4,
	QUPV3_OOB_CORE_2X_CLK_ENA = 5,
	QUPV3_WRAP_0_M_AHB_CLK_ENA = 9,
	QUPV3_WRAP_0_S_AHB_CLK_ENA = 10,
	QUPV3_WRAP0_CORE_CLK_ENA = 11,
	QUPV3_WRAP0_CORE_2X_CLK_ENA = 12,
	QUPV3_WRAP1_CORE_2X_CLK_ENA = 14,
	QUPV3_WRAP1_CORE_CLK_ENA = 13,
	QUPV3_WRAP_1_M_AHB_CLK_ENA = 11,
	QUPV3_WRAP_1_S_AHB_CLK_ENA = 12,
	QUPV3_WRAP2_CORE_2X_CLK_ENA = 29,
	QUPV3_WRAP2_CORE_CLK_ENA = 28,
	QUPV3_WRAP_2_M_AHB_CLK_ENA = 26,
	QUPV3_WRAP_2_S_AHB_CLK_ENA = 27,
	/* VOTE_0 (apcs_clk_br_en) - SMMU/TCU/HSCNOC PCIe */
	HSCNOC_PCIE_SF_QTC_CLK_ENA = 24,
	HSCNOC_PCIE_SLAVE_SF_EAST_CLK_ENA = 25,
	HSCNOC_PCIE_SLAVE_SF_WEST_CLK_ENA = 26,
	TCU_PCIE_SF_QTC_CLK_ENA = 27,
	SMMU_PCIE_QTC_AT_CLK_ENA = 30,
	/* VOTE_1 (apcs_clk_br_en1) - AGGRE_NOC/ANOC/CNOC/PCIE_NOC/USB */
	CFG_NOC_USB_ANOC_SOUTH_AHB_CLK_ENA = 18,
	PCIE_NOC_PWRCTL_CLK_ENA = 7,
	PCIE_NOC_SF_CENTER_CLK_ENA = 8,
	PCIE_NOC_SLAVE_SF_EAST_CLK_ENA = 9,
	PCIE_NOC_SLAVE_SF_WEST_CLK_ENA = 10,
	CNOC_PCIE_WEST_TUNNEL_CLK_ENA = 14,
	CNOC_PCIE_EAST_TUNNEL_CLK_ENA = 15,
	ANOC_PCIE_PWRCTL_CLK_ENA = 26,
	AGGRE_NOC_PCIE_5_EAST_SF_AXI_CLK_ENA = 30,
	/* VOTE_2 (apcs_clk_br_en2) - TRACE_NOC/AGGRE_NOC_TUNNEL */
	AGGRE_NOC_PCIE_EAST_TUNNEL_AXI_CLK_ENA = 0,
	AGGRE_NOC_PCIE_WEST_TUNNEL_AXI_CLK_ENA = 1,
	TRACE_NOC_TCU_PCIE_QTC_AT_CLK_ENA = 8,
	TRACE_NOC_PCIE_3B_AT_CLK_ENA = 9,
	TRACE_NOC_PCIE_5_AT_CLK_ENA = 10,
	/* VOTE_6 (apcs_clk_br_en6) - PCIE_5 specific */
	QMIP_PCIE_5_AHB_CLK_ENA = 0,
	PCIE_5_SLV_Q2A_AXI_CLK_ENA = 1,
	PCIE_5_SLV_AXI_CLK_ENA = 2,
	PCIE_5_MSTR_AXI_CLK_ENA = 3,
	PCIE_5_AUX_CLK_ENA = 5,
	PCIE_5_PIPE_CLK_ENA = 6,
	PCIE_5_PIPE_DIV2_CLK_ENA = 7,
	PCIE_5_PHY_RCHNG_CLK_ENA = 8,
	PCIE_5_AT_CLK_ENA = 9,
	PCIE_PHY_5_AUX_CLK_ENA = 11,
	PCIE_5_CFG_AHB_CLK_ENA = 4,
	/* Direct CBCR enable (no vote register) */
	NO_VOTE_BIT = -1,
};

enum clk_pll_src {
	SRC_XO_19_2MHZ = 0,
	SRC_GPLL0_MAIN_600MHZ = 1,
	SRC_GPLL9_MAIN_808MHZ = 2,
	SRC_GCC_DISP_GPLL0_CLK = 4,
	SRC_GPLL10_MAIN_384MHZ = 5,
	SRC_GPLL0_EVEN_300MHZ = 6,
};

struct calypso_gpll {
	u32 mode;
	u32 opmode;
	u32 state;
	u32 status;
	u32 l;
	u32 alpha;
	u32 user_ctl;
	u32 user_ctl_u;
	u32 config_ctl;
	u32 config_ctl_u;
	u32 config_ctl_u1;
	u32 test_ctl;
	u32 test_ctl_u;
	u32 ssc;
};

enum disp_cc_mdss_ahb_clk_src {
	SRC_XO_19_2MHZ_AHB = 0,
	SRC_DISP_CC_PLL1_MAIN_AHB = 4,
	SRC_DISP_CC_PLL1_EVEN_AHB = 6,
	SRC_CORE_BI_PLL_TEST_SE_AHB = 7,
};

enum disp_cc_mdss_mdp_clk_src {
	SRC_XO_19_2MHZ_MDP = 0,
	SRC_DISP_CC_PLL0_MAIN_MDP = 1,
	SRC_DISP_CC_PLL1_MAIN_MDP = 4,
	SRC_DISP_CC_PLL1_EVEN_MDP = 6,
	SRC_CORE_BI_PLL_TEST_SE_MDP = 7,
};

enum ncc0_cmu_clk_cfg_calypso {
	OVRCKMUXPLLFASTCLK = 2,
	SELCKMUXPLLFASTCLK = 3,
	PLLSWCTL = 25,
};

enum ncc0_cmu_pll_cfg_calypso {
	LOCKTMOUTCNT = 0,
	LOCKDEASSERTTMOUTCNT = 32,
};

enum ncc0_pll0_config_ctl {
	PFA_MSB = 10,
	RON_DEGEN_MULTIPLY = 18,
	FBC_ALPHA_CAL = 20,
	PLL_COUNTER_ENABLE = 27,
};

enum ncc0_pll0_config_ctl_u {
	CHP_REF_CUR_TRIM = 0,
	ADC_KLSB_VALUE = 13,
	ADC_KMSB_VALUE = 23,
};

struct calypso_ncc0_clock {
	u32 pll0_mode;
	u32 pll0_l;
	u32 pll0_alpha;
	u32 pll0_user_ctl;
	u32 pll0_user_ctl_u;
	u32 pll0_config_ctl;
	u32 pll0_config_ctl_u;
	u32 pll0_config_ctl_u1;
	u32 pll0_config_ctl_u2;
	u32 pll0_test_ctl;
	u32 pll0_test_ctl_u;
	u32 pll0_test_ctl_u1;
	u32 pll0_opmode;
};

enum clk_ctl_gpll_user_ctl_calypso {
	PLL_PLLOUT_MAIN_SHFT_CALYPSO = 0,
	PLL_PLLOUT_EVEN_SHFT_CALYPSO = 1,
	PLL_PLLOUT_ODD_SHFT_CALYPSO = 2,
	PLL_POST_DIV_EVEN_SHFT_CALYPSO = 10,
	PLL_POST_DIV_ODD_SHFT_CALYPSO = 14,
};

/* LPASS Audio CC register structure */
struct calypso_lpass_audio_cc {
	u8 _res0[0x28000];
	struct clock_rcg_mnd ext_mclk0_rcg;
	u8 _res0a[0x4];
	u32 codec_ext_mclk0_cbcr;
	u8 _res1[0xFE4];
	struct clock_rcg_mnd ext_mclk1_rcg;
	u8 _res1a[0x4];
	u32 codec_ext_mclk1_cbcr;
	u8 _res2[0x1098];
	struct clock_rcg_mnd wsa_mclk_2x_rcg;
	u8 _res2a[0x4];
	u32 wsa_mclk_2x_cbcr;
	u8 _res3[0x4];
	u32 wsa_mclk_cbcr;
	struct clock_rcg_mnd tx_mclk_2x_wsa_rcg;
	u8 _res4a[0x4];
	u32 tx_mclk_2x_wsa_cbcr;
	u32 tx_mclk_wsa_cbcr;
	u8 _res41[0x18];
	u32 wsa_mclk_mode_muxsel;
	u8 _res5[0x2ED4];
	struct clock_rcg_mnd wsa2_mclk_2x_rcg;
	u8 _res5a[0x4];
	u32 wsa2_mclk_2x_cbcr;
	u32 wsa2_mclk_cbcr;
	u8 _res51[0x04];
	u32 tx_mclk_wsa2_cbcr;
	u32 tx_mclk_2x_wsa2_cbcr;
	u8 _res6[0xfec];
	u32 codec_mem_cbcr;
	u32 codec_mem0_cbcr;
	u32 codec_mem0_sregr;
	u32 codec_mem0_cfg_sregr;
	u32 codec_mem0_cfg2_sregr;
	u32 codec_mem1_cbcr;
	u32 codec_mem1_sregr;
	u32 codec_mem1_cfg_sregr;
	u32 codec_mem1_cfg2_sregr;
	u32 codec_mem2_cbcr;
	u32 codec_mem2_sregr;
	u32 codec_mem2_cfg_sregr;
	u32 codec_mem2_cfg2_sregr;
	u32 codec_mem3_cbcr;
	u32 codec_mem3_sregr;
	u32 codec_mem3_cfg_sregr;
};

check_member(calypso_lpass_audio_cc, ext_mclk0_rcg, 0x28000);
check_member(calypso_lpass_audio_cc, codec_ext_mclk0_cbcr, 0x28018);
check_member(calypso_lpass_audio_cc, ext_mclk1_rcg, 0x29000);
check_member(calypso_lpass_audio_cc, codec_ext_mclk1_cbcr, 0x29018);
check_member(calypso_lpass_audio_cc, wsa_mclk_2x_rcg, 0x2A0B4);
check_member(calypso_lpass_audio_cc, wsa_mclk_2x_cbcr, 0x2A0CC);
check_member(calypso_lpass_audio_cc, wsa_mclk_cbcr, 0x2A0D4);
check_member(calypso_lpass_audio_cc, tx_mclk_2x_wsa_rcg, 0x2A0D8);
check_member(calypso_lpass_audio_cc, tx_mclk_2x_wsa_cbcr, 0x2A0F0);
check_member(calypso_lpass_audio_cc, wsa_mclk_mode_muxsel, 0x2A110);
check_member(calypso_lpass_audio_cc, wsa2_mclk_2x_rcg, 0x2CFE8);
check_member(calypso_lpass_audio_cc, wsa2_mclk_2x_cbcr, 0x2D000);
check_member(calypso_lpass_audio_cc, codec_mem_cbcr, 0x2E000);

/* LPASS Core GDSC register structure */
struct calypso_lpass_core_gdsc {
	u32 core_hm_gdscr;
	u8 _res0[0xB4];
	u32 lpass_core_gds_hm_ready;
	u8 _res1[0x8F44];
	u32 lpass_top_cc_lpass_core_sway_ahb_ls_cbcr;
};

check_member(calypso_lpass_core_gdsc, lpass_core_gds_hm_ready, 0x000B8);
check_member(calypso_lpass_core_gdsc, lpass_top_cc_lpass_core_sway_ahb_ls_cbcr, 0x09000);

/* LPASS AON CC register structure */
struct calypso_lpass_aon_cc {
	u8 _res1[0x9090];
	u32 lpass_audio_hm_gdscr;
	u8 _res2[0xC000 - 0x9094];
	u32 lpass_hm_collapse_vote_for_q6;
	};

check_member(calypso_lpass_aon_cc, lpass_audio_hm_gdscr, 0x9090);
check_member(calypso_lpass_aon_cc, lpass_hm_collapse_vote_for_q6, 0xc000);

/* LPASS AON MX CC register structure */
struct calypso_lpass_aon_mx_cc {
	u8 _res1[0x8028];
	u32 va_mem0_cbcr;
	u8 _res2[0xA014 - 0x802C];
	u32 tx_mclk_cbcr;
};

check_member(calypso_lpass_aon_mx_cc, va_mem0_cbcr, 0x8028);
check_member(calypso_lpass_aon_mx_cc, tx_mclk_cbcr, 0xA014);

/*
 * PCIE NOC register block
 */
struct calypso_pcie_noc {
	u8 _res0[0x268];
	u32 hscnoc_pcie_sf_qtc_cbcr;
	u8 _res1[0x270 - 0x26C];
	u32 hscnoc_pcie_slave_sf_east_cbcr;
	u8 _res2[0x278 - 0x274];
	u32 hscnoc_pcie_slave_sf_west_cbcr;
	u8 _res3[0x280 - 0x27C];
	u32 tcu_pcie_sf_qtc_cbcr;
	u8 _res4[0x2AC - 0x284];
	u32 pcie_noc_pwrctl_cbcr;
	u32 pcie_noc_sf_center_cbcr;
	u8 _res5[0x2B8 - 0x2B4];
	u32 pcie_noc_slave_sf_east_cbcr;
	u8 _res6[0x2C0 - 0x2BC];
	u32 pcie_noc_slave_sf_west_cbcr;
	u8 _res7[0x2DC - 0x2C4];
	u32 cnoc_pcie_west_tunnel_cbcr;
	u8 _res8[0x2E4 - 0x2E0];
	u32 cnoc_pcie_east_tunnel_cbcr;
	u8 _res9[0x300 - 0x2E8];
	u32 aggre_noc_pcie_east_tunnel_axi_cbcr;
	u32 aggre_noc_pcie_west_tunnel_axi_cbcr;
	u8 _res10[0x448 - 0x308];
	u32 trace_noc_pcie_3b_at_cbcr;
	u32 trace_noc_pcie_5_at_cbcr;
	u8 _res11[0x4E4 - 0x450];
	u32 pcie_link_xo_cbcr;
};
check_member(calypso_pcie_noc, hscnoc_pcie_sf_qtc_cbcr, 0x268);
check_member(calypso_pcie_noc, hscnoc_pcie_slave_sf_east_cbcr, 0x270);
check_member(calypso_pcie_noc, hscnoc_pcie_slave_sf_west_cbcr, 0x278);
check_member(calypso_pcie_noc, tcu_pcie_sf_qtc_cbcr, 0x280);
check_member(calypso_pcie_noc, pcie_noc_pwrctl_cbcr, 0x2AC);
check_member(calypso_pcie_noc, pcie_noc_sf_center_cbcr, 0x2B0);
check_member(calypso_pcie_noc, pcie_noc_slave_sf_east_cbcr, 0x2B8);
check_member(calypso_pcie_noc, pcie_noc_slave_sf_west_cbcr, 0x2C0);
check_member(calypso_pcie_noc, cnoc_pcie_west_tunnel_cbcr, 0x2DC);
check_member(calypso_pcie_noc, cnoc_pcie_east_tunnel_cbcr, 0x2E4);
check_member(calypso_pcie_noc, aggre_noc_pcie_east_tunnel_axi_cbcr, 0x300);
check_member(calypso_pcie_noc, aggre_noc_pcie_west_tunnel_axi_cbcr, 0x304);
check_member(calypso_pcie_noc, trace_noc_pcie_3b_at_cbcr, 0x448);
check_member(calypso_pcie_noc, trace_noc_pcie_5_at_cbcr, 0x44C);
check_member(calypso_pcie_noc, pcie_link_xo_cbcr, 0x4E4);

/*
 * PCIE5 register block
 * Embedded in calypso_gcc at offset 0xC3000 (absolute: GCC_BASE + 0xC3000)
 */
struct calypso_pcie_5 {
	u32 bcr;
	u32 gdscr;
	u8 _res0[0x18 - 0x8];
	u32 qmip_pcie_5_ahb_cbcr;
	u32 slv_q2a_axi_cbcr;
	u8 _res1[0x24 - 0x20];
	u32 slv_axi_cbcr;
	u8 _res2[0x38 - 0x28];
	u32 mstr_axi_cbcr;
	u8 _res3[0x4C - 0x3C];
	u32 aux_cbcr;
	u8 _res4[0x5C - 0x50];
	u32 pipe_cbcr;
	u8 _res5[0x70 - 0x60];
	u32 pipe_div2_cbcr;
	u8 _res6[0x80 - 0x74];
	u32 phy_rchng_cbcr;
	struct clock_rcg phy_rchng_rcg;
	u8 _res7a[0x9C - 0x8C];
	u32 pipe_muxr;
	u8 _res7b[0xC0 - 0xA0];
	u32 at_cbcr;
	u8 _res8[0xD0 - 0xC4];
	u32 aggre_noc_pcie_5_east_sf_axi_cbcr;
};
check_member(calypso_pcie_5, gdscr, 0x004);
check_member(calypso_pcie_5, qmip_pcie_5_ahb_cbcr, 0x018);
check_member(calypso_pcie_5, slv_q2a_axi_cbcr, 0x01C);
check_member(calypso_pcie_5, slv_axi_cbcr, 0x024);
check_member(calypso_pcie_5, mstr_axi_cbcr, 0x038);
check_member(calypso_pcie_5, aux_cbcr, 0x04C);
check_member(calypso_pcie_5, pipe_cbcr, 0x05C);
check_member(calypso_pcie_5, pipe_div2_cbcr, 0x070);
check_member(calypso_pcie_5, phy_rchng_cbcr, 0x080);
check_member(calypso_pcie_5, phy_rchng_rcg, 0x084);
check_member(calypso_pcie_5, pipe_muxr, 0x09C);
check_member(calypso_pcie_5, at_cbcr, 0x0C0);
check_member(calypso_pcie_5, aggre_noc_pcie_5_east_sf_axi_cbcr, 0x0D0);

struct calypso_disp_pll_clock {
	u32 pll_mode;
	u32 pll_opmode;
	u32 pll_state;
	u32 pll_status;
	u32 pll_l;
	u32 pll_alpha;
	u32 pll_user_ctl;
	u32 pll_user_ctl_u;
};

struct calypso_disp_cc {
	uint8_t _res0[0x010];
	uint32_t mdss_mdp_cbcr;
	uint8_t _res1[0x01C];
	uint32_t mdss_vsync_cbcr;
	uint8_t _res2[0x068];
	uint32_t mdss_dptx3_pixel0_cbcr;
	uint32_t mdss_dptx3_link_cbcr;
	uint32_t mdss_dptx3_link_intf_cbcr;
	uint32_t mdss_dptx3_aux_cbcr;
	uint8_t _res3[0x004];
	uint32_t mdss_ahb_cbcr;
	uint8_t _res4[0x09C];
	struct clock_rcg mdss_mdp_rcg;
	uint8_t _res5[0x010];
	struct clock_rcg mdss_vsync_rcg;
	uint8_t _res6[0x1A4];
	struct clock_rcg mdss_dptx3_pixel0_rcg;
	uint8_t _res7[0x010];
	struct clock_rcg mdss_dptx3_link_rcg;
	uint8_t _res8[0x014];
	struct clock_rcg mdss_dptx3_aux_rcg;
	uint8_t _res9[0x010];
	struct clock_rcg mdss_ahb_rcg;
	uint8_t	 _res10[0x0C98];
	uint32_t mdss_core_gdscr;
	uint8_t _res11[0x2028 - 0x1004];
	uint32_t mdss_ahb1_cbcr;
	uint8_t _res12[0x3000 - 0x202C];
	uint32_t mdss_core_int2_gdscr;
	uint8_t _res13[0x4008 - 0x3004];
	uint32_t mdss_rscc_vsync_cbcr;
	uint32_t mdss_rscc_ahb_cbcr;
	uint8_t _res14[0x2034];
	struct clock_rcg xo_rcg;
	uint8_t _res15[0x010];
	uint32_t xo_cbcr;
};

/* Offset checks (relative to DISP_CC_BASE) */
check_member(calypso_disp_cc, mdss_mdp_cbcr,		0x000010);
check_member(calypso_disp_cc, mdss_vsync_cbcr,		0x000030);
check_member(calypso_disp_cc, mdss_dptx3_pixel0_cbcr,	0x00009C);
check_member(calypso_disp_cc, mdss_dptx3_link_cbcr,	0x0000A0);
check_member(calypso_disp_cc, mdss_dptx3_link_intf_cbcr,	0x0000A4);
check_member(calypso_disp_cc, mdss_dptx3_aux_cbcr,	0x0000A8);
check_member(calypso_disp_cc, mdss_ahb_cbcr,		0x0000B0);
check_member(calypso_disp_cc, mdss_mdp_rcg,		0x000150);
check_member(calypso_disp_cc, mdss_vsync_rcg,		0x000168);
check_member(calypso_disp_cc, mdss_dptx3_pixel0_rcg,	0x000314);
check_member(calypso_disp_cc, mdss_dptx3_link_rcg,	0x00032C);
check_member(calypso_disp_cc, mdss_dptx3_aux_rcg,	0x000348);
check_member(calypso_disp_cc, mdss_ahb_rcg,		0x000360);
check_member(calypso_disp_cc, mdss_core_gdscr,		0x0001000);
check_member(calypso_disp_cc, mdss_ahb1_cbcr,		0x0002028);
check_member(calypso_disp_cc, mdss_core_int2_gdscr,	0x0003000);
check_member(calypso_disp_cc, mdss_rscc_vsync_cbcr,	0x0004008);
check_member(calypso_disp_cc, mdss_rscc_ahb_cbcr,	0x000400C);
check_member(calypso_disp_cc, xo_rcg,			0x0006044);
check_member(calypso_disp_cc, xo_cbcr,			0x000605C);


struct calypso_gcc {
	struct calypso_gpll gpll0;
	u8 _res0[0x27004 - 0x3A];
	u32 gcc_disp_ahb_cbcr;
	u32 gcc_disp_hf_axi_cbcr;
	u8 _res1[0x2C000 - 0x2700C];
	u32 gcc_usb3_phy_sec_bcr;
	u32 gcc_usb3phy_phy_sec_bcr;
	u8 _res2[0x2C010 - 0x2C008];
	u32 gcc_usb4_1_dp0_phy_sec_bcr;
	u8 _res3[0x3F000 - 0x2C014];
	u32 gcc_cfg_noc_usb3_prim_axi_cbcr;
	u32 gcc_cfg_noc_usb_anoc_ahb_cbcr;
	u32 gcc_cfg_noc_usb_anoc_south_ahb_cbcr;
	u32 gcc_aggre_usb3_prim_axi_cbcr;
	u8 _res4[0x3F018 - 0x3F010];
	u32 gcc_usb30_prim_bcr;
	u32 gcc_usb30_prim_gdscr;
	u8 _res5[0x3F030 - 0x3F020];
	u32 gcc_usb30_prim_master_cbcr;
	u8 _res6[0x3F044 - 0x3F034];
	u32 gcc_usb30_prim_sleep_cbcr;
	u32 gcc_usb30_prim_mock_utmi_cbcr;
	struct clock_rcg usb30_prim_master_rcg;
	u8 _res7[0x3F080 - 0x3F054];
	u32 gcc_usb3_prim_phy_aux_cbcr;
	u32 gcc_usb3_prim_phy_com_aux_cbcr;
	u32 gcc_usb3_prim_phy_pipe_cbcr;
	u32 gcc_usb3_prim_phy_pipe_muxr;
	u8 _res8[0x47020 - 0x3F090];
	u32 gcc_lpass_cfg_noc_sway_cbcr;
	u8 _res9[0x50000 - 0x47024];
	u32 qspi_bcr;
	u32 qspi_cnoc_ahb_cbcr;
	u32 qspi_core_cbcr;
	struct clock_rcg qspi_core;
	u8 _res10[0x54000 - 0x50014];
	u32 gcc_usb3_uniphy_mp0_bcr;
	u32 gcc_usb3uniphy_phy_mp0_bcr;
	u32 gcc_usb3_mp_ss0_phy_bcr;
	u32 gcc_usb3_mp_ss0_phy_gdscr;
	u8 _res11[0x54020 - 0x54010];
	u32 gcc_usb3_uniphy_mp1_bcr;
	u32 gcc_usb3uniphy_phy_mp1_bcr;
	u32 gcc_usb3_mp_ss1_phy_bcr;
	u32 gcc_usb3_mp_ss1_phy_gdscr;
	u8 _res12[0x62000 - 0x54030];
	u32 apcs_clk_br_en;
	u8 _res13[0x62008 - 0x62004];
	u32 apcs_clk_br_en1;
	u8 _res14[0x62010 - 0x6200C];
	u32 apcs_clk_br_en2;
	u8 _res15[0x62018 - 0x62014];
	u32 apcs_clk_br_en3;
	u8 _res16[0x62020 - 0x6201C];
	u32 apcs_clk_br_en4;
	u8 _res17[0x62028 - 0x62024];
	u32 apcs_clk_br_en5;
	u8 _res18a[0x62030 - 0x6202C];
	u32 apcs_clk_br_en6;
	u8 _res18b[0x62040 - 0x62034];
	u32 apcs_pll_br_en;
	u8 _res19[0x73168 - 0x62044];
	u32 gcc_hscnoc_east_at_cbcr;
	u8 _res20[0x74060 - 0x7316C];
	u32 gcc_config_noc_at_cbcr;
	u8 _res21[0x76004 - 0x74064];
	u32 gcc_sys_noc_axi_cbcr;
	u8 _res22[0x82008 - 0x76008];
	u32 gcc_aggre_noc_south_ahb_cfg_cbcr;
	u8 _res23[0x82050 - 0x8200C];
	u32 gcc_aggre_noc_south_2_axi_cbcr;
	u32 gcc_aggre_noc_south_2_hs_axi_cbcr;
	u8 _res24[0x82064 - 0x82058];
	u32 anoc_pcie_pwrctl_cbcr;
	u8 _res25[0x9A000 - 0x82068];
	u32 gcc_cfg_noc_usb3_mp_axi_cbcr;
	u32 gcc_aggre_usb3_mp_axi_cbcr;
	u8 _res26[0x9A00C - 0x9A008];
	u32 gcc_usb30_mp_bcr;
	u32 gcc_usb30_mp_gdscr;
	u8 _res27[0x9A024 - 0x9A014];
	u32 gcc_usb30_mp_master_cbcr;
	u8 _res28[0x9A034 - 0x9A028];
	u32 gcc_usb30_mp_sleep_cbcr;
	u32 gcc_usb30_mp_mock_utmi_cbcr;
	struct clock_rcg usb30_mp_master_rcg;
	u8 _res29[0x9A070 - 0x9A044];
	u32 gcc_usb3_mp_phy_aux_cbcr;
	u32 gcc_usb3_mp_phy_com_aux_cbcr;
	u32 gcc_usb3_mp_phy_pipe_0_cbcr;
	u32 gcc_usb3_mp_phy_pipe_0_muxr;
	u32 gcc_usb3_mp_phy_pipe_1_cbcr;
	u32 gcc_usb3_mp_phy_pipe_1_muxr;
	u8 _res30[0x9C030 - 0x9A088];
	u32 trace_noc_tcu_pcie_qtc_at_cbcr;
	u8 _res31[0xAD024 - 0x9C034];
	u32 gcc_qusb2phy_prim_bcr;
	u8 _res32[0xAE000 - 0xAD028];
	u32 gcc_qusb2phy_sec_bcr;
	u8 _res33[0xB8008 - 0xAE004];
	u32 pcie_rscc_xo_cbcr;
	u8 _res34[0xB9048 - 0xB800C];
	u32 smmu_pcie_qtc_at_cbcr;
	u8 _res35[0xBA000 - 0xB904C];
	struct calypso_pcie_noc pcie_noc;
	u8 _res36[0xBA4F8 - 0xBA4E8];
	u32 pcie_5_cfg_ahb_cbcr;
	u8 _res37[0xBE000 - 0xBA4FC];
	u32 gcc_usb3_phy_tert_bcr;
	u32 gcc_usb3phy_phy_tert_bcr;
	u8 _res38[0xBE010 - 0xBE008];
	u32 gcc_usb4_2_dp0_phy_tert_bcr;
	u8 _res39[0xC3000 - 0xBE014];
	struct calypso_pcie_5 pcie_5;
	u8 _res40[0xC5028 - 0xC30D4];
	u32 qup_oob_s_ahb_cbcr;
	u32 qup_oob_core_cbcr;
	u8 _res41[0xC503C - 0xC5030];
	u32 qup_oob_core_cdivr;
	u32 qup_oob_core_2x_cbcr;
	u8 _res42[0xC517C - 0xc5044];
	u32 qup_wrap1_m_ahb_cbcr;
	u32 qup_wrap1_s_ahb_cbcr;
	u32 qup_wrap1_core_cbcr;
	u8 _res43[0xC5194 - 0xC5188];
	u32 qup_wrap1_core_cdivr;
	u32 qup_wrap1_core_2x_cbcr;
	u8 _res44[0xC51A8 - 0xC519C];
	struct clock_rcg qup_wrap1_core_2x;
	u8 _res45[0xC52D4 - 0xC51B0];
	u32 qup_wrap2_m_ahb_cbcr;
	u32 qup_wrap2_s_ahb_cbcr;
	u32 qup_wrap2_core_cbcr;
	u8 _res46[0xC52EC - 0xC52E0];
	u32 qup_wrap2_core_cdivr;
	u32 qup_wrap2_core_2x_cbcr;
	u8 _res47[0xC5300 - 0xC52F4];
	struct clock_rcg qup_wrap2_core_2x;
	u8 _res48[0xC542C - 0xC5308];
	u32 qup_wrap0_m_ahb_cbcr;
	u32 qup_wrap0_s_ahb_cbcr;
	u32 qup_wrap0_core_cbcr;
	u8 _res49[0xC5444 - 0xC5438];
	u32 qup_wrap0_core_cdivr;
	u32 qup_wrap0_core_2x_cbcr;
	u8 _res50[0xC5458 - 0xC544C];
	struct clock_rcg qup_wrap0_core_2x;
	u8 _res51[0xC9000 - 0xC5460];
	u32 gcc_qusb2phy_tert_bcr;
	u8 _res52[0xCA000 - 0xC9004];
	u32 qusb2phy_hs0_mp_bcr;
	u8 _res53[0xD2004 - 0xCA004];
	u32 pcie_phy_5_gdscr;
	u8 _res54[0xD2030 - 0xD2008];
	u32 pcie_phy_5_aux_cbcr;
	u8 _res55[0xDB000 - 0xD2034];
	u32 gcc_usb3_phy_prim_bcr;
	u32 gcc_usb3phy_phy_prim_bcr;
	u8 _res56[0xDB010 - 0xDB008];
	u32 gcc_usb4_0_dp0_phy_prim_bcr;
	u8 _res57[0xE1000 - 0xDB014];
	u32 gcc_cfg_noc_usb3_tert_axi_cbcr;
	u32 gcc_aggre_usb3_tert_axi_cbcr;
	u8 _res58[0xE100C - 0xE1008];
	u32 gcc_usb30_tert_bcr;
	u32 gcc_usb30_tert_gdscr;
	u8 _res59[0xE1024 - 0xE1014];
	u32 gcc_usb30_tert_master_cbcr;
	u8 _res60[0xE1034 - 0xE1028];
	u32 gcc_usb30_tert_sleep_cbcr;
	u32 gcc_usb30_tert_mock_utmi_cbcr;
	struct clock_rcg usb30_tert_master_rcg;
	u8 _res61[0xE1070 - 0xE1044];
	u32 gcc_usb3_tert_phy_aux_cbcr;
	u32 gcc_usb3_tert_phy_com_aux_cbcr;
	u32 gcc_usb3_tert_phy_pipe_cbcr;
	u32 gcc_usb3_tert_phy_pipe_muxr;
	u8 _res62[0xE2000 - 0xE1080];
	u32 gcc_cfg_noc_usb3_sec_axi_cbcr;
	u32 gcc_aggre_usb3_sec_axi_cbcr;
	u8 _res63[0xE200C - 0xE2008];
	u32 gcc_usb30_sec_bcr;
	u32 gcc_usb30_sec_gdscr;
	u8 _res64[0xE2024 - 0xE2014];
	u32 gcc_usb30_sec_master_cbcr;
	u8 _res65[0xE2034 - 0xE2028];
	u32 gcc_usb30_sec_sleep_cbcr;
	u32 gcc_usb30_sec_mock_utmi_cbcr;
	struct clock_rcg usb30_sec_master_rcg;
	u8 _res66[0xE2070 - 0xE2044];
	u32 gcc_usb3_sec_phy_aux_cbcr;
	u32 gcc_usb3_sec_phy_com_aux_cbcr;
	u32 gcc_usb3_sec_phy_pipe_cbcr;
	u32 gcc_usb3_sec_phy_pipe_muxr;
	u8 _res67[0xE6000 - 0xE2080];
	u32 qusb2phy_hs1_mp_bcr;
	u8 _res68[0xE7004 - 0xE6004];
	u32 qup_oob_m_ahb_cbcr;
	u8 _res69[0xE7014 - 0xE7008];
	struct qupv3_clock qup_wrap3_s[2];
};

check_member(calypso_gcc, gcc_disp_ahb_cbcr, 0x27004);
check_member(calypso_gcc, gcc_disp_hf_axi_cbcr, 0x27008);
check_member(calypso_gcc, qspi_bcr, 0x50000);
check_member(calypso_gcc, gcc_usb3_phy_sec_bcr, 0x2C000);
check_member(calypso_gcc, gcc_usb3phy_phy_sec_bcr, 0x2C004);
check_member(calypso_gcc, gcc_usb4_1_dp0_phy_sec_bcr, 0x2C010);
check_member(calypso_gcc, gcc_cfg_noc_usb3_prim_axi_cbcr, 0x3F000);
check_member(calypso_gcc, gcc_usb30_prim_bcr, 0x3F018);
check_member(calypso_gcc, gcc_usb30_prim_gdscr, 0x3F01C);
check_member(calypso_gcc, gcc_usb30_prim_master_cbcr, 0x3F030);
check_member(calypso_gcc, gcc_usb30_prim_sleep_cbcr, 0x3F044);
check_member(calypso_gcc, gcc_usb30_prim_mock_utmi_cbcr, 0x3F048);
check_member(calypso_gcc, usb30_prim_master_rcg, 0x3F04C);
check_member(calypso_gcc, gcc_usb3_prim_phy_aux_cbcr, 0x3F080);
check_member(calypso_gcc, gcc_usb3_prim_phy_pipe_cbcr, 0x3F088);
check_member(calypso_gcc, gcc_usb3_mp_ss0_phy_gdscr, 0x5400C);
check_member(calypso_gcc, gcc_usb3_mp_ss1_phy_gdscr, 0x5402C);
check_member(calypso_gcc, gcc_cfg_noc_usb3_mp_axi_cbcr, 0x9A000);
check_member(calypso_gcc, gcc_usb30_mp_bcr, 0x9A00C);
check_member(calypso_gcc, gcc_usb30_mp_gdscr, 0x9A010);
check_member(calypso_gcc, gcc_usb30_mp_master_cbcr, 0x9A024);
check_member(calypso_gcc, gcc_usb30_mp_sleep_cbcr, 0x9A034);
check_member(calypso_gcc, gcc_usb3_mp_phy_aux_cbcr, 0x9A070);
check_member(calypso_gcc, gcc_usb3_mp_phy_pipe_0_cbcr, 0x9A078);
check_member(calypso_gcc, gcc_usb3_mp_phy_pipe_1_cbcr, 0x9A080);
check_member(calypso_gcc, gcc_qusb2phy_prim_bcr, 0xAD024);
check_member(calypso_gcc, gcc_qusb2phy_sec_bcr, 0xAE000);
check_member(calypso_gcc, qusb2phy_hs0_mp_bcr, 0xCA000);
check_member(calypso_gcc, gcc_usb3_phy_tert_bcr, 0xBE000);
check_member(calypso_gcc, gcc_usb3phy_phy_tert_bcr, 0xBE004);
check_member(calypso_gcc, gcc_usb4_2_dp0_phy_tert_bcr, 0xBE010);
check_member(calypso_gcc, gcc_qusb2phy_tert_bcr, 0xC9000);
check_member(calypso_gcc, gcc_usb3_phy_prim_bcr, 0xDB000);
check_member(calypso_gcc, gcc_usb3phy_phy_prim_bcr, 0xDB004);
check_member(calypso_gcc, gcc_usb4_0_dp0_phy_prim_bcr, 0xDB010);
check_member(calypso_gcc, gcc_cfg_noc_usb3_tert_axi_cbcr, 0xE1000);
check_member(calypso_gcc, gcc_usb30_tert_bcr, 0xE100C);
check_member(calypso_gcc, gcc_usb30_tert_gdscr, 0xE1010);
check_member(calypso_gcc, gcc_usb30_tert_master_cbcr, 0xE1024);
check_member(calypso_gcc, gcc_usb3_tert_phy_aux_cbcr, 0xE1070);
check_member(calypso_gcc, gcc_cfg_noc_usb3_sec_axi_cbcr, 0xE2000);
check_member(calypso_gcc, gcc_usb30_sec_bcr, 0xE200C);
check_member(calypso_gcc, gcc_usb30_sec_gdscr, 0xE2010);
check_member(calypso_gcc, gcc_usb30_sec_master_cbcr, 0xE2024);
check_member(calypso_gcc, gcc_usb30_sec_sleep_cbcr, 0xE2034);
check_member(calypso_gcc, gcc_usb3_sec_phy_aux_cbcr, 0xE2070);
check_member(calypso_gcc, gcc_usb3_sec_phy_pipe_cbcr, 0xE2078);
check_member(calypso_gcc, qusb2phy_hs1_mp_bcr, 0xE6000);
check_member(calypso_gcc, apcs_clk_br_en, 0x62000);
check_member(calypso_gcc, apcs_clk_br_en1, 0x62008);
check_member(calypso_gcc, gcc_hscnoc_east_at_cbcr, 0x73168);
check_member(calypso_gcc, gcc_config_noc_at_cbcr, 0x74060);
check_member(calypso_gcc, gcc_sys_noc_axi_cbcr, 0x76004);
check_member(calypso_gcc, gcc_aggre_noc_south_ahb_cfg_cbcr, 0x82008);
check_member(calypso_gcc, gcc_aggre_noc_south_2_axi_cbcr, 0x82050);
check_member(calypso_gcc, gcc_aggre_noc_south_2_hs_axi_cbcr, 0x82054);
check_member(calypso_gcc, apcs_clk_br_en2, 0x62010);
check_member(calypso_gcc, apcs_clk_br_en3, 0x62018);
check_member(calypso_gcc, apcs_clk_br_en4, 0x62020);
check_member(calypso_gcc, apcs_clk_br_en5, 0x62028);
check_member(calypso_gcc, apcs_pll_br_en, 0x62040);
check_member(calypso_gcc, pcie_rscc_xo_cbcr, 0xB8008);
check_member(calypso_gcc, smmu_pcie_qtc_at_cbcr, 0xB9048);
check_member(calypso_gcc, pcie_noc, 0xBA000);
check_member(calypso_gcc, pcie_5_cfg_ahb_cbcr, 0xBA4F8);
check_member(calypso_gcc, pcie_5, 0xC3000);
check_member(calypso_gcc, qup_oob_s_ahb_cbcr, 0xC5028);
check_member(calypso_gcc, qup_oob_core_cbcr, 0xC502C);
check_member(calypso_gcc, qup_oob_core_cdivr, 0xC503C);
check_member(calypso_gcc, qup_oob_core_2x_cbcr, 0xC5040);
check_member(calypso_gcc, qup_wrap1_m_ahb_cbcr, 0xC517C);
check_member(calypso_gcc, qup_wrap1_core_2x, 0xC51A8);
check_member(calypso_gcc, qup_wrap2_m_ahb_cbcr, 0xC52D4);
check_member(calypso_gcc, qup_wrap2_core_2x, 0xC5300);
check_member(calypso_gcc, gcc_lpass_cfg_noc_sway_cbcr, 0x47020);
check_member(calypso_gcc, qup_wrap0_m_ahb_cbcr, 0xC542C);
check_member(calypso_gcc, qup_wrap0_core_2x, 0xC5458);
check_member(calypso_gcc, pcie_phy_5_gdscr, 0xD2004);
check_member(calypso_gcc, pcie_phy_5_aux_cbcr, 0xD2030);
check_member(calypso_gcc, qup_oob_m_ahb_cbcr, 0xE7004);
check_member(calypso_gcc, qup_wrap3_s, 0xE7014);

struct calypso_qupv3_qspi_se_serial {
	u32 cbcr;
	u32 sregr;
	u32 cfg_sregr;
	u32 cfg2_sregr;
	u32 cdivr;
};

struct calypso_qupv3_qspi_rcg {
	struct clock_rcg_mnd clk;
	struct clock_rcg_dfsr dfsr_clk;
};

struct calypso_qupv3_wrap {
	struct qupv3_clock qupv3_s0;
	struct qupv3_clock qupv3_s1;
	struct calypso_qupv3_qspi_se_serial qupv3_s2;
	struct calypso_qupv3_qspi_se_serial qupv3_s3;
	struct qupv3_clock qupv3_s4;
	struct qupv3_clock qupv3_s5;
	struct calypso_qupv3_qspi_se_serial qupv3_s6;
	struct qupv3_clock qupv3_s7;
	struct calypso_qupv3_qspi_rcg qupv3_s6_qspi;
	u32 qupv3_s6_qspi_cbcr;
	u32 qupv3_s2_qspi_cbcr;
	struct calypso_qupv3_qspi_rcg qupv3_s2_qspi;
	u32 qupv3_s3_qspi_cbcr;
	struct calypso_qupv3_qspi_rcg qupv3_s3_qspi;
};

struct calypso_qupv3_oob_wrap {
	struct calypso_qupv3_qspi_se_serial qupv3_s0;
	struct calypso_qupv3_qspi_se_serial qupv3_s1;
	u32 tcxo_cbcr;
	u32 qupv3_s0_qspi_cbcr;
	struct calypso_qupv3_qspi_rcg qupv3_s0_qspi;
	struct calypso_qupv3_qspi_rcg qupv3_s1_qspi;
	u32 qupv3_s1_qspi_cbcr;
};

enum clk_qup {
	QUP_WRAP0_S0,
	QUP_WRAP0_S1,
	QUP_WRAP0_S2,
	QUP_WRAP0_S3,
	QUP_WRAP0_S4,
	QUP_WRAP0_S5,
	QUP_WRAP0_S6,
	QUP_WRAP0_S7,
	QUP_WRAP1_S0,
	QUP_WRAP1_S1,
	QUP_WRAP1_S2,
	QUP_WRAP1_S3,
	QUP_WRAP1_S4,
	QUP_WRAP1_S5,
	QUP_WRAP1_S6,
	QUP_WRAP1_S7,
	QUP_WRAP2_S0,
	QUP_WRAP2_S1,
	QUP_WRAP2_S2,
	QUP_WRAP2_S3,
	QUP_WRAP2_S4,
	QUP_WRAP2_S5,
	QUP_WRAP2_S6,
	QUP_WRAP2_S7,
	QUP_WRAP3_S0,
	QUP_WRAP3_S1,
};

/* PCIe clock indices - each maps to a CBCR register in pcie_cfg[]. */
enum clk_pcie {
	GCC_AGGRE_NOC_PCIE_5_EAST_SF_AXI_CLK,
	GCC_AGGRE_NOC_PCIE_EAST_TUNNEL_AXI_CLK,
	GCC_AGGRE_NOC_PCIE_WEST_TUNNEL_AXI_CLK,
	GCC_ANOC_PCIE_PWRCTL_CLK,
	GCC_CNOC_PCIE_EAST_TUNNEL_CLK,
	GCC_CNOC_PCIE_WEST_TUNNEL_CLK,
	GCC_PCIE_LINK_XO_CLK,
	GCC_HSCNOC_PCIE_SF_QTC_CLK,
	GCC_HSCNOC_PCIE_SLAVE_SF_EAST_CLK,
	GCC_HSCNOC_PCIE_SLAVE_SF_WEST_CLK,
	GCC_PCIE_NOC_PWRCTL_CLK,
	GCC_PCIE_NOC_SF_CENTER_CLK,
	GCC_PCIE_NOC_SLAVE_SF_EAST_CLK,
	GCC_PCIE_NOC_SLAVE_SF_WEST_CLK,
	GCC_SMMU_PCIE_QTC_AT_CLK,
	GCC_TCU_PCIE_SF_QTC_CLK,
	GCC_TRACE_NOC_PCIE_3B_AT_CLK,
	GCC_TRACE_NOC_PCIE_5_AT_CLK,
	GCC_TRACE_NOC_TCU_PCIE_QTC_AT_CLK,
	GCC_PCIE_5_AT_CLK,
	GCC_PCIE_5_AUX_CLK,
	GCC_PCIE_5_CFG_AHB_CLK,
	GCC_PCIE_5_MSTR_AXI_CLK,
	GCC_PCIE_5_PHY_RCHNG_CLK,
	GCC_PCIE_5_PIPE_DIV2_CLK,
	GCC_PCIE_5_SLV_AXI_CLK,
	GCC_PCIE_5_SLV_Q2A_AXI_CLK,
	GCC_PCIE_PHY_5_AUX_CLK,
	GCC_PCIE_5_PIPE_CLK,
	GCC_PCIE_5_PIPE_MUXR,
	GCC_QMIP_PCIE_5_AHB_CLK,
	PCIE_CLK_COUNT,
};

struct pcie {
	uint32_t *gdscr;
	uint32_t *clk;
	uint32_t *clk_br_en;
	int vote_bit;
};

enum clk_gdsc {
	PCIE_5_GDSC,
	PCIE_5_PHY_GDSC,
	MAX_GDSC,
};

/* Pipe clock source select: 0 = PHY pipe clock (post-PHY init) */
#define GCC_PCIE_5_PIPE_SRC_SEL		0

enum clk_lpass {
	LPASS_CODEC_MEM_CBCR,
	LPASS_CODEC_MEM0_CBCR,
	LPASS_CODEC_MEM1_CBCR,
	LPASS_CODEC_MEM2_CBCR,
	LPASS_CODEC_MEM3_CBCR,
	LPASS_EXT_MCLK0_CBCR,
	LPASS_EXT_MCLK1_CBCR,
	LPASS_AON_MX_CC_TX_MCLK_CBCR,
	LPASS_AON_MX_CC_VA_MEM0_CBCR,
	LPASS_TX_MCLK_2X_WSA_CBCR,
	LPASS_TX_MCLK_WSA_CBCR,
	LPASS_WSA_MCLK_2X_CBCR,
	LPASS_WSA_MCLK_CBCR,
	LPASS_TX_MCLK_2X_WSA2_CBCR,
	LPASS_TX_MCLK_WSA2_CBCR,
	LPASS_WSA2_MCLK_2X_CBCR,
	LPASS_WSA2_MCLK_CBCR,
	LPASS_CLK_COUNT
};

enum clk_disp_gdsc {
	DISP_CC_CORE_GDSC,
	MAX_DISP_GDSC,
};

enum clk_mdss {
	GCC_DISP_AHB_CBCR,
	GCC_DISP_XO_CBCR,
	GCC_DISP_HF_AXI_CBCR,
	DISP_CC_MDSS_AHB_CBCR,
	DISP_CC_MDSS_MDP_CBCR,
	DISP_CC_MDSS_VSYNC_CBCR,
	DISP_CC_MDSS_RSCC_AHB_CBCR,
	DISP_CC_MDSS_RSCC_VSYNC_CBCR,
	DISP_CC_XO_CBCR,
	DISP_CC_MDSS_DPTX3_PIXEL0_CBCR,
	DISP_CC_MDSS_DPTX3_LINK_CBCR,
	DISP_CC_MDSS_DPTX3_AUX_CBCR,
	DISP_CC_MDSS_DPTX3_LINK_INTF_CBCR,
	MDSS_CLK_COUNT,
};

enum cb_err clock_enable_pcie(enum clk_pcie clk_type);
enum cb_err clock_configure_mux(enum clk_pcie clk_type, u32 src_type);
enum cb_err clock_enable_gdsc(enum clk_gdsc gdsc_type);
enum cb_err clock_configure_pcie(void);
enum cb_err lpass_init(void);
void enable_disp_clock_tcsr(void);
enum cb_err clock_enable_disp_gdsc(enum clk_disp_gdsc gdsc_type);
void enable_mdss_clk(void);
enum cb_err mdss_clock_enable(enum clk_mdss clk_type);
enum cb_err disp_pll_init_and_set(struct calypso_disp_pll_clock *disp_pll,
	u32 l_val, u32 alpha_val);

/* USB clock enums */
enum clk_usb_gdsc {
	USB30_MP_GDSC,
	USB3_SS0_PHY_GDSC,
	USB3_SS1_PHY_GDSC,
	USB30_PRIM_GDSC,
	USB30_SEC_GDSC,
	USB30_TERT_GDSC,
	MAX_USB_GDSC,
};

enum clk_usb_mp {
	USB30_MP_MASTER_CBCR,
	USB30_MP_SLEEP_CBCR,
	USB30_MP_MOCK_UTMI_CBCR,
	USB3_MP_PHY_AUX_CBCR,
	USB3_MP_PHY_COM_AUX_CBCR,
	USB3_MP_PHY_PIPE_0_CBCR,
	USB3_MP_PHY_PIPE_1_CBCR,
	CFG_NOC_USB3_MP_AXI_CBCR,
	AGGRE_USB3_MP_AXI_CBCR,
	CFG_NOC_USB_ANOC_SOUTH_AHB_CBCR,
	USB_CLK_COUNT,
};

enum clk_usb_prim {
	USB_PRIM_CFG_NOC_USB_ANOC_AHB_CBCR,
	USB_PRIM_CFG_NOC_USB_ANOC_SOUTH_AHB_CBCR,
	USB_PRIM_AGGRE_USB3_PRIM_AXI_CBCR,
	USB_PRIM_USB30_PRIM_MASTER_CBCR,
	USB_PRIM_USB30_PRIM_SLEEP_CBCR,
	USB_PRIM_USB30_PRIM_MOCK_UTMI_CBCR,
	USB_PRIM_USB3_PRIM_PHY_AUX_CBCR,
	USB_PRIM_USB3_PRIM_PHY_COM_AUX_CBCR,
	USB_PRIM_USB3_PRIM_PHY_PIPE_CBCR,
	USB_PRIM_CFG_NOC_USB3_PRIM_AXI_CBCR,
	USB_PRIM_CLK_COUNT,
};

enum clk_usb_sec {
	USB_SEC_CFG_NOC_USB3_SEC_AXI_CBCR,
	USB_SEC_AGGRE_USB3_SEC_AXI_CBCR,
	USB_SEC_USB30_SEC_MASTER_CBCR,
	USB_SEC_USB30_SEC_SLEEP_CBCR,
	USB_SEC_USB30_SEC_MOCK_UTMI_CBCR,
	USB_SEC_USB3_SEC_PHY_AUX_CBCR,
	USB_SEC_USB3_SEC_PHY_COM_AUX_CBCR,
	USB_SEC_USB3_SEC_PHY_PIPE_CBCR,
	USB_SEC_CLK_COUNT,
};

enum clk_usb_tert {
	USB_TERT_CFG_NOC_USB3_TERT_AXI_CBCR,
	USB_TERT_AGGRE_USB3_TERT_AXI_CBCR,
	USB_TERT_USB30_TERT_MASTER_CBCR,
	USB_TERT_USB30_TERT_SLEEP_CBCR,
	USB_TERT_USB30_TERT_MOCK_UTMI_CBCR,
	USB_TERT_USB3_TERT_PHY_AUX_CBCR,
	USB_TERT_USB3_TERT_PHY_COM_AUX_CBCR,
	USB_TERT_USB3_TERT_PHY_PIPE_CBCR,
	USB_TERT_CFG_NOC_USB_ANOC_AHB_CBCR,
	USB_TERT_CFG_NOC_USB_ANOC_SOUTH_AHB_CBCR,
	USB_TERT_CLK_COUNT,
};

enum clk_pipe_usb {
	USB3_PHY_PIPE_0,
	USB3_PHY_PIPE_1,
	USB3_PRIM_PHY_PIPE,
	USB3_SEC_PHY_PIPE,
	USB3_TERT_PHY_PIPE,
	USB3_PIPE_CLK_COUNT,
};

enum clk_usb_phy_src_sel {
	USB_PHY_PIPE_SRC_SEL = 0,
	USB_PHY_XO_SRC_SEL = 2,
};

/* USB clock functions */
void clock_configure_usb(void);
enum cb_err clock_enable_usb_gdsc(enum clk_usb_gdsc gdsc_type);
enum cb_err usb_mp_clock_enable(enum clk_usb_mp clk_type);
enum cb_err usb_prim_clock_enable(enum clk_usb_prim clk_type);
enum cb_err usb_sec_clock_enable(enum clk_usb_sec clk_type);
enum cb_err usb_tert_clock_enable(enum clk_usb_tert clk_type);
enum cb_err usb_clock_configure_mux(enum clk_pipe_usb clk_type, u32 src_type);
void usb_mp_clock_reset(enum clk_usb_mp clk_type, bool assert);

/* Hardware base pointers */
static struct aoss *const aoss = (void *)AOSS_CC_BASE;
static struct calypso_gcc *const gcc = (void *)GCC_BASE;
static struct calypso_ncc0_clock *const apss_ncc0 = (void *)NCC0_BASE;
static struct calypso_qupv3_wrap *const qup_wrap0_clk = (void *)GCC_QUPV3_WRAP0_BASE;
static struct calypso_qupv3_wrap *const qup_wrap1_clk = (void *)GCC_QUPV3_WRAP1_BASE;
static struct calypso_qupv3_wrap *const qup_wrap2_clk = (void *)GCC_QUPV3_WRAP2_BASE;
static struct calypso_qupv3_oob_wrap *const qup_oob_clk = (void *)GCC_QUPV3_OOB_BASE;

static struct calypso_lpass_audio_cc *const lpass_audio_cc = (void *)LPASS_AUDIO_CC_PLL_BASE;
static struct calypso_lpass_aon_cc *const lpass_aon_cc = (void *)LPASS_AON_CC_BASE;
static struct calypso_lpass_aon_mx_cc *const lpass_aon_mx_cc = (void *)LPASS_AON_MX_CC_BASE;

static struct calypso_lpass_core_gdsc *const lpass_core_gdsc = (void *)LPASS_CORE_GDSC_REG_BASE;
static struct calypso_disp_pll_clock *const apss_disp_pll0 = (void *)DISP_PLL0_BASE;
static struct calypso_disp_pll_clock *const apss_disp_pll1 = (void *)DISP_PLL1_BASE;
static struct calypso_disp_cc *const disp_cc = (void *)DISP_CC_BASE;

enum cb_err pll_init_and_set(struct calypso_ncc0_clock *ncc0, u32 l_val);
#endif	// __SOC_QUALCOMM_CALYPSO_CLOCK_H__
