/* SPDX-License-Identifier: GPL-2.0-only */

#ifndef _SOC_QUALCOMM_X1P42100_EDP_DSC_H_
#define _SOC_QUALCOMM_X1P42100_EDP_DSC_H_

#include <edid.h>
#include <types.h>
#include <soc/display/edp_link_train.h>
#include <soc/display/mdssreg.h>

/*
 * Number of DSC slices needed to cover `hactive` pixels given the sink's
 * max_slice_width capability (0 = sink didn't report one, use 1 slice).
 * Shared between the TU calculation (edp_panel_tu.c) and the encoder/PPS
 * configuration below so both agree on slice count.
 */
uint32_t edp_dsc_num_slices(uint32_t hactive, uint32_t max_slice_width);

/*
 * Final slice count after rounding edp_dsc_num_slices() up to be evenly
 * divisible by num_encoders (1 or 2). Callers that need the slice count
 * the DSC hardware will actually use - not just the sink's slice-width
 * cap in isolation - must use this, not edp_dsc_num_slices() directly:
 * a sink that doesn't restrict slice width (max_slice_width == hactive)
 * yields 1 slice from edp_dsc_num_slices() alone even when 2 DSC
 * encoders are active, which would desync the TU calculation
 * (edp_panel_tu.c) from the encoder/PPS configuration below.
 */
uint32_t edp_dsc_resolve_num_slices(uint32_t hactive, uint32_t max_slice_width,
				     uint32_t num_encoders);

/*
 * Configure the DSC encoder(s), build and transmit the PPS SDP over the
 * eDP main link, and mark INTF_5 to expect compressed data.
 *
 * Must be called after mdss_layer_mixer_setup()/mdss_source_pipe_config()
 * (so cfg->pipe_count - and therefore DSC encoder count - is final) and
 * before intf_tg_setup() (so the INTF_5 DSC-compressed-width timing has
 * a programmed DSC encoder to match).
 */
void edp_dsc_configure(struct edid *edid, const struct mdss_panel_config *cfg,
		       const struct edp_dsc_decision *dsc);

#endif /* _SOC_QUALCOMM_X1P42100_EDP_DSC_H_ */
