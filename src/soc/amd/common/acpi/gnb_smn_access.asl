/* SPDX-License-Identifier: GPL-2.0-only */

/*
 * Include this code into the DSDT GNB ACPI device.
 *
 * The SMN index/data register pair is shared with AMD's ALIB SSDT, which
 * serializes its own accesses with the mutex \_SB.AM00. When ALIB is present
 * hold that mutex instead of SMMX, otherwise accesses from ALIB (e.g. called by the
 * graphics driver) and from here could interleave and hit the wrong SMN register.
 */
External (\_SB.AM00, MutexObj)

OperationRegion (APMR, PCI_Config, 0x00, 0x100)
Field (APMR, AnyAcc, NoLock, Preserve) {
	Offset (0xB8),
	APMA, 32,
	APMD, 32,
}

Mutex (SMMX, 0)

/* Returns 1 if the ALIB SMN mutex \_SB.AM00 exists and is a Mutex object */
Method (SMAL, 0, NotSerialized)
{
	If (CondRefOf (\_SB.AM00))
	{
		/* ObjectType 9: Mutex */
		If (ObjectType (\_SB.AM00) == 9)
		{
			Return (1)
		}
	}
	Return (0)
}

Method (SMNR, 1, Serialized)
{
	Local1 = SMAL ()
	If (Local1)
	{
		Acquire (\_SB.AM00, 0xFFFF)
	}
	Else
	{
		Acquire (SMMX, 0xFFFF)
	}

	^APMA = Arg0
	Local0 = ^APMD

	If (Local1)
	{
		Release (\_SB.AM00)
	}
	Else
	{
		Release (SMMX)
	}

	Return (Local0)
}

Method (SMNW, 2, Serialized)
{
	Local1 = SMAL ()
	If (Local1)
	{
		Acquire (\_SB.AM00, 0xFFFF)
	}
	Else
	{
		Acquire (SMMX, 0xFFFF)
	}

	^APMA = Arg0
	^APMD = Arg1

	If (Local1)
	{
		Release (\_SB.AM00)
	}
	Else
	{
		Release (SMMX)
	}
}
