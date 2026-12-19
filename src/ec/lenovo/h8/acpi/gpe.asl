/* SPDX-License-Identifier: GPL-2.0-only */

/*
 * ThinkPad H8 EC wake GPE handler
 *
 * Fires on the EC wake GPI (H8_WAKE#) given by THINKPAD_EC_WAKE_GPE in the
 * mainboard's ec.h. It reads the 16-bit EC wake-status register and notifies
 * the appropriate ACPI devices. Bit meanings match the ThinkPad H8 EC protocol:
 *
 *   bit 1 (0x02) - ring indicator wakeup (no ACPI device to notify)
 *   bit 2 (0x04) - lid opened
 *   bit 3 (0x08) - dock event
 *   bit 4 (0x10) - power/sleep button
 *   bit 7 (0x80) - AC adapter status change or other wake
 *
 * Device paths under coreboot's ACPI namespace:
 *   LID  -> \_SB.PCI0.LPCB.EC.LID   (defined in ec/lenovo/h8/acpi/lid.asl)
 *   SLPB -> \_SB.PCI0.LPCB.EC.SLPB  (defined in ec/lenovo/h8/acpi/sleepbutton.asl)
 *   DOCK -> \_SB.DOCK               (optional)
 */

#if THINKPAD_EC_WAKE_GPE == 0x17
#define THINKPAD_EC_WAKE_GPE_METHOD _L17
#elif THINKPAD_EC_WAKE_GPE == 0x18
#define THINKPAD_EC_WAKE_GPE_METHOD _L18
#elif THINKPAD_EC_WAKE_GPE == 0x1d
#define THINKPAD_EC_WAKE_GPE_METHOD _L1D
#else
#error "Unsupported THINKPAD_EC_WAKE_GPE value"
#endif

External (\_SB.DOCK, DeviceObj)

Scope (\_GPE)
{
	/*
	 * EC wake event (H8_WAKE#, level-triggered SCI)
	 *
	 * Read and dispatch the EC wake source register. The EC clears the
	 * register after it is read.
	 */
	Method (THINKPAD_EC_WAKE_GPE_METHOD, 0, NotSerialized)
	{
		Local0 = \_SB.PCI0.LPCB.EC.WAKE
		Sleep (10)

		/* Could have been waken up due to low battery */
		Notify (\_SB.PCI0.LPCB.EC.BAT0, 0x80)
		Notify (\_SB.PCI0.LPCB.EC.BAT1, 0x80)

		/* bit 2: Lid opened - wake the system via the lid device */
		If ((Local0 & 0x04)) {
			Notify (\_SB.PCI0.LPCB.EC.LID, 0x02)   // Device Wake
		}

		/* bit 3: Dock connect/disconnect event */
		If ((Local0 & 0x08)) {
			If (CondRefOf(\_SB.DOCK)) {
				Notify (\_SB.DOCK, 0x03)  // Dock-specific
			}
			Notify (\_SB.PCI0.LPCB.EC.SLPB, 0x02)  // Device Wake
		}

		/* bit 4: Power/sleep button */
		If ((Local0 & 0x10)) {
			Notify (\_SB.PCI0.LPCB.EC.SLPB, 0x02)  // Device Wake
		}

		/* bit 7: Generic wake (AC status change, timer, etc.) */
		If ((Local0 & 0x80)) {
			Notify (\_SB.PCI0.LPCB.EC.SLPB, 0x02)  // Device Wake
		}
	}
}
