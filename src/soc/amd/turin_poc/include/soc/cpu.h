/* SPDX-License-Identifier: GPL-2.0-only */

#ifndef AMD_TURIN_POC_CPU_H
#define AMD_TURIN_POC_CPU_H

#include <types.h>
#include <xPrfCpu.h>

#define TURIN_Ax_CPUID		CPUID_FROM_FMS(0x1a, 0x0, 0)
#define TURIN_Bx_CPUID		CPUID_FROM_FMS(0x1a, 0x1, 0)
#define TURIN_Cx_CPUID		CPUID_FROM_FMS(0x1a, 0x2, 0)

/* Ramstage only: call after successful fabric discovery and before MP init. */
enum cb_err turin_cpu_topology_init(void);

/* Reconcile started CPU devices with openSIL before ACPI table generation. */
enum cb_err turin_cpu_topology_validate_cpus(void);

/* Started CPU in ACPI UID order; NULL until reconciliation or outside the list. */
const XPRF_CPU_TOPOLOGY *turin_get_cpu_topology(unsigned int cpu_uid);

#endif /* AMD_TURIN_POC_CPU_H */
