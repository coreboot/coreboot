/* SPDX-License-Identifier: GPL-2.0-only */

#include <device/mmio.h>
#include <soc/clock.h>
#include <soc/display/mdssreg.h>
#include <console/console.h>
#include <soc/display/edp_link_train.h>
#include <soc/display/edp_reg.h>
#include <soc/qcom_spmi.h>
#include <gpio.h>

#define MDSS_MDP_MAX_PREFILL_FETCH 24

/*
 * INTF_POLARITY_CTL: bit0=HSYNC, bit1=VSYNC (1=negative polarity), bit2=DEN
 * (always 0, HDMI-only). Ported from sde_hw_intf_setup_timing_engine()'s
 * INTF_DP branch (hsync_polarity/vsync_polarity = the mode's actual negative-
 * sync flags). m->phsync/pvsync are '+'/'-' chars (edid.h), not booleans -
 * a plain truthiness check against them is always true (both chars are
 * non-zero), which is why this was previously always 0x3 regardless of the
 * mode's real polarity.
 */
static uint32_t edp_polarity_ctl(const struct edid_mode *m)
{
	return (m->phsync == '-' ? BIT(0) : 0) | (m->pvsync == '-' ? BIT(1) : 0);
}

void intf_tg_setup(struct edid *edid, const struct mdss_panel_config *cfg)
{
	const struct edid_mode *m;
	uint32_t active_ha, h_total, h_start, h_end, h_data_end;
	uint32_t v_total, v_start, v_pw;
	struct mdp_intf_regs *intf = cfg->dsi_controller ? mdp_intf2 : mdp_intf;

	if (!edid)
		return;

	m = &edid->mode;
	if (!m->ha || !m->va)
		return;

	v_total = m->va + m->vbl;
	v_pw    = m->vspw;

	if (cfg->dsc_ratio_x1000 > 0 && cfg->intf_num == 5) {
		/*
		 * eDP + DSC: INTF_5 sees the DSC-compressed active width,
		 * combined with eDP's existing wide_bus=2 (2 pixels/clk)
		 * halving. edp_lclk's own timing registers (programmed
		 * separately in edp_ctrl_timing_cfg()) stay uncompressed -
		 * those describe the real panel timing sent as MSA, while
		 * this INTF sits upstream of the DSC encoder in the MDP
		 * pipeline and times the compressed pixel stream feeding it.
		 *
		 * Horizontal decomposition ported component-by-component from
		 * HLOS's drm_mode_to_intf_timing_params() + sde_hw_intf_setup_
		 * timing_engine() (sde_encoder_phys_vid.c / sde_hw_intf.c),
		 * rather than the single merged h_total/h_start this driver
		 * uses for the non-DSC eDP path below - DSC's DTO correction
		 * needs the active-width and back-porch terms kept separate:
		 *   xres          = compressed active width (wide_bus-divided)
		 *   back_porch    = (hbl - hspw) / wide_bus, i.e. hbl with the
		 *                   sync pulse width split back out - DP/eDP
		 *                   folds front porch entirely into back porch
		 *                   (hso drops out), confirmed by hbl/wide_bus
		 *                   alone already being the correct hsync_start_x
		 *                   for the existing non-DSC eDP path below.
		 *   extra_width   = DSC DTO active-width/back-porch correction
		 *                   (edp_dsc_configure(), HLOS's dsc_extra_disp_
		 *                   width) - added to width AND back_porch
		 *                   independently, each growing the line by it.
		 *   hsync_start_x = back_porch + extra_width + hspw
		 *   width         = xres + extra_width  (hsync_period term only)
		 *   active_h_end  = hsync_start_x + xres - 1  (uses xres, NOT
		 *                   width - HLOS keeps these distinct)
		 *   hsync_period  = hspw + (back_porch + extra_width) + width
		 * DISPLAY_DATA_HCTL/ACTIVE_DATA_HCTL additionally offset their
		 * end field by dto_pclk_per_line (a *different* DTO quantity
		 * than extra_width - HLOS's dsc_extra_pclk_cycle_cnt vs.
		 * dsc_extra_disp_width, both from dp_panel_dsc_pclk_param_calc()
		 * but used for different registers):
		 *   active_data_hctl = (hsync_start_x+dto_pclk_per_line)<<16
		 *                      | hsync_start_x
		 * For DP/eDP, DISPLAY_HCTL==ACTIVE_HCTL and DISPLAY_DATA_HCTL==
		 * ACTIVE_DATA_HCTL (sde_hw_intf.c's `if (dp_intf || hdmi_intf)`
		 * branch collapses them), so both register pairs get the same
		 * value written.
		 */
		const struct edp_dsc_decision *dsc = edp_get_dsc_decision();
		uint32_t wide_bus = 2;
		/*
		 * xres (and h_total/hsync_period/active_h_end derived from it below)
		 * uses the panel's UNCOMPRESSED active width here, matching HLOS's
		 * sde_hw_intf_setup_timing_engine() (INTF_ACTIVE_HCTL/DISPLAY_HCTL and
		 * the hsync_period/h_total built from them always use p->xres, the
		 * uncompressed width - only active_data_hctl below carries the
		 * DSC-compressed window, via hsync_start_x/dto_pclk_per_line, neither
		 * of which depends on xres). Programming this INTF timing with the
		 * compressed width instead (as before this fix) leaves the panel blank.
		 */
		uint32_t xres = m->ha / wide_bus;
		uint32_t h_pw = m->hspw / wide_bus;
		uint32_t back_porch = m->hbl / wide_bus - h_pw;
		uint32_t extra_width = dsc->extra_width;

		uint32_t hsync_start_x = back_porch + extra_width + h_pw;
		uint32_t width = xres + extra_width;
		uint32_t hsync_period = h_pw + (back_porch + extra_width) + width;
		uint32_t active_h_end = hsync_start_x + xres - 1;

		h_total = hsync_period;
		v_start = m->vbl;

		/*
		 * DP vertical-timing shift (sde_hw_intf_setup_timing_engine()):
		 * display_v_start (the actual DISPLAY_V_START_F0 value, not a
		 * separate copy) is shifted forward by hsync_start_x;
		 * DISPLAY_V_END needs no shift (h_front_porch folds to 0 for
		 * DP/eDP). ACTIVE_V_START/END were missing entirely - see the
		 * non-DSC eDP branch below for the full derivation; same
		 * formulas apply here with this branch's (extra_width-
		 * inclusive) hsync_start_x.
		 */
		uint32_t disp_v_start = v_start * h_total + hsync_start_x;
		uint32_t disp_v_end   = (uint32_t)(((uint64_t)v_total * (uint64_t)h_total) - 1ULL);

		write32(&mdp_edp_intf->intf_mux, 0xF0000);
		write32(&mdp_edp_intf->intf_hsync_ctl, (hsync_period << 16) | h_pw);
		write32(&mdp_edp_intf->intf_vysnc_period_f0, v_total * h_total);
		write32(&mdp_edp_intf->intf_vysnc_pulse_width_f0, v_pw * h_total);
		write32(&mdp_edp_intf->intf_disp_v_start_f0,   disp_v_start);
		write32(&mdp_edp_intf->intf_disp_v_end_f0,     disp_v_end);
		write32(&mdp_edp_intf->intf_active_v_start_f0, disp_v_start);
		write32(&mdp_edp_intf->intf_active_v_end_f0,   disp_v_end + hsync_start_x);

		uint32_t active_hctl = (active_h_end << 16) | hsync_start_x;
		uint32_t active_data_hctl =
			((hsync_start_x + dsc->dto_pclk_per_line) << 16) | hsync_start_x;

		write32(&mdp_edp_intf->intf_disp_hctl,        active_hctl);
		write32(&mdp_edp_intf->intf_active_hctl,      active_hctl);
		write32(&mdp_edp_intf->display_data_hctl,     active_data_hctl);
		write32(&mdp_edp_intf->intf_active_data_hctl, active_data_hctl);
		write32(&mdp_edp_intf->polarity_ctl, edp_polarity_ctl(m));
		write32(&mdp_edp_intf->intf_panel_format, 0x2100);
		write32(&mdp_edp_intf->intf_config2,
			INTF_CONFIG2_DCE_DATA_COMPRESS |
			INTF_CONFIG2_DATA_HCTL_EN |
			INTF_CONFIG2_DATABUS_WIDEN);
		write32(&mdp_edp_intf->intf_prof_fetch_start, 0);
	} else if (cfg->dsc_ratio_x1000 > 0) {
		/*
		 * DSC path: INTF sees compressed active width per interface.
		 * For 2-2-2: each INTF sees ha/dsi_count pixels.
		 * h_total = compressed(ha/dsi_count) + hbl
		 */
		u32 ha_per_intf = m->ha / cfg->dsi_count;
		active_ha  = mdss_dsc_compressed_ha(ha_per_intf, cfg->dsc_ratio_x1000);
		h_total    = active_ha + m->hbl;
		h_start    = m->hspw + (m->hbl - m->hso - m->hspw);
		h_end      = h_start + active_ha - 1;
		h_data_end = h_start + active_ha / 2 - 1;
		v_start    = v_pw + (m->vbl - m->vso - v_pw);

		write32(&intf->intf_mux, 0xF0000);
		write32(&intf->intf_hsync_ctl, (h_total << 16) | m->hspw);
		/* UEFI HAL_MDP_Interface_TimingGen_Config(): one h_total per line. */
		u32 vsync_period = v_total * h_total;
		/* Retain the timing used by existing D-PHY clock configurations. */
		if (!cfg->cphy_mode)
			vsync_period *= cfg->dsi_count * 2;
		write32(&intf->intf_vysnc_period_f0, vsync_period);
		write32(&intf->intf_vysnc_pulse_width_f0, v_pw * h_total);
		write32(&intf->intf_disp_v_start_f0, v_start * h_total);
		write32(&intf->intf_disp_v_end_f0,
			(v_start + m->va - 1) * h_total + h_total - 1);
		write32(&intf->intf_active_v_start_f0, v_start * h_total);
		write32(&intf->intf_active_v_end_f0,
			(v_start + m->va - 1) * h_total + h_total - 1);
		write32(&intf->intf_disp_hctl,    (h_end << 16) | h_start);
		write32(&intf->intf_active_hctl,  (h_end << 16) | h_start);
		write32(&intf->display_data_hctl, (h_data_end << 16) | h_start);
		write32(&intf->intf_underflow_color, 0xFF);
		write32(&intf->polarity_ctl,
			(m->phsync ? 0x1 : 0x0) | (m->pvsync ? 0x2 : 0x0));
		write32(&intf->intf_panel_format, 0x2100);
		write32(&intf->intf_config, BIT(23)); /* DSI_VIDEO_STOP_MODE */
		write32(&intf->intf_config2,
			INTF_CONFIG2_DCE_DATA_COMPRESS |
			INTF_CONFIG2_DATA_HCTL_EN |
			INTF_CONFIG2_DATABUS_WIDEN);

		/* Dual DSI (2-2-2): mirror all INTF_1 timing to INTF_2 */
		if (cfg->dsi_count > 1) {
			/*
			 * INTF_2_MUX: SEL=1 (PP1) for INTF_2, SPLIT_SEL=0xF (disabled)
			 * UEFI: SEL = ePingPongId[0] - HAL_MDP_PINGPONG_0
			 * INTF_1->PP0->SEL=0->0x0F0000, INTF_2->PP1->SEL=1->0x0F0001
			 */
			write32(&mdp_intf2->intf_mux, 0x0F0001);
			write32(&mdp_intf2->intf_hsync_ctl, (h_total << 16) | m->hspw);
			write32(&mdp_intf2->intf_vysnc_period_f0, vsync_period);
			write32(&mdp_intf2->intf_vysnc_pulse_width_f0, v_pw * h_total);
			write32(&mdp_intf2->intf_disp_v_start_f0, v_start * h_total);
			write32(&mdp_intf2->intf_disp_v_end_f0,
				(v_start + m->va - 1) * h_total + h_total - 1);
			write32(&mdp_intf2->intf_active_v_start_f0, v_start * h_total);
			write32(&mdp_intf2->intf_active_v_end_f0,
				(v_start + m->va - 1) * h_total + h_total - 1);
			write32(&mdp_intf2->intf_disp_hctl,    (h_end << 16) | h_start);
			write32(&mdp_intf2->intf_active_hctl,  (h_end << 16) | h_start);
			write32(&mdp_intf2->display_data_hctl, (h_data_end << 16) | h_start);
			write32(&mdp_intf2->intf_underflow_color, 0xFF);
			write32(&mdp_intf2->polarity_ctl,
				(m->phsync ? 0x1 : 0x0) | (m->pvsync ? 0x2 : 0x0));
			write32(&mdp_intf2->intf_panel_format, 0x2100);
			write32(&mdp_intf2->intf_config, BIT(23));
			write32(&mdp_intf2->intf_config2,
				INTF_CONFIG2_DCE_DATA_COMPRESS |
				INTF_CONFIG2_DATA_HCTL_EN |
				INTF_CONFIG2_DATABUS_WIDEN);
		}
	} else {
		/*
		 * eDP path: no DSC, wide_bus=2 divides h_total.
		 *
		 * Per HLOS's sde_hw_intf_setup_timing_engine(): for dp_intf,
		 * display_v_start (and therefore DISPLAY_V_START_F0 itself,
		 * not just a separate ACTIVE_V_START copy) is shifted forward
		 * by `hsync_pulse_width + h_back_porch`, which - using the
		 * same DP/eDP front-porch-folded-into-back-porch identity
		 * already relied on below (h_start == hsync_start_x) - is
		 * just `+ h_start`. DISPLAY_V_END needs no corresponding
		 * shift (h_front_porch folds to 0 for DP/eDP, so the `-=
		 * h_front_porch` term vanishes). ACTIVE_HCTL/ACTIVE_V_START/
		 * ACTIVE_V_END were missing entirely - for DP/eDP, ACTIVE_
		 * HCTL and DISPLAY_HCTL are the same value (sde_hw_intf.c's
		 * `if (dp_intf || hdmi_intf) display_hctl = active_hctl;`),
		 * and ACTIVE_DATA_HCTL stays 0 when compression isn't
		 * active (only populated inside the `if (compression_en)`
		 * branch there).
		 */
		uint32_t wide_bus = 2;
		uint32_t full_h_total = m->ha + m->hbl;
		h_total    = full_h_total / wide_bus;
		h_start    = m->hbl / wide_bus; /* == hsync_start_x (DP/eDP fold) */
		uint32_t h_pw = m->hspw / wide_bus;
		h_end      = h_total - 1;
		v_start    = m->vbl;

		uint32_t disp_v_start = v_start * h_total + h_start;
		uint32_t disp_v_end   = (uint32_t)(((uint64_t)v_total * (uint64_t)h_total) - 1ULL);

		write32(&mdp_edp_intf->intf_mux, 0xF0000);
		write32(&mdp_edp_intf->intf_hsync_ctl, (h_total << 16) | h_pw);
		write32(&mdp_edp_intf->intf_vysnc_period_f0, v_total * h_total);
		write32(&mdp_edp_intf->intf_vysnc_pulse_width_f0, v_pw * h_total);
		write32(&mdp_edp_intf->intf_disp_v_start_f0,   disp_v_start);
		write32(&mdp_edp_intf->intf_disp_v_end_f0,     disp_v_end);
		write32(&mdp_edp_intf->intf_active_v_start_f0, disp_v_start);
		write32(&mdp_edp_intf->intf_active_v_end_f0,   disp_v_end + h_start);
		uint32_t disp_hctl = (h_end << 16) | h_start;
		write32(&mdp_edp_intf->intf_disp_hctl,        disp_hctl);
		write32(&mdp_edp_intf->intf_active_hctl,      disp_hctl);
		write32(&mdp_edp_intf->display_data_hctl,     disp_hctl);
		write32(&mdp_edp_intf->intf_active_data_hctl, 0);
		write32(&mdp_edp_intf->polarity_ctl, edp_polarity_ctl(m));
		write32(&mdp_edp_intf->intf_panel_format, 0x2100);
		write32(&mdp_edp_intf->intf_prof_fetch_start, 0);
	}
}

/*
 * intf_fetch_start_config() - computed fetch start.
 * DSC path: VFP line offset as in ALOS programmable_fetch_config().
 * eDP path: prefill-based formula (original eDP implementation).
 */
void intf_fetch_start_config(struct edid *edid, const struct mdss_panel_config *cfg)
{
	uint32_t fetch_start = 0;

	/*
	 * eDP + DSC: intf_prof_fetch_start is already set to 0 directly in
	 * intf_tg_setup()'s eDP+DSC branch. The DSI-specific logic below
	 * (mdp_intf/mdp_intf2 pointers, hardcoded 3504x2190 mode sanity
	 * check, cfg->prefetch_lines/command_mode) doesn't apply to eDP.
	 */
	if (cfg->dsc_ratio_x1000 > 0 && cfg->intf_num == 5)
		return;

	if (cfg->dsc_ratio_x1000 > 0) {
		const struct edid_mode *m = &edid->mode;
		struct mdp_intf_regs *intf = cfg->dsi_controller ? mdp_intf2 : mdp_intf;
		u32 fetch_lines = cfg->prefetch_lines;

		/* Fetch must start inside VFP, after the current active frame. */
		if (!fetch_lines || cfg->command_mode || fetch_lines > m->vso)
			return;

		u32 h_total = mdss_dsc_compressed_ha(m->ha / cfg->dsi_count,
						    cfg->dsc_ratio_x1000) + m->hbl;
		u32 v_total = m->va + m->vbl;

		fetch_start = (v_total - fetch_lines) * h_total + 1;
		write32(&intf->intf_prof_fetch_start, fetch_start);
		setbits32(&intf->intf_config, PROG_FETCH_START_EN);
		if (cfg->dsi_count > 1) {
			write32(&mdp_intf2->intf_prof_fetch_start, fetch_start);
			setbits32(&mdp_intf2->intf_config, PROG_FETCH_START_EN);
		}
		return;
	}

	/* eDP path: prefill-based formula */
	uint32_t wide_bus = 2;
	uint32_t v_total  = edid->mode.va + edid->mode.vbl;
	uint32_t vfp_start = edid->mode.va + edid->mode.vbl - edid->mode.vso;
	uint32_t prefetch_avail = v_total - vfp_start;
	uint32_t fetch_enable = PROG_FETCH_START_EN;
	if (((edid->mode.ha + edid->mode.hbl) % wide_bus) != 0)
		return;
	uint32_t h_total = (edid->mode.ha + edid->mode.hbl) / wide_bus;

	if (prefetch_avail >= MDSS_MDP_MAX_PREFILL_FETCH) {
		fetch_start = 0;
		fetch_enable = 0;
	} else {
		uint32_t prefetch_needed = MDSS_MDP_MAX_PREFILL_FETCH;
		fetch_start = (v_total - prefetch_needed) * h_total + h_total + 1;
		fetch_enable = PROG_FETCH_START_EN;
	}

	write32(&mdp_edp_intf->intf_prof_fetch_start, fetch_start);
	write32(&mdp_edp_intf->intf_config, fetch_enable);
}

void merge_3d_active(struct edid *edid, const struct mdss_panel_config *cfg)
{
	bool dual = (cfg->pipe_count > 1);

	if (dual)
		write32(&mdp_ctl_0->merge_3d_flush, 0x1);

	/*
	 * MDSS_INTF_FLUSH includes all active interfaces:
	 *   2-2-1/eDP: BIT(intf_num)
	 *   2-2-2:     BIT(intf_num) | BIT(intf_num+1)
	 */
	write32(&mdp_ctl_0->ctl_intf_flush, MDSS_INTF_FLUSH(cfg));
	write32(&mdp_ctl_0->periph_flush,   MDSS_INTF_FLUSH(cfg));

	u32 flush_mask = FLUSH_INTF | FLUSH_PERIPH | FLUSH_CTL | FLUSH_LM0 | FLUSH_VIG0;

	if (dual) {
		flush_mask |= FLUSH_LM1 | FLUSH_VIG1;
		if (cfg->dsc_ratio_x1000 == 0)
			flush_mask |= FLUSH_MERGE_3D;
	}

	if (mdp_ctl_0->dsc_active)
		flush_mask |= FLUSH_DSC;

	write32(&mdp_ctl_0->ctl_flush, flush_mask);
}
