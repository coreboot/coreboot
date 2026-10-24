/* SPDX-License-Identifier: GPL-2.0-only */

#include <acpi/acpi.h>
#include <device/device.h>
#include <soc/acpi.h>
#include <soc/cpu.h>
#include <soc/fabric.h>
#include <stdio.h>
#include <string.h>
#include <tests/test.h>
#include <xPrfFabricAcpi.h>

#define MAX_DOMAINS CONFIG_TURIN_MAX_NUMA_DOMAINS
#define MAX_RANGES CONFIG_TURIN_MAX_MEMORY_RANGES

static struct {
	uint32_t sockets, domains, phys_count, nps, cxl, max_domains;
	uint32_t reported_count, physical_count, memory_count, info_count;
	uint32_t reported[MAX_DOMAINS][3], physical[MAX_DOMAINS][4];
	uint32_t memory[MAX_RANGES][5], info[MAX_RANGES][3];
	uint8_t distances[MAX_DOMAINS * MAX_DOMAINS];
	bool ccx_as_numa, cpu_ready, allow_tables;
	size_t cpu_count;
	XPRF_CPU_TOPOLOGY cpus[CONFIG_MAX_CPUS];
	uint32_t cpu_domain[CONFIG_MAX_SOCKET][16];
	unsigned int failed_api, xlat_calls, errors;
} fixture;

static uint8_t table_buffer[128 * KiB] __aligned(16);
static acpi_xsdt_t xsdt;
static acpi_rsdp_t rsdp;
struct device dev_root;
const unsigned int asl_revision = 20260101;

void __noreturn die(const char *msg, ...)
{
	fail_msg("Unexpected fatal error: %s", msg);
	__builtin_unreachable();
}

int printk(int level, const char *fmt, ...)
{
	fixture.errors += level <= BIOS_ERR;
	return 0;
}

bool check_acpi_tables_write_limit(unsigned long current, size_t size)
{
	assert_true(current >= (uintptr_t)table_buffer);
	assert_true(current + size <= (uintptr_t)table_buffer + sizeof(table_buffer));
	return fixture.allow_tables;
}



unsigned int turin_get_socket_count(void)
{
	return fixture.sockets;
}


int get_cpu_count(void)
{
	return fixture.cpu_count;
}

const XPRF_CPU_TOPOLOGY *turin_get_cpu_topology(unsigned int uid)
{
	return fixture.cpu_ready && uid < fixture.cpu_count ? &fixture.cpus[uid] : NULL;
}

SIL_STATUS xPrfFabricAcpiGetDomainCounts(uint32_t *reported, uint32_t *physical,
				       uint32_t *nps, uint32_t *cxl, uint32_t *max,
				       bool *ccx_as_numa)
{
	*reported = fixture.domains;
	*physical = fixture.phys_count;
	*nps = fixture.nps;
	*cxl = fixture.cxl;
	*max = fixture.max_domains;
	*ccx_as_numa = fixture.ccx_as_numa;
	return fixture.failed_api == 1 ? SilNotFound : SilPass;
}

SIL_STATUS xPrfFabricAcpiGetReportedDomains(uint32_t max, uint32_t *count, uint32_t *buffer)
{
	assert_int_equal(max, MAX_DOMAINS);
	*count = fixture.reported_count;
	memcpy(buffer, fixture.reported, sizeof(fixture.reported));
	return fixture.failed_api == 2 ? SilUnsupported : SilPass;
}

SIL_STATUS xPrfFabricAcpiGetPhysicalDomains(uint32_t max, uint32_t *count, uint32_t *buffer)
{
	assert_int_equal(max, MAX_DOMAINS);
	*count = fixture.physical_count;
	memcpy(buffer, fixture.physical, sizeof(fixture.physical));
	return fixture.failed_api == 3 ? SilUnsupported : SilPass;
}

SIL_STATUS xPrfFabricAcpiDomainXlat(uint32_t socket, uint32_t die, uint32_t ccd,
				 uint32_t complex, uint32_t *domain)
{
	assert_true(socket < fixture.sockets);
	assert_int_equal(die, 0);
	assert_int_equal(complex, 0);
	assert_true(ccd < 16);
	*domain = fixture.cpu_domain[socket][ccd];
	fixture.xlat_calls++;
	return fixture.failed_api == 4 ? SilInvalidParameter : SilPass;
}

SIL_STATUS xPrfFabricAcpiGetMemoryEntries(uint32_t max, uint32_t *count, uint32_t *buffer,
					uint32_t *info_count, uint32_t *info_buffer)
{
	assert_int_equal(max, MAX_RANGES);
	*count = fixture.memory_count;
	*info_count = fixture.info_count;
	memcpy(buffer, fixture.memory, sizeof(fixture.memory));
	memcpy(info_buffer, fixture.info, sizeof(fixture.info));
	return fixture.failed_api == 5 ? SilOutOfBounds : SilPass;
}

SIL_STATUS xPrfFabricAcpiGetDistanceInfo(uint32_t count, uint32_t size, uint8_t *distance)
{
	assert_int_equal(count, fixture.domains);
	assert_int_equal(size, count * count);
	memcpy(distance, fixture.distances, size);
	return fixture.failed_api == 6 ? SilUnsupported : SilPass;
}


static void set_distances(void)
{
	for (uint32_t i = 0; i < fixture.domains; i++) {
		for (uint32_t j = 0; j < fixture.domains; j++)
			fixture.distances[i * fixture.domains + j] = i == j ? 10 : 28;
	}
}

static void add_memory(uint32_t domain, uint64_t base, uint64_t size, uint64_t capacity)
{
	uint32_t *entry = fixture.memory[fixture.memory_count++];
	uint32_t *info = fixture.info[fixture.info_count++];
	entry[0] = domain;
	entry[1] = base;
	entry[2] = base >> 32;
	entry[3] = size;
	entry[4] = size >> 32;
	info[0] = domain;
	info[1] = capacity;
	info[2] = capacity >> 32;
}

static int setup(void **state)
{
	memset(&fixture, 0, sizeof(fixture));
	memset(table_buffer, 0xa5, sizeof(table_buffer));
	memset(&xsdt, 0, sizeof(xsdt));
	memset(&rsdp, 0, sizeof(rsdp));
	rsdp.xsdt_address = (uintptr_t)&xsdt;
	fixture.allow_tables = true;
	fixture.sockets = CONFIG_MAX_SOCKET;
	fixture.domains = fixture.sockets;
	fixture.phys_count = fixture.domains;
	fixture.max_domains = fixture.domains;
	fixture.reported_count = fixture.domains;
	fixture.physical_count = fixture.domains;
	fixture.nps = 1;
	for (uint32_t socket = 0; socket < fixture.sockets; socket++) {
		/* PXM numbers deliberately differ from sockets on the 2P fixture. */
		const uint32_t domain = fixture.sockets - socket - 1;
		fixture.reported[domain][0] = 0;
		fixture.reported[domain][1] = 1U << socket;
		fixture.reported[domain][2] = domain;
		fixture.physical[domain][0] = 1U << (socket * 16);
		fixture.physical[domain][1] = 1;
		fixture.physical[domain][2] = 1U << domain;
		fixture.physical[domain][3] = UINT32_MAX;
		for (uint32_t ccd = 0; ccd < 2; ccd++) {
			fixture.cpu_domain[socket][ccd] = domain;
			for (uint32_t thread = 0; thread < 2; thread++) {
				fixture.cpus[fixture.cpu_count++] = (XPRF_CPU_TOPOLOGY) {
					.ApicId = socket * 0x1000 + ccd * 0x20 + thread,
					.Socket = socket, .Ccd = ccd, .Thread = thread,
				};
			}
		}
		add_memory(domain, socket * (16ULL << 40), (8ULL << 40) + 64 * KiB,
			   (8ULL << 40) + 128 * KiB);
	}
	set_distances();
	/* Force any previously published cache to be invalidated between cases. */
	assert_int_equal(turin_numa_init(), CB_ERR);
	fixture.cpu_ready = true;
	fixture.errors = 0;
	return 0;
}

static uint64_t join_words(uint32_t low, uint32_t high)
{
	return (uint64_t)high << 32 | low;
}

static void check_checksum(const acpi_header_t *header)
{
	uint8_t sum = 0;
	const uint8_t *bytes = (const void *)header;
	for (uint32_t i = 0; i < header->length; i++)
		sum += bytes[i];
	assert_int_equal(sum, 0);
}

static void verify_tables(void)
{
	const unsigned long end = turin_acpi_write_numa_tables((uintptr_t)table_buffer, &rsdp);
	const acpi_srat_t *srat = (const void *)(uintptr_t)xsdt.entry[0];
	const acpi_slit_t *slit = (const void *)(uintptr_t)xsdt.entry[1];
	assert_ptr_equal(srat, table_buffer);
	assert_non_null(slit);
	assert_int_equal(xsdt.entry[2], 0);
	assert_memory_equal(srat->header.signature, "SRAT", 4);
	assert_int_equal(srat->resv, 1);
	assert_int_equal(srat->resv1, 0);
	check_checksum(&srat->header);
	const acpi_srat_x2apic_t *cpu = (const void *)(srat + 1);
	for (size_t i = 0; i < fixture.cpu_count; i++, cpu++) {
		assert_int_equal(cpu->type, 2);
		assert_int_equal(cpu->length, sizeof(*cpu));
		assert_int_equal(cpu->x2apic_id, fixture.cpus[i].ApicId);
		assert_int_equal(cpu->proximity_domain,
			fixture.cpu_domain[fixture.cpus[i].Socket][fixture.cpus[i].Ccd]);
		assert_int_equal(cpu->flags, 1);
		assert_int_equal(cpu->reserved | cpu->reserved1 | cpu->clock_domain, 0);
	}
	const acpi_srat_mem_t *memory = (const void *)cpu;
	for (uint32_t i = 0; i < fixture.memory_count; i++) {
		const uint32_t *expected = fixture.memory[i];
		if (!expected[3] && !expected[4])
			continue;
		assert_int_equal(memory->type, ACPI_SRAT_STRUCTURE_MEM);
		assert_int_equal(memory->length, sizeof(*memory));
		assert_int_equal(memory->proximity_domain, expected[0]);
		assert_int_equal(join_words(memory->base_address_low, memory->base_address_high),
				 join_words(expected[1], expected[2]));
		assert_int_equal(join_words(memory->length_low, memory->length_high),
				 join_words(expected[3], expected[4]));
		assert_int_equal(memory->flags, ACPI_SRAT_MEMORY_ENABLED);
		assert_int_equal(memory->resv | memory->resv1 | memory->resv2[0] | memory->resv2[1], 0);
		memory++;
	}
	assert_int_equal((uintptr_t)memory - (uintptr_t)srat, srat->header.length);
	assert_memory_equal(slit->header.signature, "SLIT", 4);
	check_checksum(&slit->header);
	uint64_t count;
	memcpy(&count, slit + 1, sizeof(count));
	assert_int_equal(count, fixture.domains);
	assert_int_equal(slit->header.length, sizeof(*slit) + 8 + count * count);
	assert_memory_equal((const uint8_t *)(slit + 1) + 8, fixture.distances, count * count);
	assert_int_equal(end, ALIGN_UP((uintptr_t)slit + slit->header.length, 16));
}

static void assert_rejected(void)
{
	assert_int_equal(turin_numa_init(), CB_ERR);
	assert_true(fixture.errors > 0);
	assert_int_equal(xsdt.entry[0], 0);
	assert_int_equal(xsdt.entry[1], 0);
}

static void assert_tables_omitted(void)
{
	assert_int_equal(turin_acpi_write_numa_tables((uintptr_t)table_buffer, &rsdp),
			 (uintptr_t)table_buffer);
	for (size_t i = 0; i < sizeof(table_buffer); i++)
		assert_int_equal(table_buffer[i], 0xa5);
}


static void test_complete_tables_and_cache(void **state)
{
	assert_int_equal(turin_numa_init(), CB_SUCCESS);
	assert_int_equal(fixture.xlat_calls, fixture.cpu_count);
	verify_tables();
	assert_int_equal(fixture.xlat_calls, fixture.cpu_count);
	assert_int_equal(fixture.errors, 0);
}

static void test_zero_ranges_and_hoisted_capacity(void **state)
{
	add_memory(0, 100ULL << 40, 0, 0);
	/* Capacity may exceed published ranges and repeat a domain. */
	add_memory(0, 100ULL << 40, 2 * MiB, 4 * MiB);
	assert_int_equal(turin_numa_init(), CB_SUCCESS);
	verify_tables();
}

static void test_provider_failure_is_atomic(void **state)
{
	for (unsigned int api = 1; api <= 6; api++) {
		setup(state);
		fixture.failed_api = api;
		assert_rejected();
		assert_tables_omitted();
		assert_int_equal(xsdt.entry[0], 0);
	}
}

static void test_count_limits_and_consistency(void **state)
{
	fixture.domains = MAX_DOMAINS + 1;
	assert_rejected();
	setup(state);
	fixture.domains = 0;
	assert_rejected();
	setup(state);
	fixture.max_domains = fixture.domains - 1;
	assert_rejected();
	setup(state);
	fixture.reported_count++;
	assert_rejected();
	setup(state);
	fixture.physical_count++;
	assert_rejected();
	setup(state);
	fixture.phys_count = fixture.domains + 1;
	assert_rejected();
	setup(state);
	fixture.nps = 3;
	assert_rejected();
	setup(state);
	fixture.cxl = 1;
	assert_rejected();
	setup(state);
	fixture.memory_count = MAX_RANGES + 1;
	assert_rejected();
	setup(state);
	fixture.info_count = MAX_RANGES + 1;
	assert_rejected();
}

static void test_invalid_domain_metadata(void **state)
{
	fixture.reported[0][0] = 3;
	assert_rejected();
	setup(state);
	fixture.reported[0][1] = 1U << fixture.sockets;
	assert_rejected();
	setup(state);
	fixture.reported[0][1] = 0;
	assert_rejected();
	setup(state);
	fixture.reported[0][2] = fixture.phys_count;
	assert_rejected();
	setup(state);
	fixture.physical[0][1]++;
	assert_rejected();
	setup(state);
	fixture.physical[0][2] ^= 1;
	assert_rejected();
	setup(state);
	fixture.physical[0][0] = 0;
	assert_rejected();
}

static void test_cpu_affinity_requires_reconciled_map(void **state)
{
	fixture.cpu_ready = false;
	assert_rejected();
	setup(state);
	fixture.cpu_count = 0;
	assert_rejected();
	setup(state);
	fixture.cpu_count = CONFIG_MAX_CPUS + 1;
	assert_rejected();
	setup(state);
	fixture.cpu_domain[0][0] = fixture.domains;
	assert_rejected();
	setup(state);
	fixture.cpus[0].Socket = fixture.sockets;
	assert_rejected();
}

static void test_invalid_memory_ranges(void **state)
{
	fixture.memory[0][0] = fixture.domains;
	assert_rejected();
	setup(state);
	fixture.info[0][0] = fixture.domains;
	assert_rejected();
	setup(state);
	add_memory(0, 64 * KiB, 2 * MiB, 2 * MiB);
	assert_rejected();
	setup(state);
	add_memory(0, UINT64_MAX - MiB, 2 * MiB, 2 * MiB);
	assert_rejected();
	setup(state);
	fixture.info[0][1] = 0;
	fixture.info[0][2] = 0;
	assert_rejected();
	setup(state);
	add_memory(fixture.info[0][0], 100ULL << 40, 0, UINT64_MAX);
	assert_rejected();
	setup(state);
	for (uint32_t i = 0; i < fixture.memory_count; i++) {
		fixture.memory[i][3] = 0;
		fixture.memory[i][4] = 0;
	}
	assert_rejected();
}

static void test_distances_and_publication_capacity(void **state)
{
	fixture.distances[0] = 11;
	assert_rejected();
	setup(state);
	fixture.allow_tables = false;
	assert_tables_omitted();
	assert_int_equal(xsdt.entry[0], 0);
	setup(state);
	for (size_t i = 0; i < ARRAY_SIZE(xsdt.entry) - 1; i++)
		xsdt.entry[i] = 0x1000 + i * 0x100;
	assert_tables_omitted();
	assert_int_equal(xsdt.entry[ARRAY_SIZE(xsdt.entry) - 1], 0);
}




static void test_failed_retry_cannot_reuse_snapshot(void **state)
{
	assert_int_equal(turin_numa_init(), CB_SUCCESS);
	fixture.failed_api = 5;
	assert_rejected();
	assert_tables_omitted();
	assert_int_equal(xsdt.entry[0], 0);
}

#if CONFIG_MAX_SOCKET == 2
static void test_nps0_interleaved_socket_affinity(void **state)
{
	fixture.nps = 0;
	fixture.domains = fixture.reported_count = 1;
	fixture.phys_count = fixture.physical_count = 1;
	fixture.reported[0][1] = 3;
	fixture.reported[0][2] = 0;
	fixture.physical[0][0] = 0x10001;
	fixture.physical[0][1] = fixture.physical[0][2] = 1;
	for (unsigned int i = 0; i < 2; i++) {
		fixture.cpu_domain[i][0] = fixture.cpu_domain[i][1] = 0;
		fixture.memory[i][0] = fixture.info[i][0] = 0;
	}
	set_distances();
	assert_int_equal(turin_numa_init(), CB_SUCCESS);
	verify_tables();
}

static void test_ambiguous_affinity_and_asymmetric_distances(void **state)
{
	fixture.ccx_as_numa = true;
	fixture.phys_count = fixture.physical_count = 1;
	fixture.physical[0][0] = 0x10001;
	fixture.physical[0][1] = 2;
	fixture.physical[0][2] = 3;
	fixture.reported[0][1] = fixture.reported[1][1] = 3;
	fixture.reported[0][2] = fixture.reported[1][2] = 0;
	fixture.distances[1] = 255;
	fixture.distances[2] = 12;
	assert_int_equal(turin_numa_init(), CB_SUCCESS);
	verify_tables();

}

static void test_cross_socket_mismatch_and_bad_remote_distance(void **state)
{
	fixture.cpu_domain[0][0] = 0;
	assert_rejected();
	setup(state);
	fixture.physical[1][0] = fixture.physical[0][0];
	assert_rejected();
	setup(state);
	fixture.distances[1] = 10;
	assert_rejected();
}
#endif

static void test_nps2_and_nps4(void **state)
{
	for (unsigned int nps = 2; nps <= 4; nps *= 2) {
		setup(state);
		fixture.nps = nps;
		fixture.domains = fixture.phys_count = fixture.max_domains = fixture.sockets * nps;
		fixture.reported_count = fixture.physical_count = fixture.domains;
		fixture.cpu_count = fixture.memory_count = fixture.info_count = 0;
		memset(fixture.physical, 0, sizeof(fixture.physical));
		for (unsigned int socket = 0; socket < fixture.sockets; socket++) {
			for (unsigned int part = 0; part < nps; part++) {
				const unsigned int domain = socket * nps + part;
				fixture.reported[domain][0] = 0;
				fixture.reported[domain][1] = 1U << socket;
				fixture.reported[domain][2] = domain;
				fixture.physical[domain][0] = 1U << (socket * 16 + part);
				fixture.physical[domain][1] = 1;
				fixture.physical[domain][2] = 1U << domain;
				fixture.cpu_domain[socket][part] = domain;
				fixture.cpus[fixture.cpu_count++] = (XPRF_CPU_TOPOLOGY) {
					.ApicId = socket * 0x1000 + part * 0x20,
					.Socket = socket, .Ccd = part,
				};
				add_memory(domain, domain * (64ULL << 30), 64ULL << 30,
					   64ULL << 30);
			}
		}
		set_distances();
		assert_int_equal(turin_numa_init(), CB_SUCCESS);
		verify_tables();
	}
}

int main(void)
{
	const struct CMUnitTest tests[] = {
		cmocka_unit_test_setup(test_nps2_and_nps4, setup),
		cmocka_unit_test_setup(test_complete_tables_and_cache, setup),
		cmocka_unit_test_setup(test_zero_ranges_and_hoisted_capacity, setup),
		cmocka_unit_test_setup(test_provider_failure_is_atomic, setup),
		cmocka_unit_test_setup(test_count_limits_and_consistency, setup),
		cmocka_unit_test_setup(test_invalid_domain_metadata, setup),
		cmocka_unit_test_setup(test_cpu_affinity_requires_reconciled_map, setup),
		cmocka_unit_test_setup(test_invalid_memory_ranges, setup),
		cmocka_unit_test_setup(test_distances_and_publication_capacity, setup),
		cmocka_unit_test_setup(test_failed_retry_cannot_reuse_snapshot, setup),
#if CONFIG_MAX_SOCKET == 2
		cmocka_unit_test_setup(test_nps0_interleaved_socket_affinity, setup),
		cmocka_unit_test_setup(test_ambiguous_affinity_and_asymmetric_distances, setup),
		cmocka_unit_test_setup(test_cross_socket_mismatch_and_bad_remote_distance, setup),
#endif
	};
	return cb_run_group_tests(tests, NULL, NULL);
}
