/* SPDX-License-Identifier: GPL-2.0-only */

/*
 * Query (_Qxx) handlers of the ThinkPad MEC16xx EC, for the generation with
 * USB-C, from the T470s, T480, X280 and T580 (Kaby Lake) on.
 * Not compatible with the H8S or MEC13xx EC.
 *
 * Copy of queries.asl. Differences, following the vendor firmware:
 *  * Query 0x4f is a USB-C (UCSI) notification, not a hot battery.
 *  * Query 0x4e (battery hot) is gone.
 *  * Query 0x2f reports a changed battery full charge capacity.
 *  * Fn-F9 to Fn-F12 send the extended hotkey events.
 *  * The legacy hotkey queries 0x10, 0x12, 0x17, 0x1a, 0x1b, 0x67 and
 *    the tablet queries 0x5c to 0x5f are gone.
 *  * AC removal doesn't raise the dock eject query 0x50.
 *
 * The mainboard's DSDT includes it after the EC device, which comes from
 * ec/lenovo/h8/acpi/ec.asl.
 */

#include <arch/x86/acpi/statdef.asl>

External (\_SB.UBTC.NTFY, MethodObj)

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
		Notify (AC, 0x80)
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

	/* HKEY 0x1002, like the T470 vendor firmware */
	Method (_Q11, 0, NotSerialized)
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

	Method (_Q1F, 0, NotSerialized)
	{
		^HKEY.RHK (0x12)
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

	/* Thermal alarm */
	Method (_Q40, 0, NotSerialized)
	{
		Notify (\_TZ.THM0, NOTIFY_TZ_STATUSCHG)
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

	/* Battery full charge capacity changed */
	Method(_Q2F, 0, NotSerialized)
	{
		If (B0PR) {
			Notify(BAT0, 0x81)
		}
		If (B1PR) {
			Notify(BAT1, 0x81)
		}
	}

	/* USB-C (UCSI) notification */
	Method(_Q4F, 0, NotSerialized)
	{
		If (CondRefOf(\_SB.UBTC.NTFY)) {
			\_SB.UBTC.NTFY()
		}
	}
}
