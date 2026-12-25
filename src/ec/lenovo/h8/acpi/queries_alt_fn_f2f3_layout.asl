/* SPDX-License-Identifier: GPL-2.0-only */

/*
 * Query (_Qxx) handlers of the ThinkPad MEC1619 EC, for the boards with the
 * alternative Fn-F2/Fn-F3 layout, from the Ivy Bridge generation on:
 * X230, T430s, T530, X1 Carbon, T440p, W541 and T560.
 * Not compatible with H8S or MEC1653 (USB-C compatible) generations.
 *
 * Copy of queries.asl. Differences:
 *  * Fn-F2 (query 0x11) isn't mapped.
 *  * Fn-F3 (query 0x12) sends the event Fn-F2 sends in queries.asl.
 *  * All boards have H8_HAS_THERMAL_STATUS_LEVELS, so the thermal alarm
 *    query always checks for a critically hot sensor.
 *
 * The mainboard's DSDT includes it after the EC device, which comes from
 * ec/lenovo/h8/acpi/ec.asl.
 */

#include <arch/x86/acpi/statdef.asl>

Scope (\_SB.PCI0.LPCB.EC)
{
	/* Sleep Button pressed */
	Method(_Q13, 0, NotSerialized)
	{
		Notify(^SLPB, 0x80)
	}

	/* Brightness up GPE */
	Method(_Q14, 0, NotSerialized)
	{
		BRIGHTNESS_UP()
	}

	/* Brightness down GPE */
	Method(_Q15, 0, NotSerialized)
	{
		BRIGHTNESS_DOWN()
	}

	/* Next display GPE */
	Method(_Q16, 0, NotSerialized)
	{
		Notify (\_SB.PCI0.GFX0, 0x82)
	}

	/* AC status change: present */
	Method(_Q26, 0, NotSerialized)
	{
		Notify (AC, 0x80)
		\PNOT()
	}

	/* AC status change: not present */
	Method(_Q27, 0, NotSerialized)
	{
		#if CONFIG(H8_HAS_BAT_CHARGE_BEHAVIOUR)
		/* Reset battery charge behaviour on AC detach */
		\_SB.PCI0.LPCB.EC.HKEY.RBCB(0)
		#endif

		Notify (AC, 0x80)
		EVNT = 0x50
		\PNOT()
	}

	/* Lid opened */
	Method(_Q2A, 0, NotSerialized)
	{
		^HKEY.MHKQ (0x5002)
		Notify(^LID, 0x80)
	}

	/* Lid closed */
	Method(_Q2B, 0, NotSerialized)
	{
		^HKEY.MHKQ (0x5001)
		Notify(^LID, 0x80)
	}

	/* Hardware radio kill switch toggled */
	Method (_Q41, 0, NotSerialized)
	{
		^HKEY.MHKQ (0x7000)
	}


	/* IBM proprietary buttons.  */

	Method (_Q10, 0, NotSerialized)
	{
		^HKEY.RHK (0x01)
	}

	/* Fn-F2: not mapped */
	Method (_Q11, 0, NotSerialized)
	{
	}

	/* Fn-F3: scancode 0x01 (KEY_COFFEE) */
	Method (_Q12, 0, NotSerialized)
	{
		^HKEY.RHK (0x02)
	}

	Method (_Q64, 0, NotSerialized)
	{
		^HKEY.RHK (0x05)
	}

	Method (_Q65, 0, NotSerialized)
	{
		^HKEY.RHK (0x06)
	}

	Method (_Q17, 0, NotSerialized)
	{
		^HKEY.RHK (0x08)
	}

	Method (_Q66, 0, NotSerialized)
	{
		^HKEY.RHK (0x0A)
	}

	Method (_Q1A, 0, NotSerialized)
	{
		^HKEY.RHK (0x0B)
	}

	Method (_Q1B, 0, NotSerialized)
	{
		^HKEY.RHK (0x0C)
	}

	Method (_Q62, 0, NotSerialized)
	{
		^HKEY.RHK (0x0D)
	}

	Method (_Q60, 0, NotSerialized)
	{
		^HKEY.RHK (0x0E)
	}

	Method (_Q61, 0, NotSerialized)
	{
		^HKEY.RHK (0x0F)
	}

	Method (_Q1F, 0, NotSerialized)
	{
		^HKEY.RHK (0x12)
	}

	Method (_Q67, 0, NotSerialized)
	{
		^HKEY.RHK (0x13)
	}

	Method (_Q63, 0, NotSerialized)
	{
		^HKEY.RHK (0x14)
	}

	Method (_Q19, 0, NotSerialized)
	{
		^HKEY.RHK (0x18)
	}

	Method (_Q1C, 0, NotSerialized)
	{
		^HKEY.RHK (0x19)
	}

	Method (_Q1D, 0, NotSerialized)
	{
		^HKEY.RHK (0x1A)
	}

	Method (_Q6A, 0, NotSerialized)
	{
		^HKEY.RHK (0x1B)
	}

	Method (_Q5C, 0, NotSerialized)
	{
		^HKEY.RTAB (0xB)
	}

	Method (_Q5D, 0, NotSerialized)
	{
		^HKEY.RTAB (0xC)
	}

	Method (_Q5E, 0, NotSerialized)
	{
		^HKEY.RTAB (0x9)
	}

	Method (_Q5F, 0, NotSerialized)
	{
		^HKEY.RTAB (0xA)
	}

	/* Thermal alarm */
	Method (_Q40, 0, NotSerialized)
	{
		Notify (\_TZ.THM0, NOTIFY_TZ_STATUSCHG)

		/* Sensor critically hot */
		If (TSL2) {
			^HKEY.MHKQ (0x6022)
		}
	}

	/* Battery 0 or 1 critical low */
	Method (_Q22, 0, NotSerialized)
	{
		If (B0PR)
		{
			Notify(BAT0, 0x80) // Status Change
		}

		If (B1PR)
		{
			Notify(BAT1, 0x80) // Status Change
		}
	}

	/* Battery 0 Trip Point */
	Method(_Q24, 0, NotSerialized)
	{
		Notify(BAT0, 0x80)
	}

	/* Battery 1 Trip Point */
	Method(_Q25, 0, NotSerialized)
	{
		Notify(BAT1, 0x80)
	}

	/* Battery critical hot */
	Method(_Q46, 0, NotSerialized)
	{
		^HKEY.MHKQ (0x6012)
	}

	/* Battery 0 attach/detach */
	Method(_Q4A, 0, NotSerialized)
	{
		Notify(BAT0, 0x81)
	}

	/* Battery 0 state change */
	Method(_Q4B, 0, NotSerialized)
	{
		Notify(BAT0, 0x80)
	}

	/* Battery 1 attach/detach */
	Method(_Q4C, 0, NotSerialized)
	{
		Notify(BAT1, 0x81)
	}

	/* Battery 1 state change */
	Method(_Q4D, 0, NotSerialized)
	{
		Notify(BAT1, 0x80)
	}

	/* Battery hot */
	Method(_Q4E, 0, NotSerialized)
	{
		^HKEY.MHKQ (0x6011)
	}

	/* Battery critically hot */
	Method(_Q4F, 0, NotSerialized)
	{
		^HKEY.MHKQ (0x6012)
	}
}
