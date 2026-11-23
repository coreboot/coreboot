/* SPDX-License-Identifier: GPL-2.0-only */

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
		, 3,
		SDRS, 1,	/* EC3_SD_RST_AUX */
		Offset (EC_GPIO_E_ADDR),
		, 5,
		SDPW, 1,	/* ECE_SD_PWR_EN */
	}

	// OKEC returns 1 once the EmbeddedControl OS driver has been loaded
	Name (OKEC, Zero)

	// OS runs _REG control on change in the availability of OpRegion
	Method (_REG, 2)
	{
		If (Arg0 == 3) // EmbeddedControl
		{
			OKEC = Arg1  // 1: Loaded, 0: Unloaded
		}
	}
}
