/* SPDX-License-Identifier: GPL-2.0-only */

#include <northbridge/intel/haswell/haswell.h>
#include <southbridge/intel/lynxpoint/pch.h>

void mainboard_config_rcba(void)
{
	/* Device interrupt pin register (Wilson Canyon) */
	RCBA32(D31IP) = (INTC << D31IP_TTIP) | (NOINT << D31IP_SIP2) | (INTB << D31IP_SMIP) |
			(INTA << D31IP_SIP);
	RCBA32(D30IP) = (NOINT << D30IP_PIP);
	RCBA32(D29IP) = (INTA << D29IP_E1P);
	RCBA32(D28IP) = (NOINT << D28IP_P1IP) | (NOINT << D28IP_P2IP) | (NOINT << D28IP_P3IP) |
			(NOINT << D28IP_P4IP);
	RCBA32(D27IP) = (INTA << D27IP_ZIP);
	RCBA32(D26IP) = (INTA << D26IP_E2P);
	RCBA32(D25IP) = (NOINT << D25IP_LIP);
	RCBA32(D22IP) = (NOINT << D22IP_MEI1IP);
	RCBA32(D20IP) = (INTA << D20IP_XHCI);

	/* Device interrupt route registers */
	RCBA16(D31IR) = DIR_ROUTE(PIRQF, PIRQG, PIRQH, PIRQA);
	RCBA16(D29IR) = DIR_ROUTE(PIRQD, PIRQE, PIRQF, PIRQG);
	RCBA16(D28IR) = DIR_ROUTE(PIRQA, PIRQB, PIRQC, PIRQD);
	RCBA16(D27IR) = DIR_ROUTE(PIRQG, PIRQH, PIRQA, PIRQB);
	RCBA16(D26IR) = DIR_ROUTE(PIRQE, PIRQF, PIRQG, PIRQH);
	RCBA16(D25IR) = DIR_ROUTE(PIRQA, PIRQB, PIRQC, PIRQD);
	RCBA16(D22IR) = DIR_ROUTE(PIRQA, PIRQB, PIRQC, PIRQD);
	RCBA16(D20IR) = DIR_ROUTE(PIRQC, PIRQD, PIRQE, PIRQF);
}

const struct usb2_port_config mainboard_usb2_ports[MAX_USB2_PORTS] = {
	/* Length, Enable, OCn#, Location */
	{0x0040, 1, USB_OC_PIN_SKIP, USB_PORT_BACK_PANEL }, /* Port 0: Back USB3 */
	{0x0040, 1, USB_OC_PIN_SKIP, USB_PORT_BACK_PANEL }, /* Port 1: Back USB3 */
	{0x0040, 1, USB_OC_PIN_SKIP, USB_PORT_BACK_PANEL }, /* Port 2: Back USB2 */
	{0x0040, 1, USB_OC_PIN_SKIP, USB_PORT_BACK_PANEL }, /* Port 3: Back USB2 */
	{0x0040, 1, USB_OC_PIN_SKIP, USB_PORT_FRONT_PANEL}, /* Port 4: Internal header */
	{0x0040, 1, USB_OC_PIN_SKIP, USB_PORT_FRONT_PANEL}, /* Port 5: Internal header */
	{0x0040, 1, USB_OC_PIN_SKIP, USB_PORT_MINI_PCIE  }, /* Port 6: mPCIE */
	{0x0040, 0, USB_OC_PIN_SKIP, USB_PORT_SKIP       }, /* Port 7: Disabled */
};

const struct usb3_port_config mainboard_usb3_ports[MAX_USB3_PORTS] = {
	/* Enable, OCn# */
	{1, USB_OC_PIN_SKIP}, /* Port 0: Back panel USB3 */
	{1, USB_OC_PIN_SKIP}, /* Port 1: Back panel USB3 */
	{0, USB_OC_PIN_SKIP},
	{0, USB_OC_PIN_SKIP},
};
