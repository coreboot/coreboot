/* SPDX-License-Identifier: GPL-2.0-only */

/*
 * eDP-side DSC orchestration: slice geometry, encoder configuration, and
 * PPS delivery over the eDP main link.
 *
 * Unlike MIPI DSI (which carries the PPS as a DSI long-write command, see
 * dsi.c), DisplayPort/eDP carries the PPS as a Secondary Data Packet (SDP)
 * that the DP controller hardware transmits periodically once programmed
 * and flushed. The RC-parameter maths and PPS byte layout are shared with
 * DSI via mdss_dsc_calc()/mdss_dsc_build_pps(); only the delivery
 * mechanism in this file differs.
 *
 * PPS SDP word/parity packing and the fixed SDP header + COMPRESSION_MODE_
 * CTRL register sequence are ported from the HLOS DP driver:
 *   dp_panel_dsc_prepare_pps_packet() / dp_header_get_parity()  (dp_panel.c)
 *   dp_catalog_panel_dsc_cfg()                                  (dp_catalog.c)
 * eol_byte_num, bytes_per_pkt and the DTO (Dynamic Table Output) pixel/
 * byte-clock reconciliation (dsc_dto/dsc_dto_count, extra_width) are
 * ported from dp_panel_dsc_pclk_param_calc(), dp_panel_get_dto_params()
 * and dp_tu_dsc_get_num_extra_pclk() (dp_panel.c / dp_panel_tu.c).
 * HLOS treats DTO as mandatory whenever DSC is enabled (dp_panel_config_
 * dsc() sets dto_en=true unconditionally, not gated on MST) - it is not
 * an optional refinement, so it's implemented here rather than left
 * disabled.
 */

#include <commonlib/helpers.h>
#include <console/console.h>
#include <device/mmio.h>
#include <soc/display/dsc.h>
#include <soc/display/edp_dsc.h>
#include <soc/display/edp_reg.h>
#include <soc/display/mdss_dsc_calc.h>
#include <soc/display/mdssreg.h>
#include <soc/display/panel_ops.h>
#include <string.h>
#include <types.h>

/* Fixed DP-spec SDP header for a PPS packet (type 0x10), not panel-specific */
#define DP_PPS_SDP_HB_0_3 0x7F1000
#define DP_PPS_SDP_PB_0_3 0xA22300

/*
 * DTO n/d ratio for the pixel-clock/byte-clock reconciliation needed
 * whenever DSC is active, ported from dp_panel_get_dto_params()
 * (dp_panel.c). HLOS's lookup table there has rows for several target
 * bpp values, but DP always targets exactly EDP_DSC_TGT_BPP (8, see
 * edp_link_train.c) and both 8bpc (src_bpp=24) and 10bpc (src_bpp=30)
 * rows for tgt_bpp=8 resolve to the same {num=1, denom=3} - so this is a
 * fixed ratio here rather than a real table lookup. pclk_factor (DP's
 * widebus/4ppc multiplier, which would double `num` at pclk_factor==4)
 * is always 2 for this driver (eDP's "Databus Widen, 2 Pixel/clk" is
 * unconditional, no 4ppc hardware path), so no doubling ever applies.
 */
#define EDP_DSC_DTO_NUM 1
#define EDP_DSC_DTO_DEN 3

/* Compressed bytes carried per DTO pixel-clock cycle */
#define EDP_DSC_BYTES_PER_PCLK 6

/* MMSS_DP_DSC_DTO register fields */
#define EDP_DSC_DTO_EN        BIT(0)
#define EDP_DSC_DTO_CTRL_BIT3 BIT(3) /* unnamed in HLOS, set together with EN */
#define EDP_DSC_DTO_NUM_SHIFT 8
#define EDP_DSC_DTO_DEN_SHIFT 16

/* Candidate slice heights: the first one that divides the picture height wins */
#define EDP_DSC_SLICE_HEIGHT_LARGE    108
#define EDP_DSC_SLICE_HEIGHT_MEDIUM   16
#define EDP_DSC_SLICE_HEIGHT_SMALL    12
#define EDP_DSC_SLICE_HEIGHT_FALLBACK 15

uint32_t edp_dsc_num_slices(uint32_t hactive, uint32_t max_slice_width)
{
	if (!max_slice_width)
		return 1;
	return (hactive + max_slice_width - 1) / max_slice_width;
}

uint32_t edp_dsc_resolve_num_slices(uint32_t hactive, uint32_t max_slice_width,
				     uint32_t num_encoders)
{
	uint32_t num_slices = edp_dsc_num_slices(hactive, max_slice_width);

	/*
	 * Keep slices evenly divisible across encoders (mdss_dsc_calc()'s
	 * num_ss "soft slice" model requires this). The sink's max slice
	 * width alone can land on a slice count below num_encoders (e.g. a
	 * sink that doesn't restrict slice width at all reports
	 * max_slice_width == hactive, giving 1 slice here even though 2
	 * DSC encoders are active) - this must be resolved identically
	 * everywhere a slice count feeds into the link's data pacing
	 * (TU calculation in edp_panel_tu.c as well as the encoder/PPS
	 * configuration below), or the two will disagree on how the
	 * compressed stream is chunked and the sink will fail to lock.
	 */
	if (num_encoders > 1) {
		uint32_t remainder = num_slices % num_encoders;

		if (remainder)
			num_slices += num_encoders - remainder;
	}

	return num_slices;
}

/*
 * DP spec header ECC (Hamming-like (8,4) code), ported verbatim from HLOS
 * dp_ecc_get_g0_value()/dp_ecc_get_g1_value()/dp_header_get_parity()
 * (msm/dp/dp_catalog.h).
 */
static uint8_t dp_ecc_get_g0_value(uint8_t data)
{
	uint8_t c[4], g[4], ret = 0;

	for (int i = 0; i < 4; i++)
		c[i] = (data >> i) & 0x01;

	g[0] = c[3];
	g[1] = c[0] ^ c[3];
	g[2] = c[1];
	g[3] = c[2];

	for (int i = 0; i < 4; i++)
		ret = ((g[i] & 0x01) << i) | ret;

	return ret;
}

static uint8_t dp_ecc_get_g1_value(uint8_t data)
{
	uint8_t c[4], g[4], ret = 0;

	for (int i = 0; i < 4; i++)
		c[i] = (data >> i) & 0x01;

	g[0] = c[0] ^ c[3];
	g[1] = c[0] ^ c[1] ^ c[3];
	g[2] = c[1] ^ c[2];
	g[3] = c[2] ^ c[3];

	for (int i = 0; i < 4; i++)
		ret = ((g[i] & 0x01) << i) | ret;

	return ret;
}

static uint8_t dp_header_get_parity(uint32_t data)
{
	uint8_t x0 = 0, x1 = 0, ci;
	uint8_t num_nibbles = (data > 0xFF) ? 8 : 2;

	for (int i = 0; i < num_nibbles; i++) {
		uint8_t nibble = (data >> (i * 4)) & 0xf;

		ci = nibble ^ x1;
		x1 = x0 ^ dp_ecc_get_g1_value(ci);
		x0 = dp_ecc_get_g0_value(ci);
	}

	return x1 | (x0 << 4);
}

/*
 * Pack the 128-byte PPS into 22 little-endian 32-bit words (the first 88
 * bytes - everything beyond is zero for the DSC 1.1 RGB444 profiles this
 * driver supports) and compute one parity byte per word, then pack those
 * 22 parity bytes into 7 32-bit words. Ported from
 * dp_panel_dsc_prepare_pps_packet() (msm/dp/dp_panel.c).
 */
static void edp_dsc_pack_pps(const uint8_t *pps, uint32_t pps_word[EDP_PPS_NUM_WORDS],
			     uint32_t parity_word[EDP_PPS_NUM_PARITY_WORDS])
{
	uint8_t parity[EDP_PPS_NUM_WORDS];

	for (int i = 0; i < EDP_PPS_NUM_WORDS; i++) {
		int b = i * 4;

		pps_word[i] = pps[b] | (pps[b + 1] << 8) | (pps[b + 2] << 16) |
			      (pps[b + 3] << 24);
		parity[i] = dp_header_get_parity(pps_word[i]);
	}

	memset(parity_word, 0, EDP_PPS_NUM_PARITY_WORDS * sizeof(uint32_t));
	for (int i = 0; i < EDP_PPS_NUM_WORDS; i++)
		parity_word[i / 4] |= (uint32_t)parity[i] << ((i % 4) * 8);
}

/* Write the PPS SDP shadow registers and trigger the flush that commits
 * them, so hardware starts periodically transmitting the PPS SDP. */
static void edp_dsc_send_pps(const uint8_t *pps)
{
	uint32_t pps_word[EDP_PPS_NUM_WORDS], parity_word[EDP_PPS_NUM_PARITY_WORDS];

	edp_dsc_pack_pps(pps, pps_word, parity_word);

	write32(&edp_lclk->pps_hb_0_3, DP_PPS_SDP_HB_0_3);
	write32(&edp_lclk->pps_pb_0_3, DP_PPS_SDP_PB_0_3);

	uint32_t *pb = &edp_lclk->pps_pb_4_7;
	for (int i = 0; i < EDP_PPS_NUM_PARITY_WORDS; i++)
		write32(&pb[i], parity_word[i]);

	for (int i = 0; i < EDP_PPS_NUM_WORDS; i++)
		write32(&edp_lclk->pps_pps_word[i], pps_word[i]);

	write32(&edp_lclk->pps_flush, EDP_PPS_FLUSH);
}

/* slice_per_pkt register field: (slices_per_packet - 1), remapped through
 * the HW's non-linear encoding (0->0x0, 1->0x1, 3->0x3, 7->0x2). Only 0
 * and 1 are reachable with the small (1-2) slice counts eDP uses here. */
static uint8_t edp_dsc_slice_per_pkt_reg(uint32_t num_slices)
{
	switch (num_slices - 1) {
	case 0:
		return 0x0;
	case 1:
		return 0x1;
	case 3:
		return 0x3;
	case 7:
		return 0x2;
	default:
		return 0x0;
	}
}

/*
 * Program COMPRESSION_MODE_CTRL (dsc_en + packet-framing fields), ported
 * from dp_catalog_panel_dsc_cfg()'s second half (msm/dp/dp_catalog.c).
 *
 * eol_byte_num is the number of padding bytes needed to round the
 * per-line compressed byte count up to a multiple of 3 (ported from
 * dp_panel_dsc_pclk_param_calc(): temp1 = dsc_byte_count*slice_per_intf
 * rounded up to a multiple of 3; eol_byte_num = temp1 - unrounded. Note
 * this is the *complement* to the next multiple of 3, not the remainder
 * itself.
 */
static void edp_dsc_config_compression_ctrl(uint32_t chunk_size, uint32_t num_slices)
{
	uint32_t bytes_per_pkt = chunk_size;
	uint32_t remainder = (chunk_size * num_slices) % 3;
	uint32_t eol_byte_num = remainder ? (3 - remainder) : 0;
	uint32_t be_in_lane = 10; /* SST (non-MST); HLOS only varies this for MST */
	uint32_t reg = BIT(0);

	reg |= eol_byte_num << 3;
	reg |= edp_dsc_slice_per_pkt_reg(num_slices) << 5;
	reg |= be_in_lane << 10;
	reg |= bytes_per_pkt << 16;

	write32(&edp_lclk->compression_mode_ctrl, reg);
}

/*
 * Extra pclk cycles needed to realign the compressed byte stream with the
 * pixel clock, ported verbatim from dp_tu_dsc_get_num_extra_pclk()
 * (msm/dp/dp_panel_tu.c), specialized to the fixed EDP_DSC_DTO_NUM/DEN
 * ratio above. `pclk_per_line` is the pre-decrement DTO count (see
 * edp_dsc_config_dto() below).
 */
static uint32_t edp_dsc_extra_pclk(uint32_t pic_width, uint32_t pclk_per_line)
{
	int line_width = pic_width / 2; /* wide_bus = 2 pixels/clk, always on here */
	int last_few_pclk = line_width % EDP_DSC_DTO_DEN;
	int last_few_ack_required = (int)pclk_per_line -
				    EDP_DSC_DTO_NUM * (line_width / EDP_DSC_DTO_DEN);
	int remainder = EDP_DSC_DTO_NUM;
	int accum_ack = 0;
	int last_few_pclk_required = 0;

	while (accum_ack < last_few_ack_required) {
		int start;

		last_few_pclk_required++;
		start = (remainder >= EDP_DSC_DTO_NUM) ? remainder : remainder + EDP_DSC_DTO_DEN;
		remainder = start - EDP_DSC_DTO_NUM;
		if (remainder < EDP_DSC_DTO_NUM)
			accum_ack++;
	}

	return (last_few_pclk < last_few_pclk_required) ?
	       (uint32_t)(last_few_pclk_required - last_few_pclk) : 0;
}

/*
 * Compute and program the DTO registers (edp_p0clk->dsc_dto/dsc_dto_count,
 * the MMSS_DP_DSC_DTO/DTO_COUNT equivalent scaffolded but previously
 * unwired in edp_p0clk_regs), and expose dto_pclk_per_line/extra_width via
 * edp_set_dsc_dto() for intf_tg_setup() to fold into the compressed-domain
 * INTF timing.
 *
 * pclk_per_line here follows dp_panel_dsc_pclk_param_calc(): ceil(slice_
 * per_intf/6 * dsc_byte_count), where dsc_byte_count == chunk_size (see
 * the algebraic equivalence noted where this is called from). HLOS computes
 * extra_width using the pre-decrement value, then stores pclk_per_line-1
 * as the final DTO count - both steps are reproduced here.
 */
static void edp_dsc_config_dto(uint32_t pic_width, uint32_t chunk_size, uint32_t num_slices)
{
	uint32_t pclk_per_line_pre = DIV_ROUND_UP(chunk_size * num_slices,
						  EDP_DSC_BYTES_PER_PCLK);
	uint32_t dto_count = pclk_per_line_pre ? pclk_per_line_pre - 1 : 0;
	uint32_t extra_width = edp_dsc_extra_pclk(pic_width, pclk_per_line_pre);

	write32(&edp_p0clk->dsc_dto_count, dto_count);
	write32(&edp_p0clk->dsc_dto,
		EDP_DSC_DTO_EN | EDP_DSC_DTO_CTRL_BIT3 |
		(EDP_DSC_DTO_NUM << EDP_DSC_DTO_NUM_SHIFT) |
		(EDP_DSC_DTO_DEN << EDP_DSC_DTO_DEN_SHIFT));

	edp_set_dsc_dto(dto_count, extra_width);
}

void edp_dsc_configure(struct edid *edid, const struct mdss_panel_config *cfg,
		       const struct edp_dsc_decision *dsc)
{
	struct mdss_dsc_config dsc_cfg = {0};
	struct mdss_dsc_params dsc_params;
	uint8_t pps[128];
	uint32_t num_encoders = cfg->pipe_count;
	uint32_t num_slices = edp_dsc_resolve_num_slices(edid->mode.ha, dsc->max_slice_width,
							  num_encoders);

	dsc_cfg.dsc_version_minor = 1; /* DSC 1.1 - matches the supported profile set */
	dsc_cfg.scr = 0;
	dsc_cfg.bpc = dsc->bpc;
	dsc_cfg.bpp = dsc->bpp;
	dsc_cfg.block_pred = dsc->block_pred_en; /* DPCD-conditional per HLOS
						   * (dp_panel_decode_dsc_dpcd()) - not
						   * assumed on just because the sink is
						   * DSC-capable. */
	dsc_cfg.multiplex_mode = (num_encoders > 1) ? 1 : 0; /* merge to the single eDP INTF */
	dsc_cfg.slice_width = edid->mode.ha / num_slices;
	/*
	 * Slice height: ported from dp_panel_dsc_prepare_basic_params()
	 * (dp_panel.c) - DP has no DPCD/DT slice-height input (DPCD only
	 * caps slice *width*), it's purely this divisibility heuristic on
	 * picture height.
	 */
	if (edid->mode.va % EDP_DSC_SLICE_HEIGHT_LARGE == 0)
		dsc_cfg.slice_height = EDP_DSC_SLICE_HEIGHT_LARGE;
	else if (edid->mode.va % EDP_DSC_SLICE_HEIGHT_MEDIUM == 0)
		dsc_cfg.slice_height = EDP_DSC_SLICE_HEIGHT_MEDIUM;
	else if (edid->mode.va % EDP_DSC_SLICE_HEIGHT_SMALL == 0)
		dsc_cfg.slice_height = EDP_DSC_SLICE_HEIGHT_SMALL;
	else
		dsc_cfg.slice_height = EDP_DSC_SLICE_HEIGHT_FALLBACK;
	dsc_cfg.slices_per_pkt = num_slices;
	dsc_cfg.num_interfaces = 1; /* single eDP interface (INTF_5) */
	dsc_cfg.num_encoders = num_encoders;

	if (mdss_dsc_calc(&dsc_cfg, &edid->mode, &dsc_params) != CB_SUCCESS) {
		printk(BIOS_ERR, "eDP DSC: RC parameter calc failed for bpc=%u bpp=%u\n",
		       dsc->bpc, dsc->bpp);
		return;
	}

	mdss_dsc_config(&dsc_params);

	mdss_dsc_build_pps(&dsc_cfg, &edid->mode, &dsc_params, pps);
	edp_dsc_send_pps(pps);

	uint32_t chunk_size = dsc_params.dsc_misc_size & 0xFFFF;

	edp_dsc_config_compression_ctrl(chunk_size, num_slices);
	/*
	 * dsc_byte_count (HLOS's dp_panel_dsc_pclk_param_calc()) and our
	 * chunk_size are the same quantity: both equal
	 * ceil(slice_width * tgt_bpp / 8), algebraically reduced from HLOS's
	 * comp_ratio-based formula using tgt_bpp==EDP_DSC_TGT_BPP (fixed).
	 */
	edp_dsc_config_dto(edid->mode.ha, chunk_size, num_slices);

	printk(BIOS_INFO,
	       "eDP DSC configured: bpc=%u bpp=%u slices=%u slice_width=%u encoders=%u\n",
	       dsc->bpc, dsc->bpp, num_slices, dsc_cfg.slice_width, num_encoders);
}
