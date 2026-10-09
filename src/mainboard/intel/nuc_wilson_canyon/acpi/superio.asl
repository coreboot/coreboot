/* SPDX-License-Identifier: GPL-2.0-only */

#undef SUPERIO_DEV
#undef SUPERIO_PNP_BASE
#define SUPERIO_DEV		SIO0
#define SUPERIO_PNP_BASE	0x4e

#define NCT6776_SHOW_HWM	1
#define NCT6776_SHOW_GPIO	1

#if CONFIG(NUC_WILSON_CANYON_ENABLE_CIR)
#define NCT6776_SHOW_CIR	1
#endif

#include <superio/nuvoton/nct6776/acpi/superio.asl>
