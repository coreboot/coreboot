/* SPDX-License-Identifier: GPL-2.0-only */

#include <acpi/acpi.h>
#include <acpi/acpi_device.h>
#include <acpi/acpi_pld.h>
#include <acpi/acpigen.h>
#include <commonlib/helpers.h>
#include <device/resource.h>
#include <device/soundwire.h>
#include <stdlib.h>
#include <string.h>
#include <tests/test.h>
#include <types.h>

#define ACPIGEN_TEST_BUFFER_SZ (1100 * KiB)

static unsigned int last_gpio_pin;
static int dsm_cb0_calls;
static int dsm_cb1_calls;

int acpigen_soc_read_rx_gpio(unsigned int gpio_num)
{
	last_gpio_pin = gpio_num;
	acpigen_write_store_int_to_op(1, LOCAL0_OP);
	return 0;
}

int acpigen_soc_get_tx_gpio(unsigned int gpio_num)
{
	last_gpio_pin = gpio_num;
	acpigen_write_store_int_to_op(1, LOCAL0_OP);
	return 0;
}

int acpigen_soc_set_tx_gpio(unsigned int gpio_num)
{
	last_gpio_pin = gpio_num;
	acpigen_emit_byte(ONE_OP);
	return 0;
}

int acpigen_soc_clear_tx_gpio(unsigned int gpio_num)
{
	last_gpio_pin = gpio_num;
	acpigen_emit_byte(ZERO_OP);
	return 0;
}

void search_global_resources(unsigned long type_mask, unsigned long type,
			     resource_search_t search, void *gp)
{
	if ((type & IORESOURCE_MEM) == IORESOURCE_MEM) {
		struct resource r = {
			.base = 0xfed00000,
			.size = 0x1000,
			.flags = IORESOURCE_MEM | IORESOURCE_RESERVE,
		};
		search(gp, NULL, &r);
	} else if ((type & IORESOURCE_IO) == IORESOURCE_IO) {
		struct resource r = {
			.base = 0x0400,
			.size = 300,
			.flags = IORESOURCE_IO | IORESOURCE_RESERVE,
		};
		search(gp, NULL, &r);
	}
}

static void test_dsm_cb0(void *arg)
{
	int *counter = arg;

	(*counter)++;
	dsm_cb0_calls++;
	acpigen_write_return_singleton_buffer(0x01);
}

static void test_dsm_cb1(void *arg)
{
	int *counter = arg;

	(*counter)++;
	dsm_cb1_calls++;
	acpigen_write_return_integer(0x42);
}

/* Returns AML package length. Works with normal and extended packages.
   This implementation is independent from acpigen.c implementation of package length. */
static u32 decode_package_length(const char *ptr)
{
	const u8 *aml = (u8 *)ptr;
	const u32 offset = (aml[0] == EXT_OP_PREFIX ? 2 : 1);
	u32 byte_zero_mask = 0x3F; /* Bits [0:5] */
	u32 byte_count = aml[offset] >> 6;
	u32 package_length = 0;

	while (byte_count) {
		package_length |= aml[offset + byte_count] << ((byte_count << 3) - 4);
		byte_zero_mask = 0x0F; /* Use bits [0:3] of byte 0 */
		byte_count--;
	}

	package_length |= (aml[offset] & byte_zero_mask);

	return package_length;
}

static u32 get_current_block_length(const char *base)
{
	const u32 offset = (base[0] == EXT_OP_PREFIX ? 2 : 1);

	return ((uintptr_t)acpigen_get_current() - ((uintptr_t)base + offset));
}

static int setup_acpigen(void **state)
{
	void *buffer = malloc(ACPIGEN_TEST_BUFFER_SZ);

	if (buffer == NULL)
		return -1;

	memset(buffer, 0, ACPIGEN_TEST_BUFFER_SZ);

	*state = buffer;
	return 0;
}

static int teardown_acpigen(void **state)
{
	free(*state);
	return 0;
}

static void test_acpigen_single_if(void **state)
{
	char *acpigen_buf = *state;
	u32 if_package_length = 0;
	u32 block_length = 0;

	acpigen_set_current(acpigen_buf);

	/* Create dummy AML */
	acpigen_write_if_lequal_op_int(LOCAL0_OP, 64);

	for (int i = 0; i < 20; ++i)
		acpigen_write_store_ops(ZERO_OP, LOCAL1_OP);

	/* Close if */
	acpigen_pop_len();

	if_package_length = decode_package_length(acpigen_buf);
	block_length = get_current_block_length(acpigen_buf);
	assert_int_equal(if_package_length, block_length);
}

static void create_nested_ifs_recursive(size_t stack_len[], u32 i, u32 n)
{
	if (i >= n)
		return;

	char *const start = acpigen_get_current();
	acpigen_write_if_and(LOCAL0_OP, ZERO_OP);

	for (int k = 0; k < 3; ++k)
		acpigen_write_store_ops(ZERO_OP, LOCAL1_OP);

	create_nested_ifs_recursive(stack_len, i + 1, n);

	acpigen_pop_len();
	stack_len[i] = acpigen_get_current() - start;
}

static void test_acpigen_nested_ifs(void **state)
{
	char *acpigen_buf = *state;
	const size_t nesting_level = 8;
	size_t block_len[8] = {0};

	acpigen_set_current(acpigen_buf);

	create_nested_ifs_recursive(block_len, 0, nesting_level);

	for (int i = 0, j = 0; i < nesting_level; ++i, ++j) {
		/* Find next if op */
		for (; j < ACPIGEN_TEST_BUFFER_SZ; ++j) {
			if ((u8)acpigen_buf[j] == IF_OP)
				break;
		}
		assert_int_equal(decode_package_length(acpigen_buf + j), block_len[i] - 1);
	}
}

static void test_acpigen_write_package(void **state)
{
	char *acpigen_buf = *state;
	u32 package_length;
	u32 block_length;

	acpigen_set_current(acpigen_buf);
	acpigen_write_package(3);

	acpigen_write_return_singleton_buffer(0xA);
	acpigen_write_return_singleton_buffer(0x7);
	acpigen_write_return_singleton_buffer(0xF);

	acpigen_pop_len();

	package_length = decode_package_length(acpigen_buf);
	block_length = get_current_block_length(acpigen_buf);
	assert_int_equal(package_length, block_length);
}

static void test_acpigen_scope_with_contents(void **state)
{
	char *acpigen_buf = *state;
	char *block_start[8] = {0};
	u32 block_counter = 0;
	u32 package_length;
	u32 block_length;

	acpigen_set_current(acpigen_buf);

	/* Scope("\_SB") { */
	block_start[block_counter++] = acpigen_get_current();
	acpigen_write_scope("\\_SB");

	/* Device("PCI0") { */
	block_start[block_counter++] = acpigen_get_current();
	acpigen_write_device("PCI0");

	/* Name(INT1, 0x1234) */
	acpigen_write_name_integer("INT1", 0x1234);

	/* Name (_HID, EisaId ("PNP0A08")) // PCI Express Bus */
	acpigen_write_name("_HID");
	acpigen_emit_eisaid("PNP0A08");

	/* Method(^BN00, 0, NotSerialized) { */
	block_start[block_counter++] = acpigen_get_current();
	acpigen_write_method("^BN00", 0);

	/* Return( 0x12 + ^PCI0.INT1 ) */
	acpigen_write_return_op(AND_OP);
	acpigen_write_byte(0x12);
	acpigen_emit_namestring("^PCI0.INT1");

	/* } */
	acpigen_pop_len();
	block_counter--;
	package_length = decode_package_length(block_start[block_counter]);
	block_length = get_current_block_length(block_start[block_counter]);
	assert_int_equal(package_length, block_length);

	/* Method (_BBN, 0, NotSerialized) { */
	block_start[block_counter++] = acpigen_get_current();
	acpigen_write_method("_BBN", 0);

	/* Return (BN00 ()) */
	acpigen_write_return_namestr("BN00");
	acpigen_emit_byte(0x0A);

	/* } */
	acpigen_pop_len();
	block_counter--;
	package_length = decode_package_length(block_start[block_counter]);
	block_length = get_current_block_length(block_start[block_counter]);
	assert_int_equal(package_length, block_length);

	/* } */
	acpigen_pop_len();
	block_counter--;
	package_length = decode_package_length(block_start[block_counter]);
	block_length = get_current_block_length(block_start[block_counter]);
	assert_int_equal(package_length, block_length);

	/* } */
	acpigen_pop_len();
	block_counter--;
	package_length = decode_package_length(block_start[block_counter]);
	block_length = get_current_block_length(block_start[block_counter]);
	assert_int_equal(package_length, block_length);
}

static void verify_processor_package(void *buffer, unsigned int first, unsigned int count)
{
	uint8_t *aml = buffer;
	acpigen_set_current(buffer);
	acpigen_write_processor_package("PPKG", first, count);
	const uint8_t *end = (const uint8_t *)acpigen_get_current();
	const uint8_t name[] = { NAME_OP, 'P', 'P', 'K', 'G' };
	assert_memory_equal(aml, name, sizeof(name));
	const uint8_t *package = aml + sizeof(name);
	assert_int_equal(*package, count <= UINT8_MAX ? PACKAGE_OP : VARIABLE_PACKAGE_OP);
	const uint8_t *length_field = package + 1;
	const unsigned int length_bytes = 1 + (*length_field >> 6);
	assert_int_equal(decode_package_length((const char *)package), end - length_field);
	const uint8_t *element = length_field + length_bytes;
	if (count <= UINT8_MAX) {
		assert_int_equal(*element++, count);
	} else {
		assert_int_equal(*element++, WORD_PREFIX);
		assert_int_equal(element[0] | (uint32_t)element[1] << 8, count);
		element += 2;
	}
	for (unsigned int i = first; i < first + count; i++) {
		static const char hex[] = "0123456789ABCDEF";
		const uint8_t reference[] = {
			ROOT_PREFIX, DUAL_NAME_PREFIX, '_', 'S', 'B', '_', 'C',
			hex[(i >> 8) & 15], hex[(i >> 4) & 15], hex[i & 15],
		};
		assert_true(end - element >= sizeof(reference));
		assert_memory_equal(element, reference, sizeof(reference));
		element += sizeof(reference);
	}
	assert_ptr_equal(element, end);
}

static void test_processor_packages(void **state)
{
	/* Check empty, single-CPU and byte-count limits, plus a two-socket CPU set. */
	const unsigned int counts[] = { 0, 1, 255, 256, 768 };
	for (size_t i = 0; i < ARRAY_SIZE(counts); i++)
		verify_processor_package(*state, 0, counts[i]);
	verify_processor_package(*state, 16, 256);
}

static void test_large_packages(void **state)
{
	const unsigned int counts[] = { 255, 256, 65536 };
	uint8_t *aml = *state;

	for (size_t i = 0; i < ARRAY_SIZE(counts); i++) {
		unsigned int count = counts[i];
		acpigen_set_current((char *)aml);
		acpigen_write_package(count);
		for (unsigned int j = 0; j < count; j++)
			acpigen_write_zero();
		acpigen_pop_len();
		const uint8_t *end = (const uint8_t *)acpigen_get_current();
		assert_int_equal(aml[0], count <= UINT8_MAX ? PACKAGE_OP : VARIABLE_PACKAGE_OP);
		assert_int_equal(decode_package_length((const char *)aml), end - aml - 1);
		const uint8_t *element = aml + 2 + (aml[1] >> 6);
		if (count <= UINT8_MAX) {
			assert_int_equal(*element++, count);
		} else {
			unsigned int bytes = count <= UINT16_MAX ? 2 : 4;
			assert_int_equal(*element++, bytes == 2 ? WORD_PREFIX : DWORD_PREFIX);
			uint32_t decoded = 0;
			for (unsigned int j = 0; j < bytes; j++)
				decoded |= (uint32_t)*element++ << (8 * j);
			assert_int_equal(decoded, count);
		}
		assert_int_equal(end - element, count);
		while (element < end)
			assert_int_equal(*element++, ZERO_OP);
	}
}

static void test_patch_package_count(void **state)
{
	const uint32_t counts[] = { 0, 1, 255, 256, 65535, 65536 };
	uint8_t *aml = *state;

	for (size_t i = 0; i < ARRAY_SIZE(counts); i++) {
		/* Exercise both repeated increments and a single update after the payload. */
		for (unsigned int incremental = 0; incremental < 2; incremental++) {
			acpigen_set_current((char *)aml);
			struct acpigen_package package = acpigen_write_package(0);
			for (uint32_t j = 0; j < counts[i]; j++) {
				acpigen_write_zero();
				if (incremental)
					acpigen_increment_package_count(&package);
			}
			if (!incremental)
				acpigen_package_add_count(&package, counts[i]);
			acpigen_pop_len();
			size_t length = acpigen_get_current() - (char *)aml;
			assert_int_equal(aml[0], counts[i] <= UINT8_MAX ?
					 PACKAGE_OP : VARIABLE_PACKAGE_OP);
			assert_int_equal(decode_package_length((char *)aml), length - 1);
			const uint8_t *count = aml + 2 + (aml[1] >> 6);
			if (counts[i] <= UINT8_MAX) {
				assert_int_equal(*count++, counts[i]);
			} else {
				unsigned int width = counts[i] <= UINT16_MAX ? 2 : 4;
				assert_int_equal(*count++, width == 2 ? WORD_PREFIX : DWORD_PREFIX);
				uint32_t decoded = 0;
				for (unsigned int j = 0; j < width; j++)
					decoded |= (uint32_t)*count++ << (8 * j);
				assert_int_equal(decoded, counts[i]);
			}
			assert_int_equal(aml + length - count, counts[i]);

			/* A deferred count must emit exactly the same AML as a known count. */
			acpigen_write_package(counts[i]);
			for (uint32_t j = 0; j < counts[i]; j++)
				acpigen_write_zero();
			acpigen_pop_len();
			assert_int_equal(acpigen_get_current() - (char *)aml, 2 * length);
			assert_memory_equal(aml, aml + length, length);
		}
	}
}

static void test_nested_deferred_packages(void **state)
{
	uint8_t *aml = *state;

	/* Name (PROP, Package () { Package () { "enabled", One }, Zero }) */
	const uint8_t expected[] = {
		NAME_OP, 'P', 'R', 'O', 'P', PACKAGE_OP, 16, 2,
		PACKAGE_OP, 12, 2, STRING_PREFIX,
		'e', 'n', 'a', 'b', 'l', 'e', 'd', 0, ONE_OP, ZERO_OP,
	};

	acpigen_set_current((char *)aml);
	acpigen_write_name("PROP");
	struct acpigen_package parent = acpigen_write_package(0);
	acpigen_package_add_count(&parent, 0);
	struct acpigen_package child = acpigen_write_package(0);
	acpigen_write_string("enabled");
	acpigen_write_one();
	char *end = acpigen_get_current();
	acpigen_package_add_count(&child, 2);
	assert_ptr_equal(acpigen_get_current(), end);
	acpigen_pop_len();
	/* Closing a child must leave the parent's count descriptor valid. */
	acpigen_increment_package_count(&parent);
	acpigen_write_zero();
	acpigen_increment_package_count(&parent);
	acpigen_pop_len();
	assert_int_equal(acpigen_get_current() - (char *)aml, sizeof(expected));
	assert_memory_equal(aml, expected, sizeof(expected));
}

static void test_growing_package_length_boundaries(void **state)
{
	uint8_t *aml = *state;
	/* Count growth also crosses one- and two-byte PkgLength boundaries. */
	const unsigned int counts[] = { 60, 61, 62, 4089, 4090, 4091 };

	for (size_t i = 0; i < ARRAY_SIZE(counts); i++) {
		acpigen_set_current((char *)aml);
		acpigen_write_scope("TEST");
		struct acpigen_package package = acpigen_write_package(0);
		for (unsigned int j = 0; j < counts[i]; j++)
			acpigen_write_zero();
		acpigen_package_add_count(&package, counts[i]);
		acpigen_pop_len();
		acpigen_pop_len();
		size_t length = acpigen_get_current() - (char *)aml;

		/* Compare every byte with the same package whose count is known up front. */
		acpigen_write_scope("TEST");
		acpigen_write_package(counts[i]);
		for (unsigned int j = 0; j < counts[i]; j++)
			acpigen_write_zero();
		acpigen_pop_len();
		acpigen_pop_len();
		assert_int_equal(acpigen_get_current() - (char *)aml, 2 * length);
		assert_memory_equal(aml, aml + length, length);
	}
}

static void test_acpigen_pop_len_boundaries(void **state)
{
	char *buf = *state;

	/* 1-byte PkgLength upper bound: 1 nr_el byte + 61 zeros => PkgLength 0x3f */
	acpigen_set_current(buf);
	acpigen_write_package(1);
	for (int i = 0; i < 61; i++)
		acpigen_write_zero();
	acpigen_write_package_end();
	assert_int_equal((u8)buf[1], 0x3f);
	assert_int_equal(decode_package_length(buf), 0x3f);
	assert_int_equal(get_current_block_length(buf), 0x3f);

	/* 2-byte PkgLength lower bound: 1 nr_el byte + 62 zeros => PkgLength 0x41 */
	memset(buf, 0, 128);
	acpigen_set_current(buf);
	acpigen_write_package(1);
	for (int i = 0; i < 62; i++)
		acpigen_write_zero();
	acpigen_pop_len();
	assert_int_equal((u8)buf[1] >> 6, 1);
	assert_int_equal(decode_package_length(buf), 0x41);
	assert_int_equal(get_current_block_length(buf), 0x41);

	/* 3-byte PkgLength: 1 nr_el byte + 0x1000 zeros => PkgLength 0x1004 */
	memset(buf, 0, 0x1100);
	acpigen_set_current(buf);
	acpigen_write_package(1);
	for (int i = 0; i < 0x1000; i++)
		acpigen_write_zero();
	acpigen_pop_len();
	assert_int_equal((u8)buf[1] >> 6, 2);
	assert_int_equal(decode_package_length(buf), 0x1004);
	assert_int_equal(get_current_block_length(buf), 0x1004);

	/* Overflow > 0xfffff leaves reserved PkgLength bytes untouched */
	memset(buf, 0, 32);
	acpigen_set_current(buf);
	acpigen_write_scope("\\_SB");
	acpigen_set_current(buf + 1 + 0x100001);
	acpigen_pop_len();
	assert_int_equal((u8)buf[1], 0);
	assert_int_equal((u8)buf[2], 0);
	assert_int_equal((u8)buf[3], 0);
}

static void test_acpigen_primitives_and_namestrings(void **state)
{
	char *buf = *state;
	const u8 expected_ints[] = {
		ZERO_OP,
		ONE_OP,
		ONES_OP,
		BYTE_PREFIX, 0xab,
		WORD_PREFIX, 0x34, 0x12,
		DWORD_PREFIX, 0x78, 0x56, 0x34, 0x12,
		QWORD_PREFIX, 0x88, 0x77, 0x66, 0x55, 0x44, 0x33, 0x22, 0x11,
	};
	const u8 expected_eisa[] = { 0x0c, 0x41, 0xd0, 0x0a, 0x0f };
	const u8 expected_multi[] = {
		'\\', MULTI_NAME_PREFIX, 0x03,
		'S', 'B', '_', '_',
		'P', 'C', 'I', '0',
		'D', 'E', 'V', '1',
	};
	const u8 expected_unicode[] = {
		NAME_OP, 'U', 'N', 'I', '_',
		BUFFER_OP, 0x09, BYTE_PREFIX, 0x06,
		'A', 0x00, '?', 0x00, 0x00, 0x00,
	};
	char *cur;

	acpigen_set_current(buf);
	acpigen_write_integer(0);
	acpigen_write_integer(1);
	acpigen_write_ones();
	acpigen_write_integer(0xab);
	acpigen_write_integer(0x1234);
	acpigen_write_integer(0x12345678);
	acpigen_write_integer(0x1122334455667788ULL);
	assert_int_equal(acpigen_get_current() - buf, sizeof(expected_ints));
	assert_memory_equal(buf, expected_ints, sizeof(expected_ints));

	/* Strings & EISA ID with mixed upper/lower hex digits */
	acpigen_set_current(buf);
	acpigen_emit_string(NULL);
	assert_int_equal(acpigen_get_current() - buf, 1);
	assert_int_equal((u8)buf[0], 0);

	acpigen_set_current(buf);
	acpigen_emit_eisaid("PNP0A0f");
	assert_int_equal(acpigen_get_current() - buf, sizeof(expected_eisa));
	assert_memory_equal(buf, expected_eisa, sizeof(expected_eisa));

	/* Namestring variants: NULL, root-only, parent-only, padded, dual, multi */
	acpigen_set_current(buf);
	acpigen_emit_namestring(NULL);
	assert_ptr_equal(acpigen_get_current(), buf);

	acpigen_emit_namestring("\\");
	assert_int_equal(acpigen_get_current() - buf, 2);
	assert_int_equal((u8)buf[0], '\\');
	assert_int_equal((u8)buf[1], ZERO_OP);

	acpigen_set_current(buf);
	acpigen_emit_namestring("^^");
	assert_int_equal(acpigen_get_current() - buf, 3);
	assert_memory_equal(buf, "^^\0", 3);

	acpigen_set_current(buf);
	acpigen_emit_namestring("A");
	assert_memory_equal(buf, "A___", 4);

	acpigen_set_current(buf);
	acpigen_emit_namestring("DEV0.B");
	assert_int_equal((u8)buf[0], DUAL_NAME_PREFIX);
	assert_memory_equal(buf + 1, "DEV0B___", 8);

	acpigen_set_current(buf);
	acpigen_emit_namestring("\\SB.PCI0.DEV1");
	assert_int_equal(acpigen_get_current() - buf, sizeof(expected_multi));
	assert_memory_equal(buf, expected_multi, sizeof(expected_multi));

	/* Named values, coreboot HID, and UTF-16 unicode (ASCII + non-ASCII '?') */
	acpigen_set_current(buf);
	acpigen_write_name_unicode("UNI", "A\x80");
	assert_int_equal(acpigen_get_current() - buf, sizeof(expected_unicode));
	assert_memory_equal(buf, expected_unicode, sizeof(expected_unicode));

	cur = acpigen_get_current();
	acpigen_write_name_byte("NBYT", 0x5a);
	acpigen_write_name_dword("NDWD", 0xdeadbeef);
	acpigen_write_name_qword("NQWD", 0x0102030405060708ULL);
	acpigen_write_name_string("NSTR", "ok");
	acpigen_write_coreboot_hid(COREBOOT_ACPI_ID_CBTABLE);
	assert_true(acpigen_get_current() > cur);
	assert_memory_equal(acpigen_get_current() - 9, "BOOT0000", 9);
}

static void test_acpigen_uuid_and_dsm(void **state)
{
	char *buf = *state;
	const u8 expected_uuid_bytes[16] = {
		0x33, 0x22, 0x11, 0x00, 0x55, 0x44, 0x77, 0x66,
		0x88, 0x99, 0xaa, 0xbb, 0xcc, 0xdd, 0xee, 0xff,
	};
	void (*auto_cbs[3])(void *) = { NULL, test_dsm_cb1, NULL };
	void (*custom_cbs[1])(void *) = { test_dsm_cb0 };
	int cb_arg = 0;
	char *dsm_start;

	/* Short malformed UUID emits nothing */
	acpigen_set_current(buf);
	acpigen_write_uuid("1234-5678");
	assert_ptr_equal(acpigen_get_current(), buf);

	/* Valid UUID swaps first 3 fields to little-endian per ACPI 6.1 Table 19-385 */
	acpigen_write_uuid("00112233-4455-6677-8899-aabbccddeeff");
	assert_int_equal((u8)buf[0], BUFFER_OP);
	assert_int_equal(decode_package_length(buf), 20);
	assert_memory_equal(buf + 5, expected_uuid_bytes, sizeof(expected_uuid_bytes));

	/* _DSM with NULL Function 0 callback auto-generates supported bitmask (0x03) */
	dsm_cb0_calls = 0;
	dsm_cb1_calls = 0;
	dsm_start = acpigen_get_current();
	acpigen_write_dsm("00112233-4455-6677-8899-aabbccddeeff",
			  auto_cbs, ARRAY_SIZE(auto_cbs), &cb_arg);
	assert_int_equal((u8)dsm_start[0], METHOD_OP);
	assert_int_equal(decode_package_length(dsm_start),
			 get_current_block_length(dsm_start));
	assert_int_equal(dsm_cb0_calls, 0);
	assert_int_equal(dsm_cb1_calls, 1);
	assert_int_equal(cb_arg, 1);

	/* _DSM with explicit Function 0 callback invokes callback[0] directly */
	dsm_start = acpigen_get_current();
	acpigen_write_dsm("00112233-4455-6677-8899-aabbccddeeff",
			  custom_cbs, ARRAY_SIZE(custom_cbs), &cb_arg);
	assert_int_equal(decode_package_length(dsm_start),
			 get_current_block_length(dsm_start));
	assert_int_equal(dsm_cb0_calls, 1);
	assert_int_equal(cb_arg, 2);
}

static void test_acpigen_fields_opregion_mutex(void **state)
{
	char *buf = *state;
	struct opregion opreg = OPREGION("MMIO", SYSTEMMEMORY, 0xfed00000, 0x1000);
	const struct fieldlist flist[] = {
		FIELDLIST_OFFSET(4),
		FIELDLIST_NAMESTR("FLD0", 8),
		FIELDLIST_RESERVED(0x48),
		FIELDLIST_NAMESTR("BIGF", 0x1234),
		{ .type = OFFSET, .name = "", .bits = 8 },
		{ .type = OFFSET, .name = "", .bits = 0x20000000 },
		{ .type = FIELD_TYPE_MAX, .name = "", .bits = 1 },
	};
	struct fieldlist idx_flist[] = {
		FIELDLIST_OFFSET(2),
		FIELDLIST_NAMESTR("IDXF", 8),
		FIELDLIST_RESERVED(8),
	};
	char *start;

	acpigen_set_current(buf);
	acpigen_write_opregion(&opreg);
	assert_int_equal((u8)buf[0], EXT_OP_PREFIX);
	assert_int_equal((u8)buf[1], OPREGION_OP);
	assert_memory_equal(buf + 2, "MMIO", 4);

	acpigen_write_mutex("MTX0", 0);
	acpigen_write_acquire("MTX0", ACPI_MUTEX_NO_TIMEOUT);
	acpigen_write_release("MTX0");

	start = acpigen_get_current();
	acpigen_write_field("MMIO", flist, ARRAY_SIZE(flist),
			    FIELD_BYTEACC | FIELD_NOLOCK | FIELD_PRESERVE);
	assert_int_equal((u8)start[0], EXT_OP_PREFIX);
	assert_int_equal((u8)start[1], FIELD_OP);
	assert_int_equal(decode_package_length(start), get_current_block_length(start));

	start = acpigen_get_current();
	acpigen_write_indexfield("IDX", "DAT", idx_flist, ARRAY_SIZE(idx_flist),
				 FIELD_BYTEACC | FIELD_NOLOCK | FIELD_PRESERVE);
	assert_int_equal((u8)start[0], EXT_OP_PREFIX);
	assert_int_equal((u8)start[1], INDEX_FIELD_OP);
	assert_int_equal(decode_package_length(start), get_current_block_length(start));
}

static void test_acpigen_scopes_processors_power_sleep(void **state)
{
	char *buf = *state;
	const char *const pr_devs[] = { "_PR0", "_PR3" };
	char *start;

	acpigen_set_current(buf);

	start = acpigen_get_current();
	acpigen_write_thermal_zone("TZ00");
	acpigen_write_STA(ACPI_STATUS_DEVICE_ALL_ON);
	acpigen_write_thermal_zone_end();
	assert_int_equal(decode_package_length(start), get_current_block_length(start));

	start = acpigen_get_current();
	acpigen_write_processor(0, 0x1810, 6);
	acpigen_write_processor_end();
	assert_int_equal(decode_package_length(start), get_current_block_length(start));

	start = acpigen_get_current();
	acpigen_write_processor_device(1);
	acpigen_write_processor_device_end();
	assert_int_equal(decode_package_length(start), get_current_block_length(start));

	acpigen_write_processor_package("PPKG", 0, 2);
	acpigen_write_processor_cnot(2);

	start = acpigen_get_current();
	acpigen_write_method_serialized("SERM", 1);
	acpigen_write_return_byte(0);
	acpigen_write_method_end();
	assert_int_equal((u8)start[0], METHOD_OP);
	assert_memory_equal(start + 2, "SERM", 4);
	assert_int_equal((u8)start[6], 0x09);
	assert_int_equal(decode_package_length(start), get_current_block_length(start));

	start = acpigen_get_current();
	acpigen_write_power_res("PRIC", 0, 0, pr_devs, ARRAY_SIZE(pr_devs));
	/* Skip past the two _PR0 / _PR3 Name() declarations to PowerResource op */
	while (start < acpigen_get_current() &&
	       !((u8)start[0] == EXT_OP_PREFIX && (u8)start[1] == POWER_RES_OP))
		start++;
	assert_true(start < acpigen_get_current());
	acpigen_write_power_res_end();
	assert_int_equal(decode_package_length(start), get_current_block_length(start));

	start = acpigen_get_current();
	acpigen_ssdt_override_sleep_states(true, false, true, true);
	assert_int_equal(decode_package_length(start), get_current_block_length(start));
	/* Last 4 bytes of OSFG dword reflect S1|S3|S4 = 0x0d */
	assert_int_equal((u8)acpigen_get_current()[-4], 0x0d);
}

static void test_acpigen_power_perf_usb_soundwire(void **state)
{
	char *buf = *state;
	const acpi_addr_t reg = ACPI_REG_MSR(0x199, 0, 16);
	const struct acpi_sw_pstate pstates[] = {
		{ .core_freq = 2400, .power = 15000, .transition_latency = 10,
		  .bus_master_latency = 10, .control_value = 0x18, .status_value = 0x18 },
	};
	const struct acpi_xpss_sw_pstate xpstates[] = {
		{ .core_freq = 2400, .power = 15000, .transition_latency = 10,
		  .bus_master_latency = 10, .control_value = 0x18, .status_value = 0x18,
		  .control_mask = 0xff, .status_mask = 0xff },
	};
	const acpi_cstate_t cstates[] = {
		{ .ctype = 1, .latency = 1, .power = 1000, .resource = reg },
	};
	acpi_tstate_t tstates[] = {
		{ .percent = 100, .power = 1000, .latency = 0, .control = 0, .status = 0 },
	};
	const struct acpi_lpi_state lpi_states[] = {
		{ .min_residency_us = 100, .worst_case_wakeup_latency_us = 50,
		  .flags = 1, .entry_method = reg, .residency_counter_register = reg,
		  .usage_counter_register = reg, .state_name = "LPI1" },
	};
	const struct soundwire_address sdw = {
		.version = SOUNDWIRE_VERSION_1_2,
		.link_id = 2,
		.unique_id = 4,
		.manufacturer_id = 0x025d,
		.part_id = 0x0711,
		.class = MIPI_CLASS_SDCA,
	};
	const u8 expected_sdw_adr[] = {
		NAME_OP, '_', 'A', 'D', 'R',
		QWORD_PREFIX, 0x01, 0x11, 0x07, 0x5d, 0x02, 0x34, 0x02, 0x00,
	};
	struct acpi_pld pld;
	struct acpi_pld_group grp = ACPI_PLD_GROUP(1, 2);
	struct cppc_config cppc = { .version = 4 };
	char *cur;

	acpigen_set_current(buf);
	acpigen_write_STA_ext("STAV");
	acpigen_write_BBN(2);
	acpigen_write_SEG(1);
	acpigen_write_PPC(3);
	acpigen_write_PPC_NVS();
	acpigen_write_TPC("\\TLVL");
	acpigen_write_PRW(0x18, 3);
	acpigen_write_empty_PCT();
	acpigen_write_pct_package(&reg, &reg);
	acpigen_write_empty_PTC();
	acpigen_write_PTC(4, 1, 0x410);
	acpigen_write_pss_object(pstates, ARRAY_SIZE(pstates));
	acpigen_write_xpss_object(xpstates, ARRAY_SIZE(xpstates));
	acpigen_write_PSD_package(0, 4, HW_ALL);
	acpigen_write_CST_package(cstates, ARRAY_SIZE(cstates));
	acpigen_write_CSD_package(0, 4, CSD_HW_ALL, 0);
	acpigen_write_TSS_package(ARRAY_SIZE(tstates), tstates);
	acpigen_write_TSD_package(0, 4, SW_ALL);
	acpigen_write_LPI_package(0, lpi_states, ARRAY_SIZE(lpi_states));

	/* USB _UPC and _PLD across port types */
	acpigen_write_upc(UPC_TYPE_UNUSED);
	acpigen_write_upc(UPC_TYPE_C_USB2_SS);

	cur = acpigen_get_current();
	acpigen_write_pld(NULL);
	assert_ptr_equal(acpigen_get_current(), cur);
	assert_int_equal(acpi_pld_fill_usb(NULL, UPC_TYPE_A, &grp), -1);
	assert_int_equal(acpi_pld_fill_usb(&pld, UPC_TYPE_A, &grp), 0);
	assert_int_equal(acpi_pld_fill_usb(&pld, UPC_TYPE_MINI_AB, &grp), 0);
	assert_int_equal(acpi_pld_fill_usb(&pld, UPC_TYPE_USB3_MICRO_B, &grp), 0);
	assert_int_equal(acpi_pld_fill_usb(&pld, UPC_TYPE_INTERNAL, &grp), 0);
	assert_int_equal(acpi_pld_fill_usb(&pld, UPC_TYPE_C_USB2_SS, &grp), 0);
	acpigen_write_pld(&pld);
	pld.ignore_color = false;
	pld.color_red = 0x11;
	pld.color_green = 0x22;
	pld.color_blue = 0x33;
	acpigen_write_pld(&pld);
	assert_true(acpigen_get_current() > cur);

	/* SoundWire 64-bit _ADR bitfield packing */
	cur = acpigen_get_current();
	acpigen_write_ADR_soundwire_device(&sdw);
	assert_int_equal(acpigen_get_current() - cur, sizeof(expected_sdw_adr));
	assert_memory_equal(cur, expected_sdw_adr, sizeof(expected_sdw_adr));

	/* CPPC invalid version 4 emits nothing; v1, v2, v3, and _CPC method succeed */
	cur = acpigen_get_current();
	acpigen_write_CPPC_package(&cppc);
	assert_ptr_equal(acpigen_get_current(), cur);

	cppc.entries[0] = CPPC_DWORD(100);
	for (u32 i = 1; i < CPPC_MAX_FIELDS_VER_3; i++)
		cppc.entries[i] = CPPC_REG_MSR(0x770 + i, 0, 8);
	for (u32 ver = CPPC_VERSION_1; ver <= CPPC_VERSION_3; ver++) {
		cppc.version = ver;
		acpigen_write_CPPC_package(&cppc);
	}
	acpigen_write_CPPC_method();
	assert_true(acpigen_get_current() > cur);
}

static void test_acpigen_resources_and_mainboard(void **state)
{
	char *buf = *state;
	char *start;
	u16 res_len;

	acpigen_set_current(buf);
	acpigen_write_resourcetemplate_header();
	acpigen_write_mem32fixed(0, 0xfed00000, 0x1000);
	acpigen_write_mem32fixed(1, 0xfed01000, 0x1000);
	acpigen_write_io16(0x60, 0x60, 1, 1, 0);
	acpigen_write_io16(0x64, 0x64, 1, 1, 1);
	acpigen_write_irq(0x0020);
	acpigen_write_resourcetemplate_footer();

	assert_int_equal((u8)buf[0], BUFFER_OP);
	assert_int_equal(decode_package_length(buf), get_current_block_length(buf));
	/* EndTag (0x79, 0x00) at end of ResourceTemplate */
	assert_int_equal((u8)acpigen_get_current()[-2], 0x79);
	assert_int_equal((u8)acpigen_get_current()[-1], 0x00);
	/* 2*12 (mem32fixed) + 2*8 (io16) + 3 (irq) + 2 (end tag) = 45 bytes */
	res_len = (u8)buf[3] | ((u8)buf[4] << 8);
	assert_int_equal(res_len, 45);

	acpigen_resource_producer_bus_number(0, 0x3f);
	acpigen_resource_producer_io(0x1000, 0x1fff);
	acpigen_resource_producer_mmio(0x80000000ULL, 0x8fffffffULL,
				       MEM_RSRC_FLAG_MEM_READ_WRITE);
	acpigen_resource_producer_mmio(0x100000000ULL, 0x1ffffffffULL,
				       MEM_RSRC_FLAG_MEM_READ_WRITE);
	acpigen_resource_consumer_mmio(0xfed00000ULL, 0xfed00fffULL,
				       MEM_RSRC_FLAG_MEM_READ_ONLY);

	/* Mainboard resources: 1 mem32fixed (12B) + 2 split io16 (16B) + 2B end = 30B */
	start = acpigen_get_current();
	acpigen_write_mainboard_resources("\\_SB", "MBRS");
	assert_int_equal(decode_package_length(start), get_current_block_length(start));
}

static void test_acpigen_ops_conditionals_buffers_rom_gpio(void **state)
{
	char *buf = *state;
	u8 sample_bytes[] = { 0x11, 0x22, 0x33 };
	const struct acpi_gpio gpio_hi = ACPI_GPIO_OUTPUT_ACTIVE_HIGH(12);
	const struct acpi_gpio gpio_lo = ACPI_GPIO_OUTPUT_ACTIVE_LOW(17);
	char *cur;

	acpigen_set_current(buf);

	/* Store, bitwise, shift, string concat, and debug helpers */
	acpigen_write_store_int_to_namestr(5, "DST0");
	acpigen_write_store_int_to_op(6, LOCAL0_OP);
	acpigen_write_store_ops(LOCAL0_OP, LOCAL1_OP);
	acpigen_write_store_op_to_namestr(LOCAL1_OP, "DST1");
	acpigen_write_store_namestr_to_op("SRC0", LOCAL2_OP);
	acpigen_write_store_namestr_to_namestr("SRC0", "DST0");
	acpigen_write_or(LOCAL0_OP, LOCAL1_OP, LOCAL2_OP);
	acpigen_write_xor(LOCAL0_OP, LOCAL1_OP, LOCAL2_OP);
	acpigen_write_and(LOCAL0_OP, LOCAL1_OP, LOCAL2_OP);
	acpigen_write_not(LOCAL0_OP, LOCAL1_OP);
	acpigen_write_shiftleft_op_int(LOCAL0_OP, 3);
	acpigen_concatenate_string_op("pre:", LOCAL0_OP, LOCAL1_OP);
	acpigen_write_debug_string("dbg");
	acpigen_write_debug_integer(0x99);
	acpigen_write_debug_op(LOCAL0_OP);
	acpigen_write_debug_namestr("DBGN");
	acpigen_write_debug_concatenate_string_op("val=", LOCAL0_OP, LOCAL1_OP);
	acpigen_write_debug_sprintf("port %d status 0x%x %s", 3, 0x2a, "ok");

	/* Conditionals + Else */
	acpigen_write_if_lequal_op_op(LOCAL0_OP, LOCAL1_OP);
	acpigen_write_if_end();
	acpigen_write_if_lnotequal_op_op(LOCAL0_OP, LOCAL1_OP);
	acpigen_write_if_end();
	acpigen_write_if_lgreater_op_op(LOCAL0_OP, LOCAL1_OP);
	acpigen_write_if_end();
	acpigen_write_if_lnotequal_op_int(LOCAL0_OP, 7);
	acpigen_write_if_end();
	acpigen_write_if_lgreater_op_int(LOCAL0_OP, 7);
	acpigen_write_if_end();
	acpigen_write_if_lequal_namestr_int("STAT", 1);
	acpigen_write_if_end();
	acpigen_write_if_lnotequal_namestr_int("STAT", 1);
	acpigen_write_if_end();
	acpigen_write_if_lgreater_namestr_int("STAT", 1);
	acpigen_write_if_end();
	acpigen_write_if_cond_ref_of("\\_SB.DEV0");
	acpigen_write_zero();
	acpigen_write_else();
	acpigen_write_one();
	acpigen_pop_len();

	/* Conversions, byte buffers, returns, Create*Field, and Package element accessors */
	acpigen_write_to_buffer(ARG0_OP, LOCAL0_OP);
	acpigen_write_to_integer(ARG1_OP, LOCAL1_OP);
	acpigen_write_to_integer_from_namestring("STRV", LOCAL2_OP);
	acpigen_write_byte_buffer(sample_bytes, sizeof(sample_bytes));
	acpigen_write_byte_buffer(NULL, 8);
	acpigen_write_return_byte_buffer(sample_bytes, sizeof(sample_bytes));
	acpigen_write_return_byte(0x55);
	acpigen_write_return_integer(0x1234);
	acpigen_write_return_string("done");

	acpigen_write_create_bit_field(LOCAL0_OP, 1, "FBIT");
	acpigen_write_create_byte_field(LOCAL0_OP, 2, "FBYT");
	acpigen_write_create_word_field(LOCAL0_OP, 4, "FWRD");
	acpigen_write_create_dword_field(LOCAL0_OP, 8, "FDWD");
	acpigen_write_create_qword_field(LOCAL0_OP, 16, "FQWD");
	acpigen_write_create_buffer_bit_field("BUF0", 1, "BBIT");
	acpigen_write_create_buffer_byte_field("BUF0", 2, "BBYT");
	acpigen_write_create_buffer_word_field("BUF0", 4, "BWRD");
	acpigen_write_create_buffer_dword_field("BUF0", 8, "BDWD");
	acpigen_write_create_buffer_qword_field("BUF0", 16, "BQWD");

	acpigen_get_package_op_element(ARG0_OP, 0, LOCAL0_OP);
	acpigen_set_package_op_element_int(ARG0_OP, 1, 0x20);
	acpigen_get_package_element("PKG0", 0, LOCAL1_OP);
	acpigen_set_package_element_int("PKG0", 1, 0x30);
	acpigen_set_package_element_namestr("PKG0", 2, "VAL0");

	/* Sleep, Notify, delay loops (<=2ms unnamed & >2ms named), and _ROM */
	acpigen_write_sleep(5);
	acpigen_notify("\\_SB.DEV0", 0x80);
	acpigen_write_delay_until_namestr_int(2, NULL, 0);
	acpigen_write_delay_until_namestr_int(10, "STAT", 1);

	cur = acpigen_get_current();
	acpigen_write_rom((void *)(uintptr_t)0xdead0000U, 0x2000);
	assert_int_equal((u8)cur[0], METHOD_OP);
	assert_int_equal(decode_package_length(cur), get_current_block_length(cur));

	/* GPIO polarity helpers: active-high sets/clears directly, active-low inverts */
	cur = acpigen_get_current();
	assert_int_equal(acpigen_enable_tx_gpio(&gpio_hi), 0);
	assert_int_equal(last_gpio_pin, 12);
	assert_int_equal((u8)cur[0], ONE_OP);
	assert_int_equal(acpigen_disable_tx_gpio(&gpio_hi), 0);
	assert_int_equal((u8)cur[1], ZERO_OP);

	cur = acpigen_get_current();
	assert_int_equal(acpigen_enable_tx_gpio(&gpio_lo), 0);
	assert_int_equal(last_gpio_pin, 17);
	assert_int_equal((u8)cur[0], ZERO_OP);
	assert_int_equal(acpigen_disable_tx_gpio(&gpio_lo), 0);
	assert_int_equal((u8)cur[1], ONE_OP);

	cur = acpigen_get_current();
	acpigen_get_rx_gpio(&gpio_hi);
	assert_int_equal(acpigen_get_current() - cur, 3);
	cur = acpigen_get_current();
	acpigen_get_rx_gpio(&gpio_lo);
	assert_int_equal(acpigen_get_current() - cur, 7);
	assert_int_equal((u8)cur[3], XOR_OP);

	cur = acpigen_get_current();
	acpigen_get_tx_gpio(&gpio_hi);
	assert_int_equal(acpigen_get_current() - cur, 3);
	cur = acpigen_get_current();
	acpigen_get_tx_gpio(&gpio_lo);
	assert_int_equal(acpigen_get_current() - cur, 7);
	assert_int_equal((u8)cur[3], XOR_OP);
}

int main(void)
{
	const struct CMUnitTest tests[] = {
		cmocka_unit_test_setup_teardown(test_nested_deferred_packages, setup_acpigen,
						teardown_acpigen),
		cmocka_unit_test_setup_teardown(test_growing_package_length_boundaries,
						setup_acpigen, teardown_acpigen),
		cmocka_unit_test_setup_teardown(test_patch_package_count, setup_acpigen,
						teardown_acpigen),
		cmocka_unit_test_setup_teardown(test_large_packages, setup_acpigen,
						teardown_acpigen),
		cmocka_unit_test_setup_teardown(test_processor_packages, setup_acpigen,
						teardown_acpigen),
		cmocka_unit_test_setup_teardown(test_acpigen_single_if, setup_acpigen,
						teardown_acpigen),
		cmocka_unit_test_setup_teardown(test_acpigen_nested_ifs, setup_acpigen,
						teardown_acpigen),
		cmocka_unit_test_setup_teardown(test_acpigen_write_package, setup_acpigen,
						teardown_acpigen),
		cmocka_unit_test_setup_teardown(test_acpigen_scope_with_contents, setup_acpigen,
						teardown_acpigen),
		cmocka_unit_test_setup_teardown(test_acpigen_pop_len_boundaries, setup_acpigen,
						teardown_acpigen),
		cmocka_unit_test_setup_teardown(test_acpigen_primitives_and_namestrings,
						setup_acpigen, teardown_acpigen),
		cmocka_unit_test_setup_teardown(test_acpigen_uuid_and_dsm, setup_acpigen,
						teardown_acpigen),
		cmocka_unit_test_setup_teardown(test_acpigen_fields_opregion_mutex,
						setup_acpigen, teardown_acpigen),
		cmocka_unit_test_setup_teardown(test_acpigen_scopes_processors_power_sleep,
						setup_acpigen, teardown_acpigen),
		cmocka_unit_test_setup_teardown(test_acpigen_power_perf_usb_soundwire,
						setup_acpigen, teardown_acpigen),
		cmocka_unit_test_setup_teardown(test_acpigen_resources_and_mainboard,
						setup_acpigen, teardown_acpigen),
		cmocka_unit_test_setup_teardown(
			test_acpigen_ops_conditionals_buffers_rom_gpio,
			setup_acpigen, teardown_acpigen),
	};

	return cb_run_group_tests(tests, NULL, NULL);
}
