/* SPDX-License-Identifier: GPL-2.0-only */

#include <soc/gpio.h>
#include "ec.h"

Device (EC0)
{
	Name (_HID, EISAID ("PNP0C09"))  // ACPI Embedded Controller
	Name (_UID, 0)
	Name (_GPE, 10)  // EC SCI on GPIO_6 / GEVENT_10

	Name (_CRS, ResourceTemplate ()
	{
		IO (Decode16, BIRMAN_EC_DATA, BIRMAN_EC_DATA, 1, 1)
		IO (Decode16, BIRMAN_EC_CMD, BIRMAN_EC_CMD, 1, 1)
	})

	// Access once OKEC returns 1
	OperationRegion (RAM, EmbeddedControl, 0, 0xFF)
	Field (RAM, ByteAcc, Lock, Preserve)
	{
		Offset (EC_GPIO_3_ADDR),
		, 1,
		LORS, 1,	/* EC3_LOM_RST_AUX */
		, 1,
		SDRS, 1,	/* EC3_SD_RST_AUX */
		Offset (EC_GPIO_E_ADDR),
		, 5,
		SDPW, 1,	/* ECE_SD_PWR_EN */
		SSPW, 1,	/* ECE_SSD0_PWR_EN */
		LOPW, 1,	/* ECE_LOM_PWR_EN */
		Offset (EC_STATUS_CONTROL),
		, 2,
		OSRD, 1,	/* OS Ready */
		, 3,
		PRTS, 2,	/* Prepare to Sleep notification */
		Offset (EC_UPEP_NOTIFY),
		UPEP, 8,
	}

	// OKEC returns 1 once the EmbeddedControl OS driver has been loaded
	Name (OKEC, Zero)

	// OS runs _REG control on change in the availability of OpRegion
	Method (_REG, 2)
	{
		If (Arg0 == 3) // EmbeddedControl
		{
			OKEC = Arg1  // 1: Loaded, 0: Unloaded
			If (Arg1 == One)
			{
				OSRD = One
			}
		}
	}

	/* EC wake method. Called from _WAK. */
	Method (EWAK, 1)
	{
		OSRD = One
	}

	/* EC prepare to sleep method. Called from _PTS. */
	Method (EPTS, 1)
	{
		OSRD = Zero
		If (Arg0 == 0x03)
		{
			PRTS = 1
		}

		If (Arg0 == 0x04)
		{
			PRTS = 2
		}

		If (Arg0 == 0x05)
		{
			PRTS = 3
		}
	}

	/* uPEP _DSM notification */
	Method (EPHK, 1)
	{
		If (Arg0 >= 3 && Arg0 <= 5)
		{
			UPEP = Arg0
		}
	}
}

#if CONFIG(ENABLE_SDCARD_BIRMANPLUS)
/* SD Express card reader (RTS5261) behind GPP 2.2 */
Scope (\_SB.PCI0.GP12)
{
	// Hint OS about dependency to EC
	Name (_DEP, Package (0x01)
	{
		\_SB.PCI0.LPCB.EC0
	})

	Name (_S0W, 0x04)	/* ACPI_DEVICE_SLEEP_D3_COLD */

	/* PCIE_SD_WAKE_L on AGPIO3 / GEVENT_2 */
	Name (_PRW, Package (0x02) { 0x02, 0x03 })

	Name (_DSD, Package (0x02)
	{
		ToUUID ("6211e2c0-58a3-4af3-90e1-927a4e0c55a4"),
		Package (0x01)
		{
			Package (0x02) { "HotPlugSupportInD3", 1 }
		}
	})

	Name (_PR0, Package (0x01) { PRSD })
	Name (_PR3, Package (0x01) { PRSD })

	PowerResource (PRSD, 0, 0)
	{
		Method (_STA, 0, Serialized)
		{
			// coreboot leaves the card reader powered, report 'ON' until EC is ready
			If (\_SB.PCI0.LPCB.EC0.OKEC == 0)
			{
				Return (One)
			}

			/* Access to SDPW and SDRS is very slow as it's behind an I2C mux! */
			Return (\_SB.PCI0.LPCB.EC0.SDPW && \_SB.PCI0.LPCB.EC0.SDRS)
		}

		Method (_ON, 0, Serialized)
		{
			/* When GP12 is off in the devicetree the method RETR() doesn't exist
			 * in SSDT. Opt out when EC is not ready, GP12 is off or PR is already on. */
			If ((\_SB.PCI0.LPCB.EC0.OKEC == One) && (_STA () == Zero) && CondRefOf(\_SB.PCI0.GP12.RETR))
			{
				\_SB.PCI0.LPCB.EC0.SDRS = Zero
				\_SB.PCI0.LPCB.EC0.SDPW = One
				/* Tpvperl: power stable to PERST# deassertion */
				Sleep (100)
				\_SB.PCI0.LPCB.EC0.SDRS = One

				/* Backup PCI_PM_CTRL */
				Local7 = STPM ()

				/* Link only trains when the root port is in D0 */
				SPMD (0)

				/* Enable link and wait for it to train */
				RETR ()

				/* Restore PCI_PM_CTRL */
				RSPM (Local7)

				/* Clear slot presence detect */
				DSLP ()
			}
		}

		Method (_OFF, 0, Serialized)
		{
			/* When GP12 is off in the devicetree the method DSLP() doesn't exist
			 * in SSDT. Opt out when EC is not ready, GP12 is off or PR is already off. */
			If ((\_SB.PCI0.LPCB.EC0.OKEC == One) && (_STA () == One) && CondRefOf(\_SB.PCI0.GP12.DSLP))
			{
				/* Clear slot presence detect */
				DSLP ()

				/* Backup PCI_PM_CTRL */
				Local7 = STPM ()

				/* Set PM D0 state */
				SPMD (0)

				/* Disable ASPM */
				DASP ()

				/* Restore PCI_PM_CTRL */
				RSPM (Local7)

				/* Disable link */
				LDIS ()

				/* Assert reset and disable power */
				\_SB.PCI0.LPCB.EC0.SDRS = Zero
				\_SB.PCI0.LPCB.EC0.SDPW = Zero
				Sleep (10)

				/* Clear slot presence detect */
				DSLP ()
			}
		}
	}
}
#endif

/* M.2 NVMe SSD0 behind GPP 2.1 */
Scope (\_SB.PCI0.GP11)
{
	// Hint OS about dependency to EC
	Name (_DEP, Package (0x01)
	{
		\_SB.PCI0.LPCB.EC0
	})

	Name (_S0W, 0x04)	/* ACPI_DEVICE_SLEEP_D3_COLD */

	Name (_PR0, Package (0x01) { PRSS })
	Name (_PR3, Package (0x01) { PRSS })

	PowerResource (PRSS, 0, 0)
	{
		Method (_STA, 0, Serialized)
		{
			// coreboot leaves the SSD powered, report on until EC is ready
			If (\_SB.PCI0.LPCB.EC0.OKEC == 0)
			{
				Return (One)
			}

			/* Access to SSPW is very slow as it's behind an I2C mux! */
			Return (\_SB.PCI0.LPCB.EC0.SSPW && \_SB.GTXS (GPIO_78))
		}

		Method (_ON, 0, Serialized)
		{
			/* When GP11 is off in the devicetree the method RETR() doesn't exist
			 * in SSDT. Opt out when EC is not ready, GP11 is off or PR is already on. */
			If ((\_SB.PCI0.LPCB.EC0.OKEC == One) && (_STA () == Zero) && CondRefOf(\_SB.PCI0.GP11.RETR))
			{
				\_SB.CTXS (GPIO_78)
				\_SB.PCI0.LPCB.EC0.SSPW = One
				/* Tpvperl: power stable to PERST# deassertion */
				Sleep (100)
				/* Deassert M2_SSD0_RST_L */
				\_SB.STXS (GPIO_78)

				/* Backup PCI_PM_CTRL */
				Local7 = STPM ()

				/* Link only trains when the root port is in D0 */
				SPMD (0)

				/* Enable link and wait for it to train */
				RETR ()

				/* Restore PCI_PM_CTRL */
				RSPM (Local7)

				/* Clear slot presence detect */
				DSLP ()
			}
		}

		Method (_OFF, 0, Serialized)
		{
			/* When GP11 is off in the devicetree the method DSLP() doesn't exist
			 * in SSDT. Opt out when EC is not ready, GP11 is off or PR is already off. */
			If ((\_SB.PCI0.LPCB.EC0.OKEC == One) && (_STA () == One) && CondRefOf(\_SB.PCI0.GP11.DSLP))
			{
				/* Clear slot presence detect */
				DSLP ()

				/* Backup PCI_PM_CTRL */
				Local7 = STPM ()

				/* Set PM D0 state */
				SPMD (0)

				/* Disable ASPM */
				DASP ()

				/* Restore PCI_PM_CTRL */
				RSPM (Local7)

				/* Disable link */
				LDIS ()

				/* Assert M2_SSD0_RST_L and disable power */
				\_SB.CTXS (GPIO_78)
				\_SB.PCI0.LPCB.EC0.SSPW = Zero
				Sleep (10)

				/* Clear slot presence detect */
				DSLP ()
			}
		}
	}
}

#if CONFIG(ENABLE_GBE_BIRMANPLUS)
/* GbE LOM (RTL8111) behind GPP 2.4 */
Scope (\_SB.PCI0.GP14)
{
	// Hint OS about dependency to EC
	Name (_DEP, Package (0x01)
	{
		\_SB.PCI0.LPCB.EC0
	})

	Name (_S0W, 0x04)	/* ACPI_DEVICE_SLEEP_D3_COLD */

	/* PCIE_LOM_WAKE_L on AGPIO24 / GEVENT_15 */
	Name (_PRW, Package (0x02) { 0x0F, 0x03 })

	Name (_PR0, Package (0x01) { PRLO })
	Name (_PR3, Package (0x01) { PRLO })

	PowerResource (PRLO, 0, 0)
	{
		Method (_STA, 0, Serialized)
		{
			// coreboot leaves the LOM powered, report on until EC is ready
			If (\_SB.PCI0.LPCB.EC0.OKEC == 0)
			{
				Return (One)
			}

			/* Access to LOPW and LORS is very slow as it's behind an I2C mux! */
			Return (\_SB.PCI0.LPCB.EC0.LOPW && \_SB.PCI0.LPCB.EC0.LORS)
		}

		Method (_ON, 0, Serialized)
		{
			/* When GP14 is off in the devicetree the method RETR() doesn't exist
			 * in SSDT. Opt out when EC is not ready, GP14 is off or PR is already on. */
			If ((\_SB.PCI0.LPCB.EC0.OKEC == One) && (_STA () == Zero) && CondRefOf(\_SB.PCI0.GP14.RETR))
			{
				\_SB.PCI0.LPCB.EC0.LORS = Zero
				\_SB.PCI0.LPCB.EC0.LOPW = One
				/* Tpvperl: power stable to PERST# deassertion */
				Sleep (100)
				\_SB.PCI0.LPCB.EC0.LORS = One

				/* Backup PCI_PM_CTRL */
				Local7 = STPM ()

				/* Link only trains when the root port is in D0 */
				SPMD (0)

				/* Enable link and wait for it to train */
				RETR ()

				/* Restore PCI_PM_CTRL */
				RSPM (Local7)

				/* Clear slot presence detect */
				DSLP ()
			}
		}

		Method (_OFF, 0, Serialized)
		{
			/* When GP14 is off in the devicetree the method DSLP() doesn't exist
			 * in SSDT. Opt out when EC is not ready, GP14 is off or PR is already off. */
			If ((\_SB.PCI0.LPCB.EC0.OKEC == One) && (_STA () == One) && CondRefOf(\_SB.PCI0.GP14.DSLP))
			{
				/* Clear slot presence detect */
				DSLP ()

				/* Backup PCI_PM_CTRL */
				Local7 = STPM ()

				/* Set PM D0 state */
				SPMD (0)

				/* Disable ASPM */
				DASP ()

				/* Restore PCI_PM_CTRL */
				RSPM (Local7)

				/* Disable link */
				LDIS ()

				/* Assert reset and disable power */
				\_SB.PCI0.LPCB.EC0.LORS = Zero
				\_SB.PCI0.LPCB.EC0.LOPW = Zero
				Sleep (10)

				/* Clear slot presence detect */
				DSLP ()
			}
		}
	}
}
#endif

/* Eval slot GPP3.1 */
Scope (\_SB.PCI0.GP19)
{
	/* WAKE_L on AGPIO2 / GEVENT_8 */
	Name (_PRW, Package (0x02) { 8, 0x03 })
}

/* WLAN M.2 GPP2.3 */
Scope (\_SB.PCI0.GP13)
{
	/* PCIE_WLAN_WAKE_L on AGPIO18 / GEVENT_14 */
	Name (_PRW, Package (0x02) { 14, 0x03 })
}

/* WWAN M.2 GPP2.5 */
Scope (\_SB.PCI0.GP15)
{
	/* WAKE_ON_WAN_L on AGPIO17 / GEVENT_13 */
	Name (_PRW, Package (0x02) { 13, 0x03 })
}
