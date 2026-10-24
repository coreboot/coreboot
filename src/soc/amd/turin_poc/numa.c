/* SPDX-License-Identifier: GPL-2.0-only */

#include <acpi/acpi.h>
#include <amdblocks/cpu.h>
#include <console/console.h>
#include <soc/acpi.h>
#include <soc/cpu.h>
#include <soc/fabric.h>
#include <string.h>
#include <xPrfFabricAcpi.h>

#define MAX_DOMAINS CONFIG_TURIN_MAX_NUMA_DOMAINS
#define MAX_MEM_RANGES CONFIG_TURIN_MAX_MEMORY_RANGES

/* Public xPRF tuple layouts, independent of the provider's private structures. */
enum { DOMAIN_TYPE, DOMAIN_SOCKET_MAP, DOMAIN_PHYSICAL, DOMAIN_WORDS };
enum { PHYS_CS_MAP, PHYS_SHARING_COUNT, PHYS_SHARING_MAP, PHYS_EXTEND, PHYS_WORDS };
enum { MEM_DOMAIN, MEM_BASE_LOW, MEM_BASE_HIGH, MEM_SIZE_LOW, MEM_SIZE_HIGH, MEM_WORDS };
enum { INFO_DOMAIN, INFO_SIZE_LOW, INFO_SIZE_HIGH, INFO_WORDS };
enum { NUMA_DRAM, NUMA_SLINK, NUMA_CXL };

_Static_assert(MAX_DOMAINS > 0 && MAX_DOMAINS <= 256, "Invalid Turin NUMA domain limit");
_Static_assert(MAX_MEM_RANGES > 0 && MAX_MEM_RANGES <= 4096,
	       "Invalid Turin NUMA memory range limit");

static struct {
	bool ready;
	uint32_t domain_count, cpu_count, memory_count;
	struct {
		uint32_t apic, domain;
	} cpus[CONFIG_MAX_CPUS];
	struct {
		uint64_t base, size;
		uint32_t domain;
	} memory[MAX_MEM_RANGES];
	uint8_t distance[MAX_DOMAINS * MAX_DOMAINS];
} numa;

/* Bounded work space: large topologies must not consume the firmware stack. */
static uint32_t reported[MAX_DOMAINS][DOMAIN_WORDS];
static uint32_t physical[MAX_DOMAINS][PHYS_WORDS];
static uint32_t memory_entries[MAX_MEM_RANGES][MEM_WORDS];
static uint32_t memory_infos[MAX_MEM_RANGES][INFO_WORDS];
static uint64_t range_totals[MAX_DOMAINS], info_totals[MAX_DOMAINS];

static enum cb_err read_domains(void)
{
	uint32_t domains = 0, phys = 0, nps = 0, cxl = 0, max_domains = 0;
	uint32_t count = 0, cxl_domains = 0;
	const unsigned int sockets = turin_get_socket_count();
	bool ccx_as_numa = false;

	if (!sockets || sockets > CONFIG_MAX_SOCKET ||
	    xPrfFabricAcpiGetDomainCounts(&domains, &phys, &nps, &cxl, &max_domains,
					 &ccx_as_numa) != SilPass ||
	    !domains || domains > MAX_DOMAINS || !phys || phys > domains || cxl > phys ||
	    max_domains < domains || (nps != 0 && nps != 1 && nps != 2 && nps != 4) ||
	    (!nps && sockets != 2) || (!ccx_as_numa && domains != phys)) {
		printk(BIOS_ERR, "Turin NUMA: invalid counts (%u reported, %u physical, "
		       "%u NPS, %u CXL, %u maximum); host domain limit %u\n",
		       domains, phys, nps, cxl, max_domains, MAX_DOMAINS);
		return CB_ERR;
	}
	if (xPrfFabricAcpiGetReportedDomains(MAX_DOMAINS, &count, &reported[0][0]) != SilPass ||
	    count != domains ||
	    xPrfFabricAcpiGetPhysicalDomains(MAX_DOMAINS, &count, &physical[0][0]) != SilPass ||
	    count != phys) {
		printk(BIOS_ERR, "Turin NUMA: inconsistent domain lists\n");
		return CB_ERR;
	}

	const uint32_t socket_mask = (1U << sockets) - 1;
	for (uint32_t i = 0; i < domains; i++) {
		if (reported[i][DOMAIN_TYPE] > NUMA_CXL || !reported[i][DOMAIN_SOCKET_MAP] ||
		    (reported[i][DOMAIN_SOCKET_MAP] & ~socket_mask) ||
		    reported[i][DOMAIN_PHYSICAL] >= phys) {
			printk(BIOS_ERR, "Turin NUMA: invalid reported domain %u\n", i);
			return CB_ERR;
		}
		cxl_domains += reported[i][DOMAIN_TYPE] == NUMA_CXL;
	}
	if (cxl_domains != cxl) {
		printk(BIOS_ERR, "Turin NUMA: inconsistent CXL domain count\n");
		return CB_ERR;
	}
	for (uint32_t i = 0; i < phys; i++) {
		uint32_t sharing = 0, sharing_map = 0;
		for (uint32_t j = 0; j < domains; j++) {
			if (reported[j][DOMAIN_PHYSICAL] != i)
				continue;
			sharing++;
			if (j < 32)
				sharing_map |= 1U << j;
		}
		/* The provider's legacy sharing bitmap has only 32 bits. Use the
		 * complete reported-domain list to count sharing on larger systems.
		 */
		if (!physical[i][PHYS_CS_MAP] || !sharing ||
		    sharing != physical[i][PHYS_SHARING_COUNT] ||
		    (domains <= 32 && sharing_map != physical[i][PHYS_SHARING_MAP])) {
			printk(BIOS_ERR, "Turin NUMA: invalid physical domain %u\n", i);
			return CB_ERR;
		}
		for (uint32_t j = 0; j < i; j++) {
			if (physical[i][PHYS_CS_MAP] & physical[j][PHYS_CS_MAP]) {
				printk(BIOS_ERR, "Turin NUMA: overlapping physical domains %u/%u\n",
				       i, j);
				return CB_ERR;
			}
		}
	}
	printk(BIOS_INFO, "Turin NUMA: NPS%u, %u sockets, CCX domains %s\n",
	       nps, sockets, ccx_as_numa ? "enabled" : "disabled");
	numa.domain_count = domains;
	return CB_SUCCESS;
}

static enum cb_err read_cpus(void)
{
	const unsigned int count = get_cpu_count();

	/* This accessor publishes only the exact set reconciled after MP startup. */
	if (!count || count > ARRAY_SIZE(numa.cpus)) {
		printk(BIOS_ERR, "Turin NUMA: CPU startup has no reconciled topology\n");
		return CB_ERR;
	}
	for (size_t i = 0; i < count; i++) {
		const XPRF_CPU_TOPOLOGY *cpu = turin_get_cpu_topology(i);
		if (!cpu) {
			printk(BIOS_ERR, "Turin NUMA: missing started CPU %zu\n", i);
			return CB_ERR;
		}
		uint32_t domain = UINT32_MAX;
		SIL_STATUS status = SilInvalidParameter;

		if (cpu->Socket < turin_get_socket_count())
			status = xPrfFabricAcpiDomainXlat(cpu->Socket, cpu->Die,
							 cpu->Ccd, cpu->Complex, &domain);
		if (status != SilPass ||
		    domain >= numa.domain_count || reported[domain][DOMAIN_TYPE] != NUMA_DRAM ||
		    !(reported[domain][DOMAIN_SOCKET_MAP] & (1U << cpu->Socket))) {
			printk(BIOS_ERR, "Turin NUMA: invalid affinity for APIC %#x "
			       "(socket %u die %u CCD %u CCX %u, status %u, domain %u/%u)\n",
			       cpu->ApicId, cpu->Socket, cpu->Die, cpu->Ccd,
			       cpu->Complex, status, domain, numa.domain_count);
			return CB_ERR;
		}
		numa.cpus[i].apic = cpu->ApicId;
		numa.cpus[i].domain = domain;
	}
	numa.cpu_count = count;
	return CB_SUCCESS;
}

static uint64_t join_words(uint32_t low, uint32_t high)
{
	return (uint64_t)high << 32 | low;
}

static enum cb_err read_memory(void)
{
	uint32_t entries = 0, infos = 0;

	if (xPrfFabricAcpiGetMemoryEntries(MAX_MEM_RANGES, &entries, &memory_entries[0][0],
					 &infos, &memory_infos[0][0]) != SilPass ||
	    !entries || entries > MAX_MEM_RANGES || !infos || infos > MAX_MEM_RANGES) {
		printk(BIOS_ERR, "Turin NUMA: invalid memory counts %u/%u; host range limit %u\n",
		       entries, infos, MAX_MEM_RANGES);
		return CB_ERR;
	}
	memset(range_totals, 0, sizeof(range_totals));
	memset(info_totals, 0, sizeof(info_totals));
	for (uint32_t i = 0; i < infos; i++) {
		const uint32_t *info = memory_infos[i];
		const uint32_t domain = info[INFO_DOMAIN];
		const uint64_t size = join_words(info[INFO_SIZE_LOW], info[INFO_SIZE_HIGH]);

		if (domain >= numa.domain_count || size > UINT64_MAX - info_totals[domain]) {
			printk(BIOS_ERR, "Turin NUMA: invalid memory capacity entry %u\n", i);
			return CB_ERR;
		}
		/* Hoists can produce several capacity entries for the same domain. */
		info_totals[domain] += size;
	}
	for (uint32_t i = 0; i < entries; i++) {
		const uint32_t *entry = memory_entries[i];
		const uint32_t domain = entry[MEM_DOMAIN];
		/* Public base/size tuples are already bytes, including the high words. */
		const uint64_t base = join_words(entry[MEM_BASE_LOW], entry[MEM_BASE_HIGH]);
		const uint64_t size = join_words(entry[MEM_SIZE_LOW], entry[MEM_SIZE_HIGH]);

		if (domain >= numa.domain_count || size > UINT64_MAX - base ||
		    size > UINT64_MAX - range_totals[domain]) {
			printk(BIOS_ERR, "Turin NUMA: invalid memory range %u\n", i);
			return CB_ERR;
		}
		/* Splitting a small region among CCXs can yield empty trailing tuples. */
		if (!size)
			continue;
		for (uint32_t j = 0; j < numa.memory_count; j++) {
			if (base < numa.memory[j].base + numa.memory[j].size &&
			    numa.memory[j].base < base + size) {
				printk(BIOS_ERR, "Turin NUMA: overlapping memory ranges at entry %u\n", i);
				return CB_ERR;
			}
		}
		numa.memory[numa.memory_count].base = base;
		numa.memory[numa.memory_count].size = size;
		numa.memory[numa.memory_count++].domain = domain;
		range_totals[domain] += size;
	}
	if (!numa.memory_count) {
		printk(BIOS_ERR, "Turin NUMA: no nonempty memory ranges\n");
		return CB_ERR;
	}
	for (uint32_t i = 0; i < numa.domain_count; i++) {
		/* Lost/hoisted memory is included in capacity, but not in SRAT ranges. */
		if (range_totals[i] > info_totals[i]) {
			printk(BIOS_ERR, "Turin NUMA: ranges exceed domain %u capacity\n", i);
			return CB_ERR;
		}
	}
	return CB_SUCCESS;
}

static enum cb_err read_distances(void)
{
	const uint32_t count = numa.domain_count;

	if (xPrfFabricAcpiGetDistanceInfo(count, count * count, numa.distance) != SilPass) {
		printk(BIOS_ERR, "Turin NUMA: distance query failed\n");
		return CB_ERR;
	}
	for (uint32_t i = 0; i < count; i++) {
		for (uint32_t j = 0; j < count; j++) {
			const uint8_t distance = numa.distance[i * count + j];
			/* 255 is unreachable; the provider can describe asymmetric links. */
			if ((i == j && distance != 10) || (i != j && distance <= 10)) {
				printk(BIOS_ERR, "Turin NUMA: invalid distance %u at %u/%u\n",
				       distance, i, j);
				return CB_ERR;
			}
		}
	}
	return CB_SUCCESS;
}

enum cb_err turin_numa_init(void)
{
	memset(&numa, 0, sizeof(numa));
	if (read_domains() != CB_SUCCESS || read_cpus() != CB_SUCCESS ||
	    read_memory() != CB_SUCCESS || read_distances() != CB_SUCCESS) {
		/* A failed retry cannot leave an older or partially filled snapshot published. */
		memset(&numa, 0, sizeof(numa));
		return CB_ERR;
	}
	numa.ready = true;
	printk(BIOS_INFO, "Turin NUMA: %u domains, %u CPUs, %u memory ranges\n",
	       numa.domain_count, numa.cpu_count, numa.memory_count);
	return CB_SUCCESS;
}

static bool numa_available(void)
{
	/* ACPI runs after BS_DEV_INIT exit, when MP reconciliation is complete. */
	if (!numa.ready && turin_numa_init() != CB_SUCCESS) {
		printk(BIOS_ERR, "Turin: omitting unavailable NUMA topology\n");
		return false;
	}
	return true;
}

static unsigned long fill_srat(unsigned long current)
{
	for (uint32_t i = 0; i < numa.cpu_count; i++) {
		current += acpi_create_srat_x2apic((void *)current, numa.cpus[i].domain,
						  numa.cpus[i].apic);
	}
	for (uint32_t i = 0; i < numa.memory_count; i++) {
		acpi_srat_mem_t *entry = (void *)current;
		memset(entry, 0, sizeof(*entry));
		entry->type = ACPI_SRAT_STRUCTURE_MEM;
		entry->length = sizeof(*entry);
		entry->proximity_domain = numa.memory[i].domain;
		entry->base_address_low = numa.memory[i].base;
		entry->base_address_high = numa.memory[i].base >> 32;
		entry->length_low = numa.memory[i].size;
		entry->length_high = numa.memory[i].size >> 32;
		entry->flags = ACPI_SRAT_MEMORY_ENABLED;
		current += sizeof(*entry);
	}
	return current;
}

static unsigned long fill_slit(unsigned long current)
{
	const uint64_t count = numa.domain_count;
	memcpy((void *)current, &count, sizeof(count));
	current += sizeof(count);
	memcpy((void *)current, numa.distance, count * count);
	return current + count * count;
}

unsigned long turin_acpi_write_numa_tables(unsigned long current, struct acpi_rsdp *rsdp)
{
	const unsigned long start = current;

	if (!numa_available())
		return start;
	if (!rsdp || !rsdp->xsdt_address) {
		printk(BIOS_ERR, "Turin NUMA: missing XSDT, omitting SRAT and SLIT\n");
		return start;
	}
	const acpi_xsdt_t *xsdt = (void *)(uintptr_t)rsdp->xsdt_address;
	unsigned int free_entries = 0;
	for (size_t i = 0; i < ARRAY_SIZE(xsdt->entry); i++)
		free_entries += xsdt->entry[i] == 0;
	if (free_entries < 2) {
		printk(BIOS_ERR, "Turin NUMA: no XSDT space for SRAT and SLIT\n");
		return start;
	}

	const size_t srat_size = sizeof(acpi_srat_t) + numa.cpu_count * sizeof(acpi_srat_x2apic_t) +
		numa.memory_count * sizeof(acpi_srat_mem_t);
	const size_t slit_size = sizeof(acpi_slit_t) + sizeof(uint64_t) +
		numa.domain_count * numa.domain_count;
	current = acpi_align_current(current);
	const unsigned long slit_start = acpi_align_current(current + srat_size);
	const unsigned long end = acpi_align_current(slit_start + slit_size);
	if (end < current || !check_acpi_tables_write_limit(current, end - current)) {
		printk(BIOS_ERR, "Turin NUMA: insufficient ACPI table storage\n");
		return start;
	}
	acpi_srat_t *srat = (void *)current;
	acpi_create_srat(srat, fill_srat);
	if (srat->header.length != srat_size) {
		printk(BIOS_ERR, "Turin NUMA: incomplete SRAT, omitting NUMA tables\n");
		return start;
	}
	acpi_slit_t *slit = (void *)slit_start;
	acpi_create_slit(slit, fill_slit);
	if (slit->header.length != slit_size) {
		printk(BIOS_ERR, "Turin NUMA: incomplete SLIT, omitting NUMA tables\n");
		return start;
	}

	/* Register neither table until the entire snapshot and both tables are valid. */
	acpi_add_table(rsdp, srat);
	acpi_add_table(rsdp, slit);
	return end;
}
