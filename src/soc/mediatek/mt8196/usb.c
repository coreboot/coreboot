/* SPDX-License-Identifier: GPL-2.0-only OR MIT */

/*
 * This file is created based on MT8188 Functional Specification
 * Chapter number: 13.1,13.2
 */

#include <soc/addressmap.h>
#include <device/mmio.h>
#include <soc/usb.h>

#define CTRL_U3_PORT_SS_SUP_SPEED      (3U << 9)

/*
 * MT8196 U2 XS-PHY tuning, matching Linux phy-mtk-xsphy with the MT8196
 * DT: discth from mt8196.dtsi, host-rx-sqth and host-rx-sqd from
 * mt8196-rauru.dtsi, and the driver's default HS TX slew rate.
 */
#define U2_DISCTH		10
#define U2_SQTH			0xc
#define U2_SQD			3
#define U2_HSTX_SRCTRL		3

void mtk_usb_prepare(void)
{
	/* SW sets this register to change USB3.2 speed to Gen1-5Gbps */
	struct ssusb_ippc_regs *ippc_regs = (void *)(SSUSB_IPPC_BASE);

	clrsetbits32(&ippc_regs->u3_ctrl_p[0], CTRL_U3_PORT_SS_SUP_SPEED, 0);
}

void mtk_usb_adjust_phy_shift(void)
{
	struct ssusb_sif_port *phy = (void *)SSUSB_SIF_BASE;
	struct sif_u2_phy_com *u2phy = &phy->u2phy;

	/* Enable the internal bias resistor */
	setbits32(&u2phy->usbphyacr0, PA0_RG_U2_INTR_EN);

	/* Host RX squelch deglitch and HS TX slew rate */
	clrsetbits32(&u2phy->usbphyacr5,
		     PA5_RG_U2_SQD | PA5_RG_U2_HSTX_SRCTRL,
		     PA5_RG_U2_SQD_VAL(U2_SQD) |
		     PA5_RG_U2_HSTX_SRCTRL_VAL(U2_HSTX_SRCTRL));

	/* HS disconnect threshold and host RX squelch threshold */
	clrsetbits32(&u2phy->usbphyacr6,
		     PA6_RG_U2_DISCTH | PA6_RG_U2_SQTH,
		     PA6_RG_U2_DISCTH_VAL(U2_DISCTH) |
		     PA6_RG_U2_SQTH_VAL(U2_SQTH));
}
