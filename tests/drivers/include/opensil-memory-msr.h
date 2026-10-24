/* SPDX-License-Identifier: GPL-2.0-only */

#ifndef TEST_OPENSIL_MEMORY_MSR_H
#define TEST_OPENSIL_MEMORY_MSR_H

#include <cpu/x86/msr_access.h>

msr_t opensil_memory_rdmsr(unsigned int index);
#define rdmsr opensil_memory_rdmsr

#endif
