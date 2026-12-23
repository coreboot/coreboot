/* SPDX-License-Identifier: GPL-2.0-only */

/*
 * Query (_Qxx) handlers of the ThinkPad H8 EC, for all generations from
 * the T60 to the T560 (Skylake).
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

	/*
	 * Alternative layout (like in the Thinkpad X1 Carbon 1st generation):
	 *  * Fn-F2 (_Q11) -> not mapped
	 *  * Fn-F3 (_Q12) -> scancode 0x01 (KEY_COFFEE)
	 *
	 * Default layout (like in the Thinkpad X220):
	 *  * Fn-F2 (_Q11) -> scancode 0x01 (KEY_COFFEE)
	 *  * Fn-F3 (_Q12) -> scancode 0x02 (KEY_BATTERY)
	 */
#ifdef EC_LENOVO_H8_ALT_FN_F2F3_LAYOUT
	Method (_Q11, 0, NotSerialized)
	{
		// Not mapped
	}

	Method (_Q12, 0, NotSerialized)
	{
		^HKEY.RHK (0x02)
	}
#else
	Method (_Q11, 0, NotSerialized)
	{
		^HKEY.RHK (0x02)
	}

	Method (_Q12, 0, NotSerialized)
	{
		^HKEY.RHK (0x03)
	}
#endif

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

#ifdef EC_LENOVO_H8_EXTENDED_FN_LAYOUT
	/* Fn-F9: settings window */
	Method (_Q66, 0, NotSerialized)
	{
		^HKEY.RHK (0x09)
	}

	/* Fn-F10: Bluetooth */
	Method (_Q60, 0, NotSerialized)
	{
		^HKEY.RHKX (0x1314)
	}

	/* Fn-F11: keyboard settings */
	Method (_Q61, 0, NotSerialized)
	{
		^HKEY.RHKX (0x1315)
	}

	/* Fn-F12: favorite application */
	Method (_Q62, 0, NotSerialized)
	{
		^HKEY.RHKX (0x1311)
	}
#else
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
#endif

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

	#if CONFIG(H8_HAS_THERMAL_STATUS_LEVELS)
		/* Sensor critically hot */
		If (TSL2) {
			^HKEY.MHKQ (0x6022)
		}
	#endif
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
