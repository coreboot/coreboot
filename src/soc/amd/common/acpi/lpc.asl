/* SPDX-License-Identifier: GPL-2.0-only */

#include <soc/iomap.h>

#if MAINBOARD_HAS_SPEAKER
#define IO61_HID "PNP0800" /* AT style speaker */
#else
#define IO61_HID "PNP0C02" /* reserved resource */
#endif

/* 0:14.3 - LPC */
Device(LPCB) {
	Name(_ADR, 0x00140003)

	/* Method(_INI) {
	*	DBGO("\\_SB\\PCI0\\LpcIsaBr\\_INI\n")
	} */ /* End Method(_SB.SBRDG._INI) */

	Device(LDRC)	// LPC device: Resource consumption
	{
		Name (_HID, EISAID("PNP0C02"))  // ID for Motherboard resources
		Name (_UID, 0x3278)
		Name (CRS, ResourceTemplate ()  // Current Motherboard resources
		{
			Memory32Fixed(ReadWrite,	// Setup for fixed resource location for SPI base address
			0x00000000,			// Address Base
			0x00001000,			// Address Length
			BAR0				// Descriptor Name
			)

			Memory32Fixed(ReadWrite,	// Setup for fixed resource location for eSPI base address
			0x00000000,			// Address Base
			0x00001000,			// Address Length
			BAR1				// Descriptor Name
			)
#if CONFIG(SOC_AMD_COMMON_BLOCK_HAS_ESPI1)
			Memory32Fixed(ReadWrite,	// Setup for fixed resource location for eSPI1 base address
			0x00000000,			// Address Base
			0x00001000,			// Address Length
			BAR2
			)
#endif
		})

		Method(_CRS,0,Serialized)
		{
			CreateDwordField(^CRS,^BAR0._BAS,SPIB)	// Field to hold SPI base address
			CreateDwordField(^CRS,^BAR1._BAS,ESPB)	// Field to hold eSPI base address
			SPIB = SPI_BASE_ADDRESS	// SPI base address mapped
			ESPB = SPIB + 0x10000	// eSPI base address mapped
#if CONFIG(SOC_AMD_COMMON_BLOCK_HAS_ESPI1)
			CreateDwordField(^CRS,^BAR2._BAS,ESP1)	// Field to hold eSPI base address
			ESP1 = ESPB + 0x10000	// eSPI base address mapped
#endif
			Return(CRS)
		}
	}

	/* Real Time Clock Device */
	Device(RTC0) {
		Name(_HID, EISAID("PNP0B00"))   /* AT Real Time Clock (not PIIX4 compatible) */
		Name (CRS0, ResourceTemplate () {
			IO (Decode16,0x70,0x70,0x01,0x02)
			IO (Decode16,0x72,0x72,0x01,0x02)
			IRQ(Edge, ActiveHigh, Shared){8}
		})

		Name (CRS1, ResourceTemplate () {
			IO (Decode16,0x70,0x70,0x01,0x02)
			IO (Decode16,0x72,0x72,0x01,0x02)
		})

		Method (_CRS, 0) {
			If (^^HPET.LGEN)
			{
				Return (CRS1)
			}

			Return (CRS0)
		}
	} /* End Device(_SB.PCI0.LpcIsaBr.RTC0) */

	Device(TMR) {	/* Timer */
		Name(_HID,EISAID("PNP0100"))	/* System Timer */
		Name(_CRS, ResourceTemplate() {
			IRQ(Edge, ActiveHigh, Shared){0}
			IO(Decode16, 0x0040, 0x0040, 0, 4)
		})
	} /* End Device(_SB.PCI0.LpcIsaBr.TMR) */

	Device(SPKR) {	/* Speaker */
		Name(_HID,EISAID(IO61_HID))
		Name (_UID, 0x7239)
		Name(_CRS, ResourceTemplate() {
			IO(Decode16, 0x0061, 0x0061, 0, 1)
		})
	} /* End Device(_SB.PCI0.LpcIsaBr.SPKR) */

	Device(PIC) {
		Name(_HID,EISAID("PNP0000"))	/* AT Interrupt Controller */
		Name(_CRS, ResourceTemplate() {
			IRQNoFlags(){2}
			IO(Decode16,0x0020, 0x0020, 0, 2)
			IO(Decode16,0x00a0, 0x00a0, 0, 2)
		})
	} /* End Device(_SB.PCI0.LpcIsaBr.PIC) */

	Device(MAD) { /* 8257 DMA */
		Name(_HID,EISAID("PNP0200"))	/* Hardware Device ID */
		Name(_CRS, ResourceTemplate() {
			DMA(Compatibility,BusMaster,Transfer8){4}
			IO(Decode16, 0x0000, 0x0000, 0x10, 0x10)
			IO(Decode16, 0x0081, 0x0081, 0x01, 0x03)
			IO(Decode16, 0x0087, 0x0087, 0x01, 0x01)
			IO(Decode16, 0x0089, 0x0089, 0x01, 0x03)
			IO(Decode16, 0x008f, 0x008f, 0x01, 0x01)
			IO(Decode16, 0x00c0, 0x00c0, 0x10, 0x20)
		}) /* End Name(_SB.PCI0.LpcIsaBr.MAD._CRS) */
	} /* End Device(_SB.PCI0.LpcIsaBr.MAD) */

	Device(COPR) {
		Name(_HID,EISAID("PNP0C04"))	/* Math Coprocessor */
		Name(_CRS, ResourceTemplate() {
			IO(Decode16, 0x00f0, 0x00f0, 0, 0x10)
			IRQNoFlags(){13}
		})
	} /* End Device(_SB.PCI0.LpcIsaBr.COPR) */

	Device (HPET) {
		Name (_HID,EISAID("PNP0103"))	/* HPET System Timer */

		OperationRegion (HPMM, SystemMemory, 0xFED00010, 0x4)
		Field (HPMM, AnyAcc, NoLock, Preserve)
		{
			, 1,
			LGEN, 1
		}

		Name (CRS0, ResourceTemplate () {
			Memory32Fixed(ReadWrite,
			0xFED00000,
			0x00000400,
			)
			/*
			 * fch_configure_hpet() clears legacy replacement mode, so HPET
			 * initially leaves these IRQs to TMR and RTC0. The OS can
			 * enable legacy replacement later; Shared does not mean
			 * independent edge-triggered sources can use them together.
			 */
			IRQ(Edge, ActiveHigh, Shared){0}
			IRQ(Edge, ActiveHigh, Shared){8}
		})
		Name (CRS1, ResourceTemplate () {
			Memory32Fixed(ReadWrite,
			0xFED00000,
			0x00000400,
			)
		})

		Method (_CRS, 0) {
			If (^LGEN)
			{
				Return (CRS0)
			}

			Return (CRS1)
		}

		OperationRegion (ERMM, SystemMemory, 0xFED80300, 0x1)
		Field (ERMM, AnyAcc, NoLock, Preserve)
		{
			, 6,
			HPEN, 1
		}

		Method (_STA, 0, NotSerialized)
		{
			If (^HPEN)
			{
				Return (0xF)
			}

			Return (0x1)
		}
	}
} /* end LPCB */
