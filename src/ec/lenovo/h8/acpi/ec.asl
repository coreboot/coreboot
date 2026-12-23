/* SPDX-License-Identifier: GPL-2.0-only */

Device(EC)
{
	Name (_HID, EISAID("PNP0C09"))
	Name (_UID, 0)

	Name (_GPE, THINKPAD_EC_GPE)
	Mutex (ECLK, 0)

	OperationRegion(ERAM, EmbeddedControl, 0x00, 0x100)
	Field (ERAM, ByteAcc, NoLock, Preserve)
	{
		Offset (0x02),
				DKR1, 1,	/* Dock register 1 */
		Offset (0x05),
				HSPA, 1,
		Offset (0x0C),
				LEDS, 8,	/* LED state */
		Offset (0x0d),
				    , 6,
				KBBL, 2,	/* Keyboard Backlight */
		Offset (0x0F),
				    , 7,
				TBSW, 1,	/* Tablet mode switch */
		Offset (0x1a),
				DKR2, 1,	/* Dock register 2 */
		Offset (0x2a),
				EVNT, 8,	/* write will trigger EC event */
		Offset (0x2f),
				    , 6,
				FAND, 1,	/* Fan disengage */
				FANA, 1,	/* Fan automatic mode enable */
		Offset (0x30),
				    , 6,
				ALMT, 1,	/* Audio Mute + LED */
		Offset (0x31),
				    , 2,
				UWBE, 1,	/* Ultra Wideband enable */
		Offset (0x3a),
				AMUT, 1,	/* Audio Mute (internal use) */
				    , 3,
				BTEB, 1,
				WLEB, 1,
				WWEB, 1,
		Offset (0x3B),
				    , 1,
				KBLT, 1,	/* Keyboard Light (ThinkLight) */
				    , 2,
				USPW, 1,	/* USB Power enable */
		Offset (0x48),
				HPPI, 1,	/* Headphone plugged in */
				GSTS, 1,	/* Master wireless switch */
		Offset (0x4e),
				WAKE, 16,
		Offset (0x78),
				TMP0, 8,	/* Thermal Zone 0 temperature */
				TMP1, 8,	/* Thermal Zone 1 temperature */
		Offset (0x81),
				PAGE, 8,	/* Information Page Selector */
		Offset (0xfe),
				    , 4,
				DKR3, 1		/* Dock register 3 */
	}

	/* Called on OperationRegion driver changes */
	Method (_REG, 2, NotSerialized)
	{
		/* Wait for ERAM driver loaded */
		if (Arg1 == 1) {
			/* Fill HKEY defaults on first boot */
			if (^HKEY.INIT == 0) {
				^HKEY.WBDC = BTEB
				^HKEY.WWAN = WWEB
				^HKEY.INIT = 1
			}
		}
	}

	Method (_CRS, 0, Serialized)
	{
		Name (ECMD, ResourceTemplate()
		{
			IO (Decode16, 0x62, 0x62, 1, 1)
			IO (Decode16, 0x66, 0x66, 1, 1)
		})
		Return (ECMD)
	}

#ifdef THINKPAD_EC_WAKE_GPE
	Method(_PRW, 0, NotSerialized)
	{
		Return (Package() { THINKPAD_EC_WAKE_GPE, 0x03 })
	}
#endif

	Method (TLED, 1, NotSerialized)
	{
		LEDS = Arg0
	}

	/* Not used for coreboot. Provided for compatibility with thinkpad-acpi.  */
	Method (LED, 2, NotSerialized)
	{
		TLED(Arg0 | Arg1)
	}

	Method (_INI, 0, NotSerialized)
	{
	}

	Method (MUTE, 1, NotSerialized)
	{
		AMUT = Arg0
	}

	Method (RADI, 1, NotSerialized)
	{
		WLEB = Arg0
		WWEB = Arg0
		BTEB = Arg0
	}

	Method (USBP, 1, NotSerialized)
	{
		USPW = Arg0
	}

	Method (LGHT, 1, NotSerialized)
	{
		KBLT = Arg0
	}

	/*
	 * Set FAN disengage:
	 * Arg0: 1: Run at full speed
	 *       0: Automatic fan control
	 */
	Method (FANE, 1, Serialized)
	{
		If (Arg0) {
			FAND = 1
			FANA = 0
		} Else {
			FAND = 0
			FANA = 1
		}
	}

#include "ac.asl"
#include "battery.asl"
#include "sleepbutton.asl"
#include "lid.asl"
#include "beep.asl"
#include "thermal.asl"
#include "systemstatus.asl"
#include "thinkpad.asl"
#ifdef THINKPAD_EC_WAKE_GPE
#include "gpe.asl"
#endif
}

#if CONFIG(EC_LENOVO_H8)
// EC SMM interface
Device(ECMM)
{
	Name (_HID, EISAID("PNP0C02"))
	Name (_UID, 10)

	Name (_CRS, ResourceTemplate() {
		IO (Decode16, 0x1600, 0x1600, 1, 1)
		IO (Decode16, 0x1604, 0x1604, 1, 1)
	})
}

// EC Gravity sensor interface
Device(ECGS)
{
	Name (_HID, EISAID("PNP0C02"))
	Name (_UID, 11)

	Name (_CRS, ResourceTemplate() {
		IO (Decode16, 0x1602, 0x1602, 1, 1)
		IO (Decode16, 0x1606, 0x1606, 1, 1)
	})
}

// Battery two wire interface
Device(TWRI)
{
	Name (_HID, EISAID("PNP0C02"))
	Name (_UID, 12)

	Name (_CRS, ResourceTemplate() {
		IO (Decode16, 0x1610, 0x1610, 16, 16)
	})
}
#endif

#if CONFIG(EC_LENOVO_PMH7)
Device(PMH7)
{
	Name (_HID, EISAID("PNP0C02"))
	Name (_UID, 13)

	Name (_CRS, ResourceTemplate() {
		IO (Decode16, 0x15e0, 0x15e0, 16, 16)
	})
}
#endif
