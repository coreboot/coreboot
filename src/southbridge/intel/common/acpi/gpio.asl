/* SPDX-License-Identifier: GPL-2.0-only */

#define ICH10_COMPATIBLE (CONFIG_SOUTHBRIDGE_INTEL_COMMON_NUM_GPIOS >= 64)

/*
 * Get the I/O address of the GPIO level register of a bank
 * Arg0 - GPIO Number
 * Returns: I/O address, or 0 for an invalid GPIO
 *
 * The level registers are accessed through method local operation regions,
 * which only exist while the method runs. That keeps the OS from reporting
 * a resource conflict with its own GPIO driver.
 */
Method (GLVA, 1)
{
	/* Ignore invalid GPIO offsets */
	If (Arg0 > CONFIG_SOUTHBRIDGE_INTEL_COMMON_NUM_GPIOS)
	{
		Debug = "Invalid GPIO offset"
		Return (0)
	}

	Local0 = Arg0 >> 5
	If (Local0 == 0)
	{
		Return (DEFAULT_GPIOBASE + 0x0c)	// GPIO Level
	}
	ElseIf (Local0 == 1)
	{
		Return (DEFAULT_GPIOBASE + 0x38)	// GPIO Level2
	}
#if ICH10_COMPATIBLE
	ElseIf (Local0 == 2)
	{
		Return (DEFAULT_GPIOBASE + 0x48)	// GPIO Level3
	}
#endif
	Return (0)
}

/*
 * Get GPIO level
 * Arg0 - GPIO Number
 * Returns: Level
 */
Method (GLVL, 1, Serialized)
{
	Local0 = GLVA (Arg0)
	If (Local0 == 0)
	{
		Return (0)
	}

	OperationRegion (GPLV, SystemIO, Local0, 4)
	Field (GPLV, DWordAcc, NoLock, Preserve)
	{
		LVL, 32,
	}

	Local1 = LVL >> (Arg0 & 0x1f)
	Return (Local1 & 1)
}

/*
 * Set GPIO level
 * Arg0 - GPIO Number
 * Arg1 - Level
 */
Method (SLVL, 2, Serialized)
{
	Local0 = GLVA (Arg0)
	If (Local0 == 0)
	{
		Return ()
	}

	OperationRegion (GPLV, SystemIO, Local0, 4)
	Field (GPLV, DWordAcc, NoLock, Preserve)
	{
		LVL, 32,
	}

	If (Arg1 == 0)
	{
		LVL &= ~(1 << (Arg0 & 0x1f))
	}
	Else
	{
		LVL |= 1 << (Arg0 & 0x1f)
	}
}

/*
 * Set GPIO Output Value
 * Arg0 - GPIO Number
 */
Method (STXS, 1, Serialized)
{
	SLVL(Arg0, 1)
}

/*
 * Clear GPIO Output Value
 * Arg0 - GPIO Number
 */
Method (CTXS, 1, Serialized)
{
	SLVL(Arg0, 0)
}

/*
 * Get GPIO Input Value
 * Arg0 - GPIO Number
 */
Method (GRXS, 1, Serialized)
{
	Return (GLVL(Arg0))
}

/*
 * Get GPIO Output Value
 * Arg0 - GPIO Number
 */
Method (GTXS, 1, Serialized)
{
	Return (GLVL(Arg0))
}
