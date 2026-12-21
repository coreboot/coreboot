/* SPDX-License-Identifier: GPL-2.0-only */

Scope (\_SB)
{
	Device(DOCK)
	{
		Name(_HID, "ACPI0003")
		Name(_UID, 0x00)
		Name(_PCL, Package() { \_SB } )

		Method(_DCK, 1, NotSerialized)
		{
			if (Arg0) {
			   /* connect dock */
			   \_SB.PCI0.STXS (28)
			   \_SB.PCI0.LPCB.EC.DKR1 = 1
			   \_SB.PCI0.LPCB.EC.DKR2 = 1
			   \_SB.PCI0.LPCB.EC.DKR3 = 1
			} else {
			   /* disconnect dock */
			   \_SB.PCI0.CTXS (28)
			   \_SB.PCI0.LPCB.EC.DKR1 = 0
			   \_SB.PCI0.LPCB.EC.DKR2 = 0
			   \_SB.PCI0.LPCB.EC.DKR3 = 0
			}
			Local0 = Arg0 ^ \_SB.PCI0.LPCB.EC.DKR1
			Return (Local0)
		}

		Method(_STA, 0, NotSerialized)
		{
			Return (\_SB.PCI0.LPCB.EC.DKR1)
		}
	}
}

Scope(\_SB.PCI0.LPCB.EC)
{
	/* Fn-F9, not a dock event */
	Method(_Q18, 0, NotSerialized)
	{
		^HKEY.RHK(0x09)
	}

	Method(_Q45, 0, NotSerialized)
	{
		Notify(\_SB.DOCK, 3)
	}

	Method(_Q50, 0, NotSerialized)
	{
		Notify(\_SB.DOCK, 3)
	}

	Method(_Q58, 0, NotSerialized)
	{
		Notify(\_SB.DOCK, 0)
	}

	Method(_Q37, 0, NotSerialized)
	{
		Notify(\_SB.DOCK, 0)
	}
}
