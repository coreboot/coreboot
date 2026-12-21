/* SPDX-License-Identifier: GPL-2.0-only */

/* The _PTS method (Prepare To Sleep) is called before the OS is
 * entering a sleep state. The sleep state number is passed in Arg0
 */

Method(_PTS,1)
{
	\_SB.PCI0.CTXS (35) // Disable WLAN
	\_SB.PCI0.CTXS (38) // Disable WWAN

	If (S33G) {
		\_SB.PCI0.CTXS (43) // Enable HSPA
	} Else {
		\_SB.PCI0.STXS (43) // Disable HSPA
	}

	If (Arg0 == 3) {
		// NVS has a flag to determine USB policy in S3
		If (S3U0) {
			\_SB.PCI0.STXS (47) // Enable USB0
		} Else {
			\_SB.PCI0.CTXS (47) // Disable USB0
		}

		// NVS has a flag to determine USB policy in S3
		If (S3U1) {
			\_SB.PCI0.STXS (56) // Enable USB1
		} Else {
			\_SB.PCI0.CTXS (56) // Disable USB1
		}
	}
	If (Arg0 == 5) {
		// NVS has a flag to determine USB policy in S5
		If (S5U0) {
			\_SB.PCI0.STXS (47) // Enable USB0
		} Else {
			\_SB.PCI0.CTXS (47) // Disable USB0
		}

		// NVS has a flag to determine USB policy in S5
		If (S5U1) {
			\_SB.PCI0.STXS (56) // Enable USB1
		} Else {
			\_SB.PCI0.CTXS (56) // Disable USB1
		}
	}
}

/* The _WAK method is called on system wakeup */

Method(_WAK,1)
{
	/* Update in case state changed while asleep */
	\PWRS = \_SB.PCI0.LPCB.EC0.ACEX

	/* Enable OS control of fan */
	\_SB.PCI0.LPCB.EC0.FCOS = 1

	Return(Package(){0,0})
}
