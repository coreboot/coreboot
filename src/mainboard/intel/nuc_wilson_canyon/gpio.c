/* SPDX-License-Identifier: GPL-2.0-only */

#include <southbridge/intel/lynxpoint/lp_gpio.h>

const struct pch_lp_gpio_map mainboard_lp_gpio_map[] = {
	/* ------- Bank 0: GPIO 0-31 ------- */
	[0]  = LP_GPIO_NATIVE,                     /* PIRQA# */
	[1]  = LP_GPIO_NATIVE,                     /* PIRQB# */
	[2]  = LP_GPIO_NATIVE,                     /* PIRQC# */
	[3]  = LP_GPIO_NATIVE,                     /* PIRQD# - SCI routed via GPI_ROUT */
	[4]  = LP_GPIO_NATIVE,                     /* PIRQE# */
	[5]  = LP_GPIO_NATIVE,                     /* PIRQF# */
	[6]  = LP_GPIO_NATIVE,                     /* PIRQG# */
	[7]  = LP_GPIO_NATIVE,                     /* PIRQH# */
	[8]  = {.conf0 = GPIO_MODE_GPIO | GPIO_DIR_OUTPUT | GPO_LEVEL_LOW,
		.owner = GPIO_OWNER_GPIO,
		.route = GPIO_ROUTE_SMI},           /* SMI source */
	[9]  = LP_GPIO_OUT_LOW,
	[10] = LP_GPIO_OUT_HIGH,
	[11] = LP_GPIO_NATIVE,                     /* SMBALERT# */
	[12] = LP_GPIO_NATIVE,
	[13] = LP_GPIO_OUT_HIGH,
	[14] = LP_GPIO_INPUT,
	[15] = LP_GPIO_INPUT,
	[16] = LP_GPIO_INPUT,
	[17] = LP_GPIO_INPUT,
	[18] = LP_GPIO_INPUT,
	[19] = LP_GPIO_INPUT,
	[20] = LP_GPIO_INPUT,
	[21] = LP_GPIO_INPUT,
	[22] = LP_GPIO_INPUT,
	[23] = LP_GPIO_INPUT,
	[24] = LP_GPIO_OUT_LOW,
	[25] = LP_GPIO_OUT_HIGH,
	[26] = LP_GPIO_OUT_HIGH,
	[27] = LP_GPIO_INPUT,
	[28] = LP_GPIO_OUT_LOW,
	[29] = LP_GPIO_NATIVE,
	[30] = LP_GPIO_NATIVE,
	[31] = LP_GPIO_INPUT,

	/* ------- Bank 1: GPIO 32-63 ------- */
	[32] = LP_GPIO_NATIVE,                     /* CLKRUN# */
	[33] = LP_GPIO_NATIVE,
	[34] = LP_GPIO_NATIVE,
	[35] = LP_GPIO_NATIVE,
	[36] = LP_GPIO_NATIVE,                     /* SML0ALERT# */
	[37] = LP_GPIO_NATIVE,
	[38] = LP_GPIO_NATIVE,                     /* SUS_STAT# */
	[39] = LP_GPIO_NATIVE,
	[40] = LP_GPIO_NATIVE,                     /* USB_OC0# */
	[41] = LP_GPIO_NATIVE,                     /* USB_OC1# */
	[42] = LP_GPIO_NATIVE,                     /* USB_OC2# */
	[43] = LP_GPIO_NATIVE,                     /* USB_OC3# */
	[44] = LP_GPIO_INPUT,
	[45] = LP_GPIO_OUT_HIGH,
	[46] = {.conf0 = GPIO_MODE_GPIO | GPIO_DIR_OUTPUT | GPO_LEVEL_LOW,
		.owner = GPIO_OWNER_GPIO,
		.reset = GPIO_RESET_RSMRST},       /* GPO low + RSMRST */
	[47] = LP_GPIO_OUT_LOW,
	[48] = LP_GPIO_OUT_LOW,
	[49] = LP_GPIO_OUT_LOW,
	[50] = LP_GPIO_OUT_LOW,
	[51] = LP_GPIO_INPUT,
	[52] = LP_GPIO_INPUT,
	[53] = LP_GPIO_INPUT,
	[54] = LP_GPIO_INPUT,
	[55] = LP_GPIO_INPUT,
	[56] = LP_GPIO_OUT_LOW,
	[57] = LP_GPIO_OUT_LOW,
	[58] = LP_GPIO_OUT_LOW,
	[59] = LP_GPIO_OUT_LOW,
	[60] = LP_GPIO_NATIVE,
	[61] = LP_GPIO_NATIVE,
	[62] = LP_GPIO_NATIVE,
	[63] = LP_GPIO_NATIVE,

	/* ------- Bank 2: GPIO 64-94 ------- */
	[64] = LP_GPIO_NATIVE,
	[65] = LP_GPIO_NATIVE,
	[66] = LP_GPIO_INPUT,
	[67] = LP_GPIO_NATIVE,                     /* SD_D0 */
	[68] = LP_GPIO_NATIVE,
	[69] = LP_GPIO_NATIVE,                     /* SD_D2 */
	[70] = LP_GPIO_NATIVE,                     /* SD_D3 */
	[71] = LP_GPIO_NATIVE,                     /* MODPHY_EN */
	[72] = {.conf0 = GPIO_MODE_GPIO | GPIO_DIR_INPUT,
		.owner = GPIO_OWNER_ACPI},         /* ACPI event source */
	[73] = LP_GPIO_NATIVE,
	[74] = LP_GPIO_NATIVE,
	[75] = LP_GPIO_NATIVE,                     /* SD_WP */
	[76] = LP_GPIO_NATIVE,
	[77] = LP_GPIO_INPUT,
	[78] = LP_GPIO_INPUT,
	[79] = LP_GPIO_INPUT,
	[80] = LP_GPIO_INPUT,
	[81] = LP_GPIO_NATIVE,                     /* SPKR */
	[82] = LP_GPIO_NATIVE,
	[83] = LP_GPIO_NATIVE,
	[84] = LP_GPIO_NATIVE,
	[85] = LP_GPIO_NATIVE,
	[86] = LP_GPIO_INPUT,
	[87] = LP_GPIO_NATIVE,
	[88] = LP_GPIO_NATIVE,
	[89] = LP_GPIO_NATIVE,
	[90] = LP_GPIO_NATIVE,
	[91] = LP_GPIO_NATIVE,
	[92] = LP_GPIO_NATIVE,
	[93] = LP_GPIO_NATIVE,
	[94] = LP_GPIO_NATIVE,
	LP_GPIO_END
};
