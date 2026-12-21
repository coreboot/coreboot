/* SPDX-License-Identifier: GPL-2.0-only */

Scope (_GPE)
{
	Name (PDET, 0)
	Method (PNOT, 2, Serialized) {
		Local0 = Arg0 << Arg1
		Local1 = ~(1 << Arg1)
		PDET = Local0 | (Local1 & PDET)
		If (PDET == 0) {
			// Palm removed
			\_SB.PCI0.LPCB.EC0.HKEY.MHKQ (0x60B1)
		} Else {
			// Palm detected
			\_SB.PCI0.LPCB.EC0.HKEY.MHKQ (0x60B0)
		}
	}

	/* Palm detect sensor 1 */
	Method (_L12, 0, NotSerialized) {
		Local0 = \_SB.PCI0.GRXS (2)

		// Invert trigger
		\_SB.PCI0.SGIV (2, Local0)

		PNOT (Local0, 0)
	}

	/* Palm detect sensor 2 */
	Method (_L14, 0, NotSerialized) {
		Local0 = \_SB.PCI0.GRXS (4)

		// Invert trigger
		\_SB.PCI0.SGIV (4, Local0)

		PNOT (Local0, 1)
	}
}
