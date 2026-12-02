/* SPDX-License-Identifier: GPL-2.0-only */

#undef SUPERIO_DEV
#undef SUPERIO_PNP_BASE
#undef IT8786E_SHOW_UARTA
#define SUPERIO_DEV		SIO0
#define SUPERIO_PNP_BASE	0x2e
#define IT8786E_SHOW_UARTA

#include <superio/ite/it8786e/acpi/superio.asl>
