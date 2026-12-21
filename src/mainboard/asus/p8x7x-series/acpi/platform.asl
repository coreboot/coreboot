/* SPDX-License-Identifier: GPL-2.0-only */
#if CONFIG(POWER_LED_USES_GPIO8)
#define POWER_LED_GPIO 8
#else
#define POWER_LED_GPIO 27
#endif

Method(_PTS, 1)
{
	/* blink power LED if not turning off */
	If (Arg0 != 5)
	{
	    \_SB.PCI0.SGBL (POWER_LED_GPIO, 1)
	}
	\_SB.PCI0.LPCB.SIO0.SIOS(Arg0)
}

Method(_WAK, 1)
{
	\_SB.PCI0.SGBL (POWER_LED_GPIO, 0)
	\_SB.PCI0.LPCB.SIO0.SIOW(Arg0)
	Return(Package(){0, 0})
}
