/* SPDX-License-Identifier: GPL-2.0-only */

#define ICH10_COMPATIBLE (CONFIG_SOUTHBRIDGE_INTEL_COMMON_NUM_GPIOS >= 64)

/*
 * The GPIO registers are accessed through method local operation regions,
 * which only exist while the method runs. That keeps the OS from reporting
 * a resource conflict with its own GPIO driver.
 */

/*
 * Read a bit of a GPIO register
 * Arg0 - Register offset to GPIOBASE
 * Arg1 - Bit number
 * Returns: Bit value
 */
Method (GRBT, 2, Serialized)
{
	OperationRegion (GPRG, SystemIO, DEFAULT_GPIOBASE + Arg0, 4)
	Field (GPRG, DWordAcc, NoLock, Preserve)
	{
		GREG, 32,
	}

	Return ((GREG >> Arg1) & 1)
}

/*
 * Write a bit of a GPIO register
 * Arg0 - Register offset to GPIOBASE
 * Arg1 - Bit number
 * Arg2 - Bit value
 */
Method (GWBT, 3, Serialized)
{
	OperationRegion (GPRG, SystemIO, DEFAULT_GPIOBASE + Arg0, 4)
	Field (GPRG, DWordAcc, NoLock, Preserve)
	{
		GREG, 32,
	}

	If (Arg2 == 0)
	{
		GREG &= ~(1 << Arg1)
	}
	Else
	{
		GREG |= 1 << Arg1
	}
}

/*
 * Get the offset of the GPIO level register of a bank
 * Arg0 - GPIO Number
 * Returns: Register offset to GPIOBASE, or 0 for an invalid GPIO
 */
Method (GLVO, 1)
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
		Return (0x0c)	// GPIO Level
	}
	ElseIf (Local0 == 1)
	{
		Return (0x38)	// GPIO Level2
	}
#if ICH10_COMPATIBLE
	ElseIf (Local0 == 2)
	{
		Return (0x48)	// GPIO Level3
	}
#endif
	Return (0)
}

/*
 * Get GPIO level
 * Arg0 - GPIO Number
 * Returns: Level
 */
Method (GLVL, 1)
{
	Local0 = GLVO (Arg0)
	If (Local0 == 0)
	{
		Return (0)
	}

	Return (GRBT (Local0, Arg0 & 0x1f))
}

/*
 * Set GPIO level
 * Arg0 - GPIO Number
 * Arg1 - Level
 */
Method (SLVL, 2)
{
	Local0 = GLVO (Arg0)
	If (Local0 != 0)
	{
		GWBT (Local0, Arg0 & 0x1f, Arg1)
	}
}

/*
 * Get GPIO input inversion
 * Arg0 - GPIO Number, only GPIOs 0 to 31 can be inverted
 * Returns: 1 if the input is inverted
 */
Method (GGIV, 1)
{
	If (Arg0 > 31)
	{
		Debug = "Invalid GPIO offset"
		Return (0)
	}

	Return (GRBT (0x2c, Arg0))	// GPIO Invert
}

/*
 * Set GPIO input inversion
 * Arg0 - GPIO Number, only GPIOs 0 to 31 can be inverted
 * Arg1 - 1 to invert the input
 */
Method (SGIV, 2)
{
	If (Arg0 > 31)
	{
		Debug = "Invalid GPIO offset"
		Return ()
	}

	GWBT (0x2c, Arg0, Arg1)	// GPIO Invert
}

/*
 * Set GPIO output blink
 * Arg0 - GPIO Number, only GPIOs 0 to 31 can blink
 * Arg1 - 1 to blink the output
 */
Method (SGBL, 2)
{
	If (Arg0 > 31)
	{
		Debug = "Invalid GPIO offset"
		Return ()
	}

	GWBT (0x18, Arg0, Arg1)	// GPIO Blink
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
