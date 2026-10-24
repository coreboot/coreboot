/* SPDX-License-Identifier: GPL-2.0-only */

#include <acpi/acpigen.h>
#include <amdblocks/cpu.h>
#include <cpu/amd/msr.h>
#include <cpu/cpu.h>
#include <device/device.h>
#include <smbios.h>
#include <soc/cpu.h>
#include <soc/fabric.h>
#include <soc/msr.h>
#include <string.h>
#include <tests/test.h>
#include <xPrfCpu.h>

static XPRF_CPU_TOPOLOGY opensil_cpus[CONFIG_MAX_CPUS + 1];
static uint32_t opensil_count;
static unsigned int sockets;
static unsigned int opensil_calls;
static SIL_STATUS opensil_status;
static struct device cpus[CONFIG_MAX_CPUS + 1];
static struct device cluster;
static struct bus cpu_bus;
struct device dev_root;
static uint8_t madt_buffer[64 * KiB], aml_buffer[MiB];

unsigned int get_threads_per_core(void)
{
	return 2;
}

int get_cpu_count_from_cpuid(void)
{
	return 8;
}

void __noreturn die(const char *msg, ...)
{
	fail_msg("Unexpected fatal error: %s", msg);
	__builtin_unreachable();
}

int printk(int level, const char *fmt, ...)
{
	return 0;
}

uintptr_t cpu_get_lapic_addr(void)
{
	return 0xfee00000;
}

msr_t turin_test_rdmsr(unsigned int index)
{
	if (index == MSR_CSTATE_ADDRESS)
		return (msr_t) { .lo = 0x841 };
	if (index == PS_LIM_REG)
		return (msr_t) {0};
	assert_int_equal(index, PSTATE_0_MSR);
	const union pstate_msr pstate = { .pstate_en = 1, .idd_value = 32, .idd_div = 1 };
	return (msr_t) { .raw = pstate.raw };
}

uint32_t get_pstate_0_reg(void)
{
	return 0;
}

uint32_t get_pstate_latency(void)
{
	return 10;
}

uint32_t get_pstate_core_freq(union pstate_msr pstate)
{
	return 2400;
}

uint32_t get_pstate_core_uvolts(union pstate_msr pstate)
{
	return 1000000;
}

const acpi_cstate_t *get_cstate_config_data(size_t *count)
{
	static const acpi_cstate_t states[] = {
		{ .ctype = 1, .latency = 1 },
		{ .ctype = 2, .latency = 100 },
	};
	*count = ARRAY_SIZE(states);
	return states;
}

unsigned int turin_get_socket_count(void)
{
	return sockets;
}

SIL_STATUS xPrfGetEnabledCpuTopology(uint32_t capacity, uint32_t *count,
				   XPRF_CPU_TOPOLOGY *output)
{
	opensil_calls++;
	assert_int_equal(capacity, CONFIG_MAX_CPUS);
	assert_int_equal(soc_get_cpu_count(), 8);
	memcpy(output, opensil_cpus, MIN(capacity, opensil_count) * sizeof(*output));
	*count = opensil_count;
	return opensil_status;
}

static void set_cpu_list(unsigned int s0, unsigned int s1)
{
	assert_true(s0 + s1 <= ARRAY_SIZE(opensil_cpus));
	opensil_count = s0 + s1;
	for (unsigned int i = 0; i < opensil_count; i++) {
		const unsigned int socket = i >= s0;
		const unsigned int local = socket ? i - s0 : i;
		opensil_cpus[i] = (XPRF_CPU_TOPOLOGY) {
			.ApicId = (socket << 12) | ((local / 32) << 6) | (local % 32),
			.Socket = socket,
			.Ccd = local / 32,
			.Core = (local % 32) / 2,
			.Thread = local % 2,
		};
	}
}

static void started_cpus(unsigned int count)
{
	assert_true(count <= opensil_count && count <= ARRAY_SIZE(cpus));
	memset(cpus, 0, sizeof(cpus));
	cluster.next = count ? &cpus[0] : NULL;
	for (unsigned int i = 0; i < count; i++) {
		/* AP arrival order need not match openSIL's CPU order. */
		const XPRF_CPU_TOPOLOGY *cpu = &opensil_cpus[count - 1 - i];
		cpus[i].path.type = DEVICE_PATH_APIC;
		cpus[i].path.apic.apic_id = cpu->ApicId;
		cpus[i].path.apic.initial_lapicid = cpu->ApicId;
		cpus[i].path.apic.thread_id = cpu->Thread;
		cpus[i].path.apic.package_id = cpu->Socket;
		cpus[i].upstream = &cpu_bus;
		cpus[i].enabled = true;
		cpus[i].next = i + 1 < count ? &cpus[i + 1] : NULL;
	}
}

static int setup(void **state)
{
	sockets = 0;
	assert_int_equal(turin_cpu_topology_init(), CB_ERR);
	memset(opensil_cpus, 0, sizeof(opensil_cpus));
	memset(&dev_root, 0, sizeof(dev_root));
	memset(&cluster, 0, sizeof(cluster));
	memset(&cpu_bus, 0, sizeof(cpu_bus));
	dev_root.path.type = DEVICE_PATH_ROOT;
	dev_root.next = &cluster;
	cluster.path.type = DEVICE_PATH_CPU_CLUSTER;
	cpu_bus.dev = &cluster;
	sockets = 1;
	opensil_calls = 0;
	opensil_status = SilPass;
	set_cpu_list(8, 0);
	return 0;
}

static const uint8_t *aml_package(const uint8_t **data, const uint8_t *limit)
{
	const uint8_t *field = *data;
	assert_true(field < limit);
	const unsigned int bytes = 1 + (field[0] >> 6);
	assert_true(field + bytes <= limit);
	size_t length = field[0] & (bytes == 1 ? 0x3f : 0x0f);
	for (unsigned int i = 1; i < bytes; i++)
		length |= (size_t)field[i] << (4 + 8 * (i - 1));
	assert_true(length >= bytes && length <= (size_t)(limit - field));
	*data += bytes;
	return field + length;
}

static uint64_t aml_integer(const uint8_t **data, const uint8_t *limit)
{
	assert_true(*data < limit);
	const uint8_t opcode = *(*data)++;
	if (opcode == ZERO_OP || opcode == ONE_OP)
		return opcode;
	unsigned int bytes;
	switch (opcode) {
	case BYTE_PREFIX:
		bytes = 1;
		break;
	case WORD_PREFIX:
		bytes = 2;
		break;
	case DWORD_PREFIX:
		bytes = 4;
		break;
	case QWORD_PREFIX:
		bytes = 8;
		break;
	default:
		fail_msg("Unexpected AML integer opcode %#x", opcode);
		return 0;
	}
	assert_true(*data + bytes <= limit);
	uint64_t value = 0;
	for (unsigned int i = 0; i < bytes; i++)
		value |= (uint64_t)*(*data)++ << (i * 8);
	return value;
}

static const uint8_t *aml_name(const uint8_t *data, const uint8_t *end, const char *name)
{
	for (; end - data >= 5; data++) {
		if (data[0] == NAME_OP && !memcmp(data + 1, name, 4))
			return data + 5;
	}
	fail_msg("Missing AML object %.4s", name);
	return NULL;
}

static void check_power_domain(const uint8_t *data, const uint8_t *limit,
			       uint32_t domain, uint32_t siblings, bool cstate)
{
	assert_int_equal(*data++, PACKAGE_OP);
	const uint8_t *outer_end = aml_package(&data, limit);
	assert_int_equal(*data++, 1);
	assert_int_equal(*data++, PACKAGE_OP);
	const uint8_t *inner_end = aml_package(&data, outer_end);
	assert_int_equal(*data++, cstate ? 6 : 5);
	assert_int_equal(aml_integer(&data, inner_end), cstate ? 6 : 5);
	assert_int_equal(aml_integer(&data, inner_end), 0);
	assert_int_equal(aml_integer(&data, inner_end), domain);
	assert_int_equal(aml_integer(&data, inner_end), cstate ? CSD_HW_ALL : HW_ALL);
	assert_int_equal(aml_integer(&data, inner_end), siblings);
	if (cstate)
		assert_int_equal(aml_integer(&data, inner_end), 0);
	assert_ptr_equal(data, inner_end);
	assert_ptr_equal(inner_end, outer_end);
}

static void check_power_tables(const uint32_t *apics, const uint32_t *domains,
			       const uint32_t *siblings, size_t count)
{
	uint32_t ids[CONFIG_MAX_CPUS];
	const size_t returned = acpi_get_cpu_apic_ids(ids, ARRAY_SIZE(ids));

	assert_int_equal(returned, count);
	assert_memory_equal(ids, apics, count * sizeof(*ids));

	memset(madt_buffer, 0, sizeof(madt_buffer));
	acpi_madt_t *madt = (void *)madt_buffer;
	const uintptr_t start = (uintptr_t)(madt + 1);
	const uintptr_t end = acpi_arch_fill_madt(madt, start);
	assert_int_equal(madt->lapic_addr, cpu_get_lapic_addr());
	assert_int_equal(end - start,
			 count * sizeof(acpi_madt_lx2apic_t) + sizeof(acpi_madt_lx2apic_nmi_t));
	for (size_t uid = 0; uid < count; uid++) {
		const acpi_madt_lx2apic_t *entry = (const void *)(start + uid * sizeof(*entry));
		assert_int_equal(entry->type, LOCAL_X2APIC);
		assert_int_equal(entry->length, sizeof(*entry));
		assert_int_equal(entry->processor_id, uid);
		assert_int_equal(entry->x2apic_id, apics[uid]);
		assert_int_equal(entry->flags, ACPI_MADT_LAPIC_ENABLED);
	}

	memset(aml_buffer, 0, sizeof(aml_buffer));
	acpigen_set_current((char *)aml_buffer);
	generate_cpu_entries(NULL);
	const uint8_t *aml_end = (const uint8_t *)acpigen_get_current();
	assert_true(aml_end > aml_buffer && aml_end < aml_buffer + sizeof(aml_buffer));
	const uint8_t *data = aml_buffer;
	for (size_t uid = 0; uid < count; uid++) {
		assert_int_equal(*data++, EXT_OP_PREFIX);
		assert_int_equal(*data++, DEVICE_OP);
		const uint8_t *device_end = aml_package(&data, aml_end);
		const uint8_t *value = aml_name(data, device_end, "_UID");
		assert_int_equal(aml_integer(&value, device_end), uid);
		check_power_domain(aml_name(data, device_end, "_PSD"), device_end,
				   domains[uid], siblings[uid], false);
		check_power_domain(aml_name(data, device_end, "_CSD"), device_end,
				   domains[uid], siblings[uid], true);
		data = device_end;
	}
	assert_memory_equal(data, "\x08PPKG", 5);
}

static void start_configured_cpus(void)
{
	assert_int_equal(turin_cpu_topology_init(), CB_SUCCESS);
	started_cpus(opensil_count);
	struct device before[CONFIG_MAX_CPUS];
	memcpy(before, cpus, sizeof(before));
	assert_int_equal(turin_cpu_topology_validate_cpus(), CB_SUCCESS);
	assert_memory_equal(cpus, before, sizeof(before));
}

static void assert_rejected(void)
{
	assert_int_equal(turin_cpu_topology_init(), CB_ERR);
	assert_int_equal(soc_get_cpu_count(), 8);
}

static void test_uninitialized(void **state)
{
	assert_int_equal(soc_get_cpu_count(), 8);
	assert_int_equal(turin_cpu_topology_validate_cpus(), CB_ERR);
	assert_int_equal(soc_get_cpu_count(), 0);
}

static void test_one_socket(void **state)
{
	assert_int_equal(turin_cpu_topology_init(), CB_SUCCESS);
	assert_int_equal(opensil_calls, 1);
	assert_int_equal(soc_get_cpu_count(), 8);
	started_cpus(8);
	assert_int_equal(turin_cpu_topology_validate_cpus(), CB_SUCCESS);
	assert_int_equal(soc_get_cpu_count(), 8);
}

static void test_configured_capacity(void **state)
{
	sockets = CONFIG_MAX_SOCKET;
	set_cpu_list(384, CONFIG_MAX_SOCKET == 2 ? 384 : 0);
	assert_int_equal(turin_cpu_topology_init(), CB_SUCCESS);
	assert_int_equal(soc_get_cpu_count(), CONFIG_MAX_CPUS);
	started_cpus(CONFIG_MAX_CPUS);
	assert_int_equal(turin_cpu_topology_validate_cpus(), CB_SUCCESS);
	assert_int_equal(soc_get_cpu_count(), CONFIG_MAX_CPUS);
}

static void test_opensil_failure(void **state)
{
	assert_int_equal(turin_cpu_topology_init(), CB_SUCCESS);
	started_cpus(opensil_count);
	assert_int_equal(turin_cpu_topology_validate_cpus(), CB_SUCCESS);
	/* Deliberately return partial records and a nonzero count with the error. */
	opensil_status = SilNotFound;
	assert_rejected();
	opensil_status = SilPass;
	opensil_count = 0;
	assert_rejected();
}

static void test_overcapacity(void **state)
{
	opensil_count = CONFIG_MAX_CPUS + 1;
	assert_rejected();
}

static void test_invalid_socket_count(void **state)
{
	sockets = 0;
	assert_rejected();
	sockets = CONFIG_MAX_SOCKET + 1;
	assert_rejected();
	assert_int_equal(opensil_calls, 0);
}

static void test_malformed_coordinates(void **state)
{
	for (unsigned int field = 0; field < 7; field++) {
		set_cpu_list(8, 0);
		switch (field) {
		case 0:
			opensil_cpus[3].Socket = 1;
			break;
		case 1:
			opensil_cpus[3].Die = 1;
			break;
		case 2:
			opensil_cpus[3].Ccd = 16;
			break;
		case 3:
			opensil_cpus[3].Complex = 1;
			break;
		case 4:
			opensil_cpus[3].Core = 16;
			break;
		case 5:
			opensil_cpus[3].Thread = 2;
			break;
		case 6:
			opensil_cpus[3].ApicId = UINT32_MAX;
			break;
		}
		assert_rejected();
	}
}

static void test_duplicate_opensil_records(void **state)
{
	opensil_cpus[1].ApicId = opensil_cpus[0].ApicId;
	assert_rejected();
	set_cpu_list(8, 0);
	opensil_cpus[1].Thread = opensil_cpus[0].Thread;
	assert_rejected();
}

static void test_missing_started_cpu(void **state)
{
	assert_int_equal(turin_cpu_topology_init(), CB_SUCCESS);
	started_cpus(opensil_count - 1);
	assert_int_equal(turin_cpu_topology_validate_cpus(), CB_SUCCESS);
	assert_int_equal(soc_get_cpu_count(), opensil_count - 1);
	const uint32_t apics[] = {0, 2, 4, 6, 1, 3, 5};
	const uint32_t domains[] = {0, 2, 4, 6, 0, 2, 4};
	const uint32_t siblings[] = {2, 2, 2, 1, 2, 2, 2};

	check_power_tables(apics, domains, siblings, ARRAY_SIZE(apics));
}

static void test_unexpected_started_cpu(void **state)
{
	assert_int_equal(turin_cpu_topology_init(), CB_SUCCESS);
	started_cpus(opensil_count);
	cpus[opensil_count - 1].path.apic.apic_id = 0xdead;
	struct device before[CONFIG_MAX_CPUS];
	memcpy(before, cpus, sizeof(before));
	assert_int_equal(turin_cpu_topology_validate_cpus(), CB_ERR);
	assert_int_equal(soc_get_cpu_count(), opensil_count);
	assert_memory_equal(cpus, before, sizeof(before));
}

static void test_duplicate_started_cpu(void **state)
{
	assert_int_equal(turin_cpu_topology_init(), CB_SUCCESS);
	started_cpus(opensil_count);
	assert_int_equal(turin_cpu_topology_validate_cpus(), CB_SUCCESS);
	cpus[0].path.apic.apic_id = cpus[1].path.apic.apic_id;
	assert_int_equal(turin_cpu_topology_validate_cpus(), CB_ERR);
	assert_int_equal(soc_get_cpu_count(), opensil_count - 1);
}

static void test_disabled_cpu_ignored(void **state)
{
	assert_int_equal(turin_cpu_topology_init(), CB_SUCCESS);
	started_cpus(opensil_count);
	cpus[opensil_count] = cpus[0];
	cpus[opensil_count].enabled = false;
	cpus[opensil_count].next = NULL;
	cpus[opensil_count - 1].next = &cpus[opensil_count];
	assert_int_equal(turin_cpu_topology_validate_cpus(), CB_SUCCESS);
}

static void test_reinitialization(void **state)
{
	assert_int_equal(turin_cpu_topology_init(), CB_SUCCESS);
	started_cpus(opensil_count);
	assert_int_equal(turin_cpu_topology_validate_cpus(), CB_SUCCESS);
	set_cpu_list(4, 0);
	assert_int_equal(turin_cpu_topology_init(), CB_SUCCESS);
	assert_int_equal(soc_get_cpu_count(), 4);
	started_cpus(opensil_count);
	assert_int_equal(turin_cpu_topology_validate_cpus(), CB_SUCCESS);
}

static void test_madt_power_smt(void **state)
{
	const uint32_t apics[] = {0, 2, 1, 3};
	const uint32_t domains[] = {0, 2, 0, 2};
	const uint32_t siblings[] = {2, 2, 2, 2};

	set_cpu_list(4, 0);
	start_configured_cpus();
	check_power_tables(apics, domains, siblings, ARRAY_SIZE(apics));

	/* Change AP arrival order without changing the CPUs that started. */
	const struct device_path saved = cpus[0].path;
	for (size_t i = 0; i < 3; i++)
		cpus[i].path = cpus[i + 1].path;
	cpus[3].path = saved;
	assert_int_equal(turin_cpu_topology_validate_cpus(), CB_SUCCESS);
	check_power_tables(apics, domains, siblings, ARRAY_SIZE(apics));
}

static void test_madt_power_sparse_smt(void **state)
{
	const uint32_t apics[] = {0, 4, 3, 5};
	const uint32_t domains[] = {0, 4, 3, 4};
	const uint32_t siblings[] = {1, 2, 1, 2};

	set_cpu_list(6, 0);
	/* Core 0 lacks thread 1, core 1 lacks thread 0, core 2 has both. */
	opensil_cpus[1] = opensil_cpus[3];
	opensil_cpus[2] = opensil_cpus[4];
	opensil_cpus[3] = opensil_cpus[5];
	opensil_count = 4;
	start_configured_cpus();
	check_power_tables(apics, domains, siblings, ARRAY_SIZE(apics));
}

static void test_madt_power_smt_disabled(void **state)
{
	const uint32_t apics[] = {0, 2, 4};
	const uint32_t siblings[] = {1, 1, 1};

	set_cpu_list(6, 0);
	opensil_cpus[1] = opensil_cpus[2];
	opensil_cpus[2] = opensil_cpus[4];
	opensil_count = 3;
	start_configured_cpus();
	check_power_tables(apics, apics, siblings, ARRAY_SIZE(apics));
}

static void test_topology_mismatch_read_only(void **state)
{
	set_cpu_list(4, 0);
	for (unsigned int field = 0; field < 2; field++) {
		start_configured_cpus();
		if (field == 0)
			cpus[0].path.apic.thread_id = 0;
		else
			cpus[0].path.apic.package_id = 7;
		struct device before[CONFIG_MAX_CPUS];
		memcpy(before, cpus, sizeof(before));
		assert_int_equal(turin_cpu_topology_validate_cpus(), CB_ERR);
		assert_memory_equal(cpus, before, sizeof(before));
		assert_int_equal(soc_get_cpu_count(), opensil_count);
	}
}

static void test_madt_power_separate_ccds(void **state)
{
	const uint32_t apics[] = {0, 0x40, 1, 0x41};
	const uint32_t domains[] = {0, 0x40, 0, 0x40};
	const uint32_t siblings[] = {2, 2, 2, 2};

	set_cpu_list(4, 0);
	for (unsigned int i = 2; i < 4; i++) {
		opensil_cpus[i].Ccd = 1;
		opensil_cpus[i].Core = 0;
		opensil_cpus[i].ApicId = 0x40 + i - 2;
	}
	start_configured_cpus();
	check_power_tables(apics, domains, siblings, ARRAY_SIZE(apics));
}

static void test_madt_signed_x2apic_ids(void **state)
{
	const uint32_t apics[] = {0x80000000, 2, 0x80000001, 3};
	const uint32_t domains[] = {0x80000000, 2, 0x80000000, 2};
	const uint32_t siblings[] = {2, 2, 2, 2};

	set_cpu_list(4, 0);
	opensil_cpus[0].ApicId = 0x80000000;
	opensil_cpus[1].ApicId = 0x80000001;
	start_configured_cpus();
	check_power_tables(apics, domains, siblings, ARRAY_SIZE(apics));
}

static void test_madt_order_capacity(void **state)
{
	uint32_t ids[9];

	start_configured_cpus();
	memset(ids, 0xa5, sizeof(ids));
	assert_int_equal(acpi_get_cpu_apic_ids(ids, 0), 0);
	for (size_t i = 0; i < ARRAY_SIZE(ids); i++)
		assert_int_equal(ids[i], 0xa5a5a5a5);
	assert_int_equal(acpi_get_cpu_apic_ids(ids, 3), 3);
	for (size_t i = 3; i < ARRAY_SIZE(ids); i++)
		assert_int_equal(ids[i], 0xa5a5a5a5);
}

static void test_madt_order_invalid_devices(void **state)
{
	uint32_t ids[CONFIG_MAX_CPUS];
	size_t count = 123;

	start_configured_cpus();
	const uint32_t saved = cpus[0].path.apic.apic_id;
	cpus[0].path.apic.apic_id = cpus[1].path.apic.apic_id;
	count = acpi_get_cpu_apic_ids(ids, ARRAY_SIZE(ids));
	assert_int_equal(count, opensil_count - 1);
	assert_int_equal(turin_cpu_topology_validate_cpus(), CB_ERR);
	assert_int_equal(soc_get_cpu_count(), count);
	cpus[0].path.apic.apic_id = saved;
	cpus[0].path.apic.thread_id = 2;
	count = acpi_get_cpu_apic_ids(ids, ARRAY_SIZE(ids));
	assert_int_equal(count, opensil_count - 1);
	/* Validation preserves the unsupported ID and publishes the actual MADT count. */
	assert_int_equal(turin_cpu_topology_validate_cpus(), CB_ERR);
	assert_int_equal(cpus[0].path.apic.thread_id, 2);
	assert_int_equal(soc_get_cpu_count(), count);
	cpus[0].enabled = false;
	count = acpi_get_cpu_apic_ids(ids, ARRAY_SIZE(ids));
	assert_int_equal(count, opensil_count - 1);
}

static void test_madt_without_topology(void **state)
{
	uint32_t ids[CONFIG_MAX_CPUS];

	opensil_status = SilNotFound;
	assert_rejected();
	started_cpus(4);
	cpus[0].path.apic.thread_id = 2;
	assert_int_equal(turin_cpu_topology_validate_cpus(), CB_ERR);
	const size_t count = acpi_get_cpu_apic_ids(ids, ARRAY_SIZE(ids));
	assert_int_equal(count, 3);
	assert_int_equal(soc_get_cpu_count(), count);
}

static void test_smbios_discovered_sockets(void **state)
{
	sockets = 0;
	assert_int_equal(smbios_soc_get_max_sockets(), 1);
	sockets = 1;
	assert_int_equal(smbios_soc_get_max_sockets(), 1);
	sockets = CONFIG_MAX_SOCKET;
	assert_int_equal(smbios_soc_get_max_sockets(), CONFIG_MAX_SOCKET);
}

#if CONFIG_MAX_SOCKET == 2
static void test_two_sockets_differ(void **state)
{
	sockets = 2;
	set_cpu_list(8, 6);
	assert_int_equal(turin_cpu_topology_init(), CB_SUCCESS);
	assert_int_equal(soc_get_cpu_count(), 14);
	started_cpus(opensil_count);
	struct device before[CONFIG_MAX_CPUS];
	memcpy(before, cpus, sizeof(before));
	assert_int_equal(turin_cpu_topology_validate_cpus(), CB_SUCCESS);
	assert_memory_equal(cpus, before, sizeof(before));
	assert_int_equal(soc_get_cpu_count(), 14);
	for (size_t i = 0; i < opensil_count; i++) {
		const XPRF_CPU_TOPOLOGY *cpu = &opensil_cpus[opensil_count - 1 - i];
		assert_int_equal(cpus[i].path.apic.package_id, cpu->Socket);
		assert_int_equal(cpus[i].path.apic.thread_id, cpu->Thread);
	}
}

static void test_incomplete_socket_map(void **state)
{
	sockets = 2;
	assert_rejected();
}

static void test_madt_power_two_sockets(void **state)
{
	const uint32_t apics[] = {0, 2, 0x1000, 0x1002, 1, 3, 0x1001, 0x1003};
	const uint32_t domains[] = {0, 2, 0x1000, 0x1002, 0, 2, 0x1000, 0x1002};
	const uint32_t siblings[] = {2, 2, 2, 2, 2, 2, 2, 2};

	sockets = 2;
	set_cpu_list(4, 4);
	start_configured_cpus();
	check_power_tables(apics, domains, siblings, ARRAY_SIZE(apics));
}

static void test_madt_power_sparse_two_sockets(void **state)
{
	const uint32_t apics[] = {0, 0x1000, 0x1002, 0x1001};
	const uint32_t domains[] = {0, 0x1000, 0x1002, 0x1000};
	const uint32_t siblings[] = {1, 2, 1, 2};

	sockets = 2;
	set_cpu_list(1, 3);
	start_configured_cpus();
	check_power_tables(apics, domains, siblings, ARRAY_SIZE(apics));
}
#endif

static void test_started_topology_accessor(void **state)
{
	const uint32_t order[] = {0, 2, 1, 3};

	assert_null(turin_get_cpu_topology(0));
	set_cpu_list(4, 0);
	assert_int_equal(turin_cpu_topology_init(), CB_SUCCESS);
	assert_null(turin_get_cpu_topology(0));
	started_cpus(opensil_count);
	assert_int_equal(turin_cpu_topology_validate_cpus(), CB_SUCCESS);
	for (unsigned int uid = 0; uid < ARRAY_SIZE(order); uid++) {
		const XPRF_CPU_TOPOLOGY *cpu = turin_get_cpu_topology(uid);
		assert_non_null(cpu);
		assert_int_equal(cpu->ApicId, order[uid]);
		assert_int_equal(cpu->Core, order[uid] / 2);
		assert_int_equal(cpu->Thread, order[uid] % 2);
	}
	assert_null(turin_get_cpu_topology(ARRAY_SIZE(order)));
	/* Arrival order is reversed: this removes APIC 3 from the started set. */
	cpus[0].enabled = false;
	assert_int_equal(turin_cpu_topology_validate_cpus(), CB_SUCCESS);
	assert_int_equal(soc_get_cpu_count(), 3);
	assert_null(turin_get_cpu_topology(3));
	assert_int_equal(turin_get_cpu_topology(2)->ApicId, 1);
	cpus[1].path.apic.apic_id = 0xdead;
	assert_int_equal(turin_cpu_topology_validate_cpus(), CB_ERR);
	assert_null(turin_get_cpu_topology(0));
}

int main(void)
{
	const struct CMUnitTest tests[] = {
		cmocka_unit_test_setup(test_started_topology_accessor, setup),
		cmocka_unit_test_setup(test_uninitialized, setup),
		cmocka_unit_test_setup(test_one_socket, setup),
		cmocka_unit_test_setup(test_configured_capacity, setup),
		cmocka_unit_test_setup(test_opensil_failure, setup),
		cmocka_unit_test_setup(test_overcapacity, setup),
		cmocka_unit_test_setup(test_invalid_socket_count, setup),
		cmocka_unit_test_setup(test_malformed_coordinates, setup),
		cmocka_unit_test_setup(test_duplicate_opensil_records, setup),
		cmocka_unit_test_setup(test_missing_started_cpu, setup),
		cmocka_unit_test_setup(test_unexpected_started_cpu, setup),
		cmocka_unit_test_setup(test_duplicate_started_cpu, setup),
		cmocka_unit_test_setup(test_disabled_cpu_ignored, setup),
		cmocka_unit_test_setup(test_reinitialization, setup),
		cmocka_unit_test_setup(test_madt_power_smt, setup),
		cmocka_unit_test_setup(test_madt_power_sparse_smt, setup),
		cmocka_unit_test_setup(test_madt_power_smt_disabled, setup),
		cmocka_unit_test_setup(test_topology_mismatch_read_only, setup),
		cmocka_unit_test_setup(test_madt_power_separate_ccds, setup),
		cmocka_unit_test_setup(test_madt_signed_x2apic_ids, setup),
		cmocka_unit_test_setup(test_madt_order_capacity, setup),
		cmocka_unit_test_setup(test_madt_order_invalid_devices, setup),
		cmocka_unit_test_setup(test_madt_without_topology, setup),
		cmocka_unit_test_setup(test_smbios_discovered_sockets, setup),
#if CONFIG_MAX_SOCKET == 2
		cmocka_unit_test_setup(test_two_sockets_differ, setup),
		cmocka_unit_test_setup(test_incomplete_socket_map, setup),
		cmocka_unit_test_setup(test_madt_power_two_sockets, setup),
		cmocka_unit_test_setup(test_madt_power_sparse_two_sockets, setup),
#endif
	};
	return cb_run_group_tests(tests, NULL, NULL);
}
