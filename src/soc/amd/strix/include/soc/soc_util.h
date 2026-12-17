/* SPDX-License-Identifier: GPL-2.0-only */

#ifndef AMD_STRIX_SOC_UTIL_H
#define AMD_STRIX_SOC_UTIL_H

enum soc_type {
	SOC_STRIX,
	SOC_KRACKAN2E,
	SOC_UNKNOWN,
};

enum soc_type get_soc_type(void);

#endif /* AMD_STRIX_SOC_UTIL_H */
