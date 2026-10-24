/* SPDX-License-Identifier: GPL-2.0-only */

#include <acpi/acpi.h>
#include <acpi/acpi_ivrs.h>
#include <amdblocks/acpi.h>
#include <amdblocks/ioapic.h>
#include <amdblocks/iommu.h>
#include <arch/ioapic.h>
#include <console/console.h>
#include <device/device.h>
#include <device/pci_def.h>
#include <device/pci_ops.h>
#include <soc/fabric.h>
#include <soc/pci_devs.h>
#include <tests/test.h>
#include <stdio.h>

#define MAX_FIXTURES 20
#define CAP_OFFSET 0x40

struct fixture {
	struct device domain, nb, iommu, port, endpoint, legacy;
	struct bus bus, child_bus;
	struct resource ioapic;
	struct turin_root_bridge root;
	bool root_present, has_iommu, has_ioapic;
	u8 ioapic_id;
	u32 capability;
	u64 iommu_base;
	unsigned int pci_reads, mmio_reads;
};

struct decoded_block {
	acpi_ivrs_ivhd_t *header;
	u16 starts[4], ends[4];
	unsigned int ranges, end_ranges, ioapics, hpet, aliases, selects;
	ivrs_ivhd_special_t ioapic[4];
	u16 alias_id, alias_source, select_id;
};

static struct fixture fixtures[MAX_FIXTURES];
static unsigned int order[MAX_FIXTURES], count;
static u8 table[16 * KiB] __aligned(16);
static acpi_rsdp_t rsdp;
static acpi_xsdt_t xsdt;
const unsigned int asl_revision = 0;

static char diagnostics[16 * KiB];
static size_t diagnostic_length;

int printk(int level, const char *fmt, ...)
{
	if (level > BIOS_WARNING || strncmp(fmt, "Turin IVRS:", 11))
		return 0;
	va_list args;
	va_start(args, fmt);
	int length = vsnprintf(diagnostics + diagnostic_length,
			       sizeof(diagnostics) - diagnostic_length, fmt, args);
	va_end(args);
	assert_true(length >= 0 && length < sizeof(diagnostics) - diagnostic_length);
	diagnostic_length += length;
	return length;
}

void __noreturn die(const char *msg, ...)
{
	fail_msg("Unexpected fatal error: %s", msg);
	__builtin_unreachable();
}

void __noreturn pcidev_die(void)
{
	fail_msg("Unexpected NULL PCI device");
	__builtin_unreachable();
}

static struct fixture *fixture_for_domain(const struct device *domain)
{
	for (unsigned int i = 0; i < count; i++)
		if (domain == &fixtures[i].domain)
			return &fixtures[i];
	fail_msg("Unexpected domain");
	return NULL;
}

struct device *dev_find_path(struct device *previous, enum device_path_type type)
{
	assert_int_equal(type, DEVICE_PATH_DOMAIN);
	if (!previous)
		return count ? &fixtures[order[0]].domain : NULL;
	for (unsigned int i = 0; i < count; i++)
		if (previous == &fixtures[order[i]].domain)
			return i + 1 < count ? &fixtures[order[i + 1]].domain : NULL;
	fail_msg("Unknown domain iterator");
	return NULL;
}

unsigned int dev_get_domain_id(const struct device *domain)
{
	assert_int_equal(domain->path.type, DEVICE_PATH_DOMAIN);
	return domain->path.domain.domain_id;
}

const struct turin_root_bridge *turin_get_root_bridge(unsigned int id)
{
	for (unsigned int i = 0; i < count; i++)
		if (fixtures[i].domain.path.domain.domain_id == id)
			return fixtures[i].root_present ? &fixtures[i].root : NULL;
	return NULL;
}

struct device *pcidev_path_behind(const struct bus *bus, unsigned int devfn)
{
	struct fixture *f = fixture_for_domain(bus->dev);
	assert_true(f->domain.enabled);
	if (devfn == PCI_DEVFN(0, 0))
		return &f->nb;
	assert_int_equal(devfn, PCI_DEVFN(0, 2));
	return f->has_iommu ? &f->iommu : NULL;
}

struct resource *probe_resource(const struct device *domain, unsigned int index)
{
	assert_int_equal(index, IOMMU_IOAPIC_IDX);
	struct fixture *f = fixture_for_domain(domain);
	assert_true(domain->enabled);
	return f->has_ioapic ? &f->ioapic : NULL;
}

static struct fixture *fixture_for_iommu(pci_devfn_t bdf)
{
	for (unsigned int i = 0; i < count; i++) {
		struct fixture *f = &fixtures[i];
		if (bdf == pcidev_bdf(&f->iommu)) {
			assert_true(f->domain.enabled && f->has_iommu && f->iommu.enabled);
			return f;
		}
	}
	fail_msg("Unexpected IOMMU PCI access");
	return NULL;
}

u16 pci_s_find_capability(pci_devfn_t bdf, u16 capability)
{
	if (capability == IOMMU_CAP_ID) {
		fixture_for_iommu(bdf);
		return CAP_OFFSET;
	}
	assert_int_equal(capability, PCI_CAP_ID_PCIE);
	for (unsigned int i = 0; i < count; i++) {
		if (!fixtures[i].endpoint.upstream)
			continue;
		if (bdf == pcidev_bdf(&fixtures[i].endpoint))
			return 0x60;
		if (bdf == pcidev_bdf(&fixtures[i].legacy))
			return 0;
	}
	fail_msg("Unexpected PCIe capability access");
	return 0;
}

u32 pci_s_read_config32(pci_devfn_t bdf, u16 reg)
{
	struct fixture *f = fixture_for_iommu(bdf);
	f->pci_reads++;
	switch (reg) {
	case IOMMU_CAP_BASE_LO:
		return f->iommu_base | IOMMU_ENABLE;
	case IOMMU_CAP_BASE_HI:
		return f->iommu_base >> 32;
	case CAP_OFFSET:
		return f->capability;
	case CAP_OFFSET + 0xc:
	case CAP_OFFSET + 0x10:
		return 0;
	default:
		fail_msg("Unexpected IOMMU configuration register %#x", reg);
		return 0;
	}
}

static void record_mmio(uintptr_t address)
{
	for (unsigned int i = 0; i < count; i++) {
		struct fixture *f = &fixtures[i];
		if (address >= f->iommu_base && address < f->iommu_base + 0x10000) {
			assert_true(f->domain.enabled && f->has_iommu && f->iommu.enabled);
			f->mmio_reads++;
			return;
		}
	}
	fail_msg("Unexpected IOMMU MMIO access %#lx", address);
}

u32 acpi_test_read32(const volatile void *address)
{
	record_mmio((uintptr_t)address);
	return 0;
}

u64 acpi_test_read64(const volatile void *address)
{
	record_mmio((uintptr_t)address);
	return 0;
}

u8 get_ioapic_id(uintptr_t base)
{
	if (base == IO_APIC_ADDR)
		return 128;
	for (unsigned int i = 0; i < count; i++) {
		if (base == fixtures[i].ioapic.base) {
			assert_true(fixtures[i].domain.enabled && fixtures[i].has_ioapic);
			return fixtures[i].ioapic_id;
		}
	}
	fail_msg("Unexpected IOAPIC access");
	return 0;
}

bool check_acpi_tables_write_limit(unsigned long current, size_t size)
{
	return current >= (uintptr_t)table && current <= (uintptr_t)table + sizeof(table) &&
		size <= (uintptr_t)table + sizeof(table) - current;
}

static struct fixture *add_root(unsigned int id, u8 socket, u16 segment, u8 bus,
			       u8 physical, u8 ioapic_id, bool has_iommu)
{
	static const u8 nbio[] = {0, 5, 1, 4, 2, 7, 3, 6};

	assert_true(count < MAX_FIXTURES);
	unsigned int index = count++;
	order[index] = index;
	struct fixture *f = &fixtures[index];
	f->domain.path.type = DEVICE_PATH_DOMAIN;
	f->domain.path.domain.domain_id = id;
	f->domain.enabled = 1;
	f->domain.downstream = &f->bus;
	f->bus.dev = &f->domain;
	f->bus.segment_group = segment;
	f->bus.secondary = bus;
	f->bus.subordinate = bus + 0xf;
	f->bus.max_subordinate = bus + 0xf;
	f->nb.path.type = f->iommu.path.type = DEVICE_PATH_PCI;
	f->nb.path.pci.devfn = PCI_DEVFN(0, 0);
	f->iommu.path.pci.devfn = PCI_DEVFN(0, 2);
	f->nb.upstream = f->iommu.upstream = &f->bus;
	f->nb.enabled = f->iommu.enabled = 1;
	f->ioapic.index = IOMMU_IOAPIC_IDX;
	f->ioapic.base = 0xfec10000 + index * 0x1000;
	f->ioapic.flags = IORESOURCE_MEM;
	f->ioapic.size = 256;
	f->ioapic_id = ioapic_id;
	f->root = (struct turin_root_bridge) {
		.socket = socket, .physical_rb = physical, .segment_group = segment,
		.nbio_id = nbio[physical],
		.bus_base = bus, .bus_limit = bus + 0xf,
		/* Deliberately unrelated to DF physical index and domain ID. */
		.index = (index * 3 + 1) % 8,
	};
	f->root_present = f->has_ioapic = true;
	f->has_iommu = has_iommu;
	f->iommu_base = 0xfda00000 + index * 0x10000;
	f->capability = EFR_FEATURE_SUP;
	return f;
}

static int setup(void **state)
{
	memset(fixtures, 0, sizeof(fixtures));
	memset(table, 0, sizeof(table));
	memset(&rsdp, 0, sizeof(rsdp));
	memset(&xsdt, 0, sizeof(xsdt));
	count = 0;
	diagnostic_length = 0;
	diagnostics[0] = 0;
	rsdp.xsdt_address = (uintptr_t)&xsdt;
	return 0;
}

static void single_socket_roots(void)
{
	/* Socket-local DF root order; NBIO n pairs with NBIO n+4. */
	static const u8 physical[] = { 4, 5, 6, 7, 3, 2, 1, 0 };
	static const u8 ids[] = { 243, 248, 244, 247, 245, 242, 246, 241 };
	static const bool iommu[] = { true, false, true, false, false, true, false, true };
	static const u8 scanned[] = { 2, 0x20, 0x42, 0x60, 0x80, 0xa7, 0xc0, 0xe3 };
	for (unsigned int i = 0; i < 8; i++) {
		struct fixture *f = add_root(i, 0, 0, i * 32, physical[i], ids[i], iommu[i]);
		f->root.bus_limit = i * 32 + 31;
		f->bus.max_subordinate = f->root.bus_limit;
		f->bus.subordinate = scanned[i];
	}
}

static unsigned int build_and_decode(struct decoded_block *blocks)
{
	acpi_madt_ioapic_t entries[MAX_FIXTURES];
	acpi_fill_madt((uintptr_t)entries);
	acpi_ivrs_t *ivrs = (void *)table;
	unsigned long end = acpi_add_ivrs_table((uintptr_t)table, &rsdp);
	assert_int_equal(end, (uintptr_t)table + ivrs->header.length);
	assert_int_equal(xsdt.entry[0], (uintptr_t)ivrs);
	assert_memory_equal(ivrs->header.signature, "IVRS", 4);
	u8 checksum = 0;
	for (size_t i = 0; i < ivrs->header.length; i++)
		checksum += table[i];
	assert_int_equal(checksum, 0);
	unsigned int n = 0;
	u8 *p = (void *)&ivrs->ivhd;
	while ((uintptr_t)p < end) {
		assert_true(n < MAX_FIXTURES * 3);
		struct decoded_block *b = &blocks[n++];
		memset(b, 0, sizeof(*b));
		b->header = (void *)p;
		u8 *block_end = p + b->header->length;
		assert_true((uintptr_t)block_end <= end && block_end > p);
		unsigned int header_size = b->header->type == 0x10 ?
			sizeof(acpi_ivrs_ivhd_t) : sizeof(acpi_ivrs_ivhd11_t);
		assert_true(b->header->type == 0x10 || b->header->type == 0x11 ||
			    b->header->type == 0x40);
		p += header_size;
		while (p < block_end) {
			u8 type = *p;
			unsigned int length = 4;
			ivrs_ivhd_generic_t *generic = (void *)p;
			if (type == IVHD_DEV_4_BYTE_START_RANGE) {
				assert_true(b->ranges < ARRAY_SIZE(b->starts));
				b->starts[b->ranges++] = generic->dev_id;
			} else if (type == IVHD_DEV_4_BYTE_END_RANGE) {
				assert_true(b->end_ranges < ARRAY_SIZE(b->ends));
				b->ends[b->end_ranges++] = generic->dev_id;
			} else if (type == IVHD_DEV_4_BYTE_SELECT) {
				b->selects++;
				b->select_id = generic->dev_id;
			} else if (type == IVHD_DEV_8_BYTE_ALIAS_SELECT) {
				ivrs_ivhd_alias_t *alias = (void *)p;
				length = sizeof(*alias);
				b->aliases++;
				b->alias_id = alias->dev_id;
				b->alias_source = alias->source_dev_id;
			} else if (type == IVHD_DEV_8_BYTE_EXT_SPECIAL_DEV) {
				ivrs_ivhd_special_t *special = (void *)p;
				length = sizeof(*special);
				assert_int_equal(special->reserved, 0);
				if (special->variety == IVHD_SPECIAL_DEV_IOAPIC) {
					assert_true(b->ioapics < ARRAY_SIZE(b->ioapic));
					b->ioapic[b->ioapics++] = *special;
				} else {
					assert_int_equal(special->variety, IVHD_SPECIAL_DEV_HPET);
					assert_int_equal(special->source_dev_id, SMBUS_DEVFN);
					b->hpet++;
				}
			} else {
				fail_msg("Unexpected IVHD entry %#x", type);
			}
			assert_true(p + length <= block_end);
			p += length;
		}
		assert_ptr_equal(p, block_end);
		assert_int_equal(b->ranges, b->end_ranges);
	}
	assert_int_equal((uintptr_t)p, end);
	return n;
}

static bool has_ioapic(const struct decoded_block *b, u8 id, u16 source)
{
	unsigned int found = 0;
	for (unsigned int i = 0; i < b->ioapics; i++)
		if (b->ioapic[i].handle == id && b->ioapic[i].source_dev_id == source)
			found++;
	return found == 1;
}










static void check_pair(const struct decoded_block *b, unsigned int owner, int peer)
{
	const struct fixture *a = &fixtures[owner];
	bool fch = a->bus.secondary == 0 && a->bus.segment_group == 0;
	assert_int_equal(b->header->pci_segment_group, a->bus.segment_group);
	assert_int_equal(b->header->device_id, (a->bus.secondary << 8) | 2);
	assert_int_equal(b->ranges, peer >= 0 ? 2 : 1);
	assert_int_equal(b->starts[0], (a->bus.secondary << 8) | 3);
	assert_int_equal(b->ends[0], (a->root.bus_limit << 8) | 0xff);
	assert_true(has_ioapic(b, a->ioapic_id, (a->bus.secondary << 8) | 1));
	assert_int_equal(b->ioapics, 1 + (peer >= 0) + fch);
	assert_int_equal(b->hpet, fch);
	if (fch)
		assert_true(has_ioapic(b, 128, SMBUS_DEVFN));
	if (peer >= 0) {
		const struct fixture *p = &fixtures[peer];
		assert_int_equal(b->starts[1], (p->bus.secondary << 8) | 3);
		assert_int_equal(b->ends[1], (p->root.bus_limit << 8) | 0xff);
		assert_true(has_ioapic(b, p->ioapic_id, (p->bus.secondary << 8) | 1));
		assert_int_equal(p->pci_reads, 0);
		assert_int_equal(p->mmio_reads, 0);
	}
}

static void test_all_nine_ioapics_in_each_format(void **state)
{
	single_socket_roots();
	struct decoded_block blocks[MAX_FIXTURES * 3];
	assert_int_equal(build_and_decode(blocks), 12);
	/* Expected owner/peer pairs are independent of enumeration order. */
	const unsigned int owners[] = { 0, 2, 5, 7 };
	const unsigned int peers[] = { 3, 1, 6, 4 };
	const u8 formats[] = { 0x10, 0x11, 0x40 };
	for (unsigned int i = 0; i < ARRAY_SIZE(owners); i++)
		for (unsigned int format = 0; format < ARRAY_SIZE(formats); format++) {
			assert_int_equal(blocks[i * 3 + format].header->type, formats[format]);
			check_pair(&blocks[i * 3 + format], owners[i], peers[i]);
		}
}

static void test_enumeration_order_does_not_choose_peer(void **state)
{
	single_socket_roots();
	for (unsigned int i = 0; i < count; i++)
		order[i] = count - i - 1;
	struct decoded_block blocks[MAX_FIXTURES * 3];
	assert_int_equal(build_and_decode(blocks), 12);
	const unsigned int owners[] = { 7, 5, 2, 0 }, peers[] = { 4, 6, 1, 3 };
	for (unsigned int i = 0; i < ARRAY_SIZE(owners); i++) {
		for (unsigned int j = 0; j < 3; j++)
			check_pair(&blocks[i * 3 + j], owners[i], peers[i]);
	}
}

static void check_owner_zero_without_peer(void)
{
	struct decoded_block blocks[MAX_FIXTURES * 3];
	unsigned int blocks_count = build_and_decode(blocks);
	assert_true(blocks_count >= 3);
	for (unsigned int i = 0; i < 3; i++)
		check_pair(&blocks[i], 0, -1);
}

static void test_missing_and_disabled_peers(void **state)
{
	single_socket_roots();
	fixtures[3].domain.enabled = 0;
	check_owner_zero_without_peer();
	setup(state);
	single_socket_roots();
	fixtures[3].root_present = false;
	check_owner_zero_without_peer();
	setup(state);
	single_socket_roots();
	fixtures[3].domain.downstream = NULL;
	check_owner_zero_without_peer();
}

static void test_peer_requires_matching_socket_segment_and_bus(void **state)
{
	for (unsigned int scenario = 0; scenario < 6; scenario++) {
		setup(state);
		single_socket_roots();
		struct fixture *p = &fixtures[3];
		switch (scenario) {
		case 0:
			p->root.socket = 1;
			break;
		case 1:
			p->root.die = 1;
			break;
		case 2:
			p->root.segment_group = p->bus.segment_group = 1;
			break;
		case 3:
			p->root.bus_base++;
			break;
		case 4:
			p->bus.subordinate = p->root.bus_limit + 1;
			break;
		case 5:
			p->root.physical_rb = 8;
			break;
		}
		check_owner_zero_without_peer();
	}
}

static void test_peer_cannot_also_own_an_iommu(void **state)
{
	single_socket_roots();
	fixtures[3].has_iommu = true;
	check_owner_zero_without_peer();
}

static void test_duplicate_physical_peer_is_ambiguous(void **state)
{
	single_socket_roots();
	add_root(99, 0, 0, 0x70, 7, 249, false);
	check_owner_zero_without_peer();
}


static void test_peer_range_covers_unenumerated_functions(void **state)
{
	single_socket_roots();
	struct fixture *p = &fixtures[3];
	p->bus.subordinate = 0x61;
	p->bus.children = &p->nb;
	p->nb.sibling = &p->port;
	p->port.path.type = p->endpoint.path.type = p->legacy.path.type = DEVICE_PATH_PCI;
	p->port.path.pci.devfn = PCI_DEVFN(1, 0);
	p->port.enabled = p->endpoint.enabled = p->legacy.enabled = 1;
	p->port.upstream = &p->bus;
	p->port.downstream = &p->child_bus;
	p->port.hdr_type = PCI_HEADER_TYPE_BRIDGE;
	p->child_bus.dev = &p->port;
	p->child_bus.secondary = 0x61;
	p->child_bus.children = &p->endpoint;
	p->endpoint.upstream = p->legacy.upstream = &p->child_bus;
	p->endpoint.path.pci.devfn = PCI_DEVFN(0, 0);
	p->legacy.path.pci.devfn = PCI_DEVFN(1, 0);
	p->endpoint.sibling = &p->legacy;
	struct decoded_block blocks[MAX_FIXTURES * 3];
	assert_int_equal(build_and_decode(blocks), 12);
	for (unsigned int i = 0; i < 3; i++) {
		check_pair(&blocks[i], 0, 3);
		/* Upstream uses one inclusive range, including hotplug/SR-IOV IDs. */
		assert_int_equal(blocks[i].selects, 0);
		assert_int_equal(blocks[i].aliases, 0);
		assert_int_equal(blocks[i].ends[1], 0x7fff);
	}
}

#if CONFIG_MAX_SOCKET == 2
static void two_sockets(bool same_segment)
{
	const u8 physical[] = { 4, 5, 6, 7, 3, 2, 1, 0 };
	const bool iommu[] = { true, false, true, false, false, true, false, true };
	for (unsigned int socket = 0; socket < 2; socket++)
		for (unsigned int i = 0; i < 8; i++)
			add_root(socket * 8 + i, socket, socket ? (same_segment ? 0 : 3) : 0,
				 (same_segment ? socket * 128 : 0) + i * 16,
				 physical[i], socket * 8 + i + 1, iommu[i]);
	struct decoded_block blocks[MAX_FIXTURES * 3];
	assert_int_equal(build_and_decode(blocks), 24);
	const unsigned int owners[] = { 0, 2, 5, 7, 8, 10, 13, 15 };
	const unsigned int peers[] = { 3, 1, 6, 4, 11, 9, 14, 12 };
	for (unsigned int i = 0; i < ARRAY_SIZE(owners); i++) {
		for (unsigned int j = 0; j < 3; j++)
			check_pair(&blocks[i * 3 + j], owners[i], peers[i]);
	}
}

static void test_two_sockets_share_one_segment(void **state)
{
	two_sockets(true);
}

static void test_socket_number_is_not_segment_number(void **state)
{
	two_sockets(false);
}
#endif

static void test_inactive_owner_is_not_probed(void **state)
{
	single_socket_roots();
	fixtures[0].root_present = false;
	fixtures[2].domain.enabled = false;
	struct decoded_block blocks[MAX_FIXTURES * 3];

	assert_null(soc_acpi_ivhd_domain(NULL, 0));
	assert_int_equal(build_and_decode(blocks), 6);
	assert_int_equal(fixtures[0].pci_reads, 0);
	assert_int_equal(fixtures[0].mmio_reads, 0);
	assert_int_equal(fixtures[2].pci_reads, 0);
	assert_int_equal(fixtures[2].mmio_reads, 0);
}

static unsigned int diagnostic_count(const char *text)
{
	unsigned int matches = 0;
	const char *p = diagnostics;

	while ((p = strstr(p, text))) {
		matches++;
		p += strlen(text);
	}
	return matches;
}

static void test_root_diagnostics_once(void **state)
{
	static const char *const errors[] = {
		"no downstream bus", "no discovered root", "physical root index out of range",
		"segment mismatch", "secondary bus mismatch",
		"subordinate bus outside decoded range", "subordinate bus outside decoded range",
		"maximum subordinate bus outside decoded range",
		"maximum subordinate bus outside decoded range",
	};

	for (unsigned int i = 0; i < ARRAY_SIZE(errors); i++) {
		setup(state);
		single_socket_roots();
		struct fixture *p = &fixtures[3];
		switch (i) {
		case 0:
			p->domain.downstream = NULL;
			break;
		case 1:
			p->root_present = false;
			break;
		case 2:
			p->root.physical_rb = 8;
			break;
		case 3:
			p->bus.segment_group++;
			break;
		case 4:
			p->bus.secondary++;
			break;
		case 5:
			p->bus.subordinate = p->root.bus_base - 1;
			break;
		case 6:
			p->bus.subordinate = p->root.bus_limit + 1;
			break;
		case 7:
			p->bus.max_subordinate = p->bus.subordinate - 1;
			break;
		case 8:
			p->bus.max_subordinate = p->root.bus_limit + 1;
			break;
		}
		struct decoded_block blocks[MAX_FIXTURES * 3];
		assert_int_equal(build_and_decode(blocks), 12);
		assert_int_equal(diagnostic_count(errors[i]), 1);
		assert_non_null(strstr(diagnostics, "Turin IVRS: domain 3:"));
		assert_null(soc_acpi_ivhd_domain(&fixtures[0].domain, 1));
		assert_int_equal(diagnostic_count(errors[i]), 1);
	}
}

static void test_pair_diagnostics_once(void **state)
{
	single_socket_roots();
	fixtures[3].has_iommu = true;
	struct decoded_block blocks[MAX_FIXTURES * 3];
	assert_int_equal(build_and_decode(blocks), 15);
	assert_int_equal(diagnostic_count("NBIO6 peer (domain 3) of domain 0 has its own IOMMU"), 1);
	assert_int_equal(diagnostic_count("NBIO6 domain 3 owns an IOMMU"), 1);

	setup(state);
	single_socket_roots();
	add_root(99, 0, 0, 0x70, 7, 249, false);
	assert_int_equal(build_and_decode(blocks), 12);
	assert_int_equal(diagnostic_count("domains 3 and 99 both match NBIO6 peer of domain 0"), 1);
	assert_int_equal(diagnostic_count("domain 3 has no IOMMU owner"), 1);
	assert_int_equal(diagnostic_count("domain 99 has no IOMMU owner"), 1);
}

static void test_silent_inactive_roots(void **state)
{
	single_socket_roots();
	fixtures[3].domain.enabled = false;
	struct decoded_block blocks[MAX_FIXTURES * 3];
	assert_int_equal(build_and_decode(blocks), 12);
	assert_false(soc_acpi_madt_domain_valid(NULL));
	assert_false(soc_acpi_madt_domain_valid(&fixtures[3].domain));
	assert_false(soc_acpi_madt_domain_valid(&fixtures[3].iommu));
	assert_int_equal(diagnostic_length, 0);
}

bool is_dev_enabled(const struct device *dev)
{
	return dev && dev->enabled;
}

int acpi_create_madt_ioapic_from_hw(acpi_madt_ioapic_t *ioapic, u32 address)
{
	memset(ioapic, 0, sizeof(*ioapic));
	ioapic->type = IO_APIC;
	ioapic->length = sizeof(*ioapic);
	ioapic->ioapic_id = get_ioapic_id(address);
	return sizeof(*ioapic);
}

static void test_madt_matches_ivrs(void **state)
{
	for (unsigned int scenario = 0; scenario < 5; scenario++) {
		setup(state);
		single_socket_roots();
		if (scenario == 1)
			fixtures[3].bus.secondary++;
		if (scenario == 2)
			fixtures[0].root_present = false;
		if (scenario == 3)
			add_root(99, 0, 0, 0x70, 7, 249, false);
		if (scenario == 4)
			fixtures[3].has_iommu = true;
		struct decoded_block blocks[MAX_FIXTURES * 3];
		const unsigned int block_count = build_and_decode(blocks);
		acpi_madt_ioapic_t entries[MAX_FIXTURES];
		const uintptr_t end = acpi_fill_madt((uintptr_t)entries);
		const size_t entries_count = (end - (uintptr_t)entries) / sizeof(*entries);
		assert_true(entries_count <= ARRAY_SIZE(entries));
		unsigned int covered = 0;
		for (unsigned int i = 0; i < count; i++) {
			unsigned int in_madt = 0, in_ivrs = 0;
			for (size_t j = 0; j < entries_count; j++)
				in_madt += entries[j].ioapic_id == fixtures[i].ioapic_id;
			for (unsigned int j = 0; j < block_count; j++) {
				if (blocks[j].header->type != 0x10)
					continue;
				in_ivrs += has_ioapic(&blocks[j], fixtures[i].ioapic_id,
						     (fixtures[i].bus.secondary << 8) | 1);
			}
			assert_int_equal(in_madt, in_ivrs);
			assert_true(in_madt <= 1);
			covered += in_madt;
		}
		assert_int_equal(covered, entries_count);
		if (!scenario)
			assert_int_equal(entries_count, 8);
	}
}

int main(void)
{
	const struct CMUnitTest tests[] = {
		cmocka_unit_test_setup(test_root_diagnostics_once, setup),
		cmocka_unit_test_setup(test_pair_diagnostics_once, setup),
		cmocka_unit_test_setup(test_silent_inactive_roots, setup),
		cmocka_unit_test_setup(test_madt_matches_ivrs, setup),
		cmocka_unit_test_setup(test_inactive_owner_is_not_probed, setup),
		cmocka_unit_test_setup(test_all_nine_ioapics_in_each_format, setup),
		cmocka_unit_test_setup(test_enumeration_order_does_not_choose_peer, setup),
		cmocka_unit_test_setup(test_missing_and_disabled_peers, setup),
		cmocka_unit_test_setup(test_peer_requires_matching_socket_segment_and_bus, setup),
		cmocka_unit_test_setup(test_peer_cannot_also_own_an_iommu, setup),
		cmocka_unit_test_setup(test_duplicate_physical_peer_is_ambiguous, setup),
		cmocka_unit_test_setup(test_peer_range_covers_unenumerated_functions, setup),
#if CONFIG_MAX_SOCKET == 2
		cmocka_unit_test_setup(test_two_sockets_share_one_segment, setup),
		cmocka_unit_test_setup(test_socket_number_is_not_segment_number, setup),
#endif
	};
	return cb_run_group_tests(tests, NULL, NULL);
}
