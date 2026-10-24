/* SPDX-License-Identifier: GPL-2.0-only */

#include <acpi/acpi.h>
#include <amdblocks/cpu.h>
#include <bootstate.h>
#include <console/console.h>
#include <cpu/cpu.h>
#include <device/device.h>
#include <smbios.h>
#include <soc/cpu.h>
#include <soc/fabric.h>
#include <xPrfCpu.h>

/* Coordinate bounds of Turin's APOB logical-to-physical map. */
#define TURIN_MAX_CCDS		16
#define TURIN_MAX_COMPLEXES	1
#define TURIN_MAX_CORES		16
#define TURIN_MAX_THREADS	2

static XPRF_CPU_TOPOLOGY cpu_topology[CONFIG_MAX_CPUS];
static unsigned int cpu_count;
static bool topology_verified;
static bool startup_complete;
static size_t started_count;
static uint32_t started_apics[CONFIG_MAX_CPUS];

static bool same_logical_cpu(const XPRF_CPU_TOPOLOGY *a, const XPRF_CPU_TOPOLOGY *b)
{
	return a->Socket == b->Socket && a->Die == b->Die && a->Ccd == b->Ccd &&
		a->Complex == b->Complex && a->Core == b->Core && a->Thread == b->Thread;
}

enum cb_err turin_cpu_topology_init(void)
{
	bool sockets_seen[CONFIG_MAX_SOCKET] = {false};
	const unsigned int sockets = turin_get_socket_count();
	uint32_t count = 0;

	cpu_count = 0;
	started_count = 0;
	startup_complete = false;
	topology_verified = false;
	if (!sockets || sockets > CONFIG_MAX_SOCKET)
		return CB_ERR;

	SIL_STATUS status = xPrfGetEnabledCpuTopology(ARRAY_SIZE(cpu_topology), &count,
						   cpu_topology);
	if (status != SilPass || !count || count > ARRAY_SIZE(cpu_topology)) {
		printk(BIOS_ERR, "Turin CPU topology: openSIL status %u, count %u\n",
		       status, count);
		return CB_ERR;
	}

	for (unsigned int i = 0; i < count; i++) {
		const XPRF_CPU_TOPOLOGY *cpu = &cpu_topology[i];
		if (cpu->Socket >= sockets || cpu->Die != 0 || cpu->Ccd >= TURIN_MAX_CCDS ||
		    cpu->Complex >= TURIN_MAX_COMPLEXES || cpu->Core >= TURIN_MAX_CORES ||
		    cpu->Thread >= TURIN_MAX_THREADS || cpu->ApicId == UINT32_MAX) {
			printk(BIOS_ERR, "Turin CPU topology: invalid record %u\n", i);
			return CB_ERR;
		}
		for (unsigned int previous = 0; previous < i; previous++) {
			if (cpu->ApicId == cpu_topology[previous].ApicId ||
			    same_logical_cpu(cpu, &cpu_topology[previous])) {
				printk(BIOS_ERR, "Turin CPU topology: duplicate record %u\n", i);
				return CB_ERR;
			}
		}
		sockets_seen[cpu->Socket] = true;
	}
	for (unsigned int socket = 0; socket < sockets; socket++) {
		if (!sockets_seen[socket]) {
			printk(BIOS_ERR, "Turin CPU topology: no CPUs on socket %u\n", socket);
			return CB_ERR;
		}
	}

	cpu_count = count;
	printk(BIOS_INFO, "Turin: %u enabled CPUs across %u sockets\n", count, sockets);
	return CB_SUCCESS;
}

/* Before BS_DEV_INIT exit, use the discovered count for MP startup, or
 * the boot package's CPUID count if discovery failed. Afterwards, publish
 * the MADT count, even when startup reconciliation failed.
 */
int soc_get_cpu_count(void)
{
	if (startup_complete)
		return started_count;
	return cpu_count ? cpu_count : MIN(get_cpu_count_from_cpuid(), CONFIG_MAX_CPUS);
}

unsigned int smbios_soc_get_max_sockets(void)
{
	return MAX(turin_get_socket_count(), 1);
}

static const XPRF_CPU_TOPOLOGY *cpu_topology_by_apic_id(uint32_t apic_id)
{
	for (unsigned int i = 0; i < cpu_count; i++) {
		if (cpu_topology[i].ApicId == apic_id)
			return &cpu_topology[i];
	}
	return NULL;
}

static enum cb_err validate_cpu_devices(void)
{
	for (const struct device *dev = all_devices; dev; dev = dev->next) {
		if (!is_enabled_cpu(dev))
			continue;
		const XPRF_CPU_TOPOLOGY *cpu = cpu_topology_by_apic_id(dev->path.apic.apic_id);
		if (!cpu) {
			printk(BIOS_ERR, "Turin: started APIC ID %#x is absent from topology\n",
			       dev->path.apic.apic_id);
			return CB_ERR;
		}
		if (dev->path.apic.thread_id != cpu->Thread ||
		    dev->path.apic.package_id != cpu->Socket) {
			printk(BIOS_ERR, "Turin: started APIC ID %#x topology does not match openSIL\n",
			       dev->path.apic.apic_id);
			return CB_ERR;
		}
	}
	return CB_SUCCESS;
}

enum cb_err turin_cpu_topology_validate_cpus(void)
{
	topology_verified = false;
	const enum cb_err status = cpu_count ? validate_cpu_devices() : CB_ERR;
	const size_t enabled_count = dev_count_cpu();

	startup_complete = true;
	started_count = acpi_get_cpu_apic_ids(started_apics, ARRAY_SIZE(started_apics));
	if (status != CB_SUCCESS || !started_count || started_count != enabled_count)
		return CB_ERR;

	if (started_count != cpu_count)
		printk(BIOS_WARNING, "Turin: %zu of %u CPUs completed startup\n",
		       started_count, cpu_count);

	topology_verified = true;
	return CB_SUCCESS;
}

const XPRF_CPU_TOPOLOGY *turin_get_cpu_topology(unsigned int cpu_uid)
{
	if (!topology_verified || cpu_uid >= started_count)
		return NULL;
	return cpu_topology_by_apic_id(started_apics[cpu_uid]);
}

static void verify_started_cpus(void *unused)
{
	if (turin_cpu_topology_validate_cpus() != CB_SUCCESS)
		printk(BIOS_ERR, "Turin: unable to reconcile started CPU topology\n");
}

BOOT_STATE_INIT_ENTRY(BS_DEV_INIT, BS_ON_EXIT, verify_started_cpus, NULL);

static struct device_operations cpu_dev_ops = {
	.init = amd_cpu_init,
};

static struct cpu_device_id cpu_table[] = {
	{ X86_VENDOR_AMD, TURIN_Ax_CPUID, CPUID_ALL_STEPPINGS_MASK },
	{ X86_VENDOR_AMD, TURIN_Bx_CPUID, CPUID_ALL_STEPPINGS_MASK },
	{ X86_VENDOR_AMD, TURIN_Cx_CPUID, CPUID_ALL_STEPPINGS_MASK },
	CPU_TABLE_END
};

static const struct cpu_driver model_19 __cpu_driver = {
	.ops      = &cpu_dev_ops,
	.id_table = cpu_table,
};
