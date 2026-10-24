/* SPDX-License-Identifier: GPL-2.0-only */

#include <cbmem.h>
#include <cpu/amd/mtrr.h>
#include <device/device.h>
#include <drivers/amd/opensil/opensil.h>
#include <string.h>
#include <tests/test.h>
#include <vendorcode/amd/opensil/opensil.h>

/* Layout supplied by openSIL through opensil_get_hole_info(). */
static struct memory_hole {
	uint64_t base, size;
	uint32_t type, reserved;
} holes[8];
static uint32_t hole_count;
static bool missing_holes;
static uint64_t top;
static unsigned int range_count;
static struct {
	uint64_t base, size;
	unsigned long flags;
} ranges[20];

uintptr_t cbmem_top(void)
{
	return 3ULL * GiB;
}

msr_t opensil_memory_rdmsr(unsigned int index)
{
	assert_int_equal(index, TOP_MEM_MSR);
	return (msr_t) { .lo = 3ULL * GiB };
}

void opensil_get_hole_info(uint32_t *count, uint64_t *top_of_mem, void **info)
{
	*count = hole_count;
	*top_of_mem = top;
	*info = hole_count && !missing_holes ? holes : NULL;
}

const char *opensil_get_hole_info_type(uint32_t type)
{
	static const char *const names[] = { "Reserved", "MMIO", "UMA" };

	assert_true(type < ARRAY_SIZE(names));
	return names[type];
}

const struct resource *resource_range_idx(struct device *dev, unsigned long index,
					uint64_t base, uint64_t size, unsigned long flags)
{
	assert_true(range_count < ARRAY_SIZE(ranges));
	assert_int_equal(index, 7 + range_count);
	assert_true(size > 0);
	ranges[range_count].base = base;
	ranges[range_count].size = size;
	ranges[range_count++].flags = flags;
	return NULL;
}

static int setup(void **state)
{
	memset(holes, 0, sizeof(holes));
	memset(ranges, 0, sizeof(ranges));
	hole_count = 0;
	missing_holes = false;
	range_count = 0;
	top = 12ULL * GiB;
	return 0;
}

static void emit(void)
{
	unsigned long index = 7;
	struct device dev = {0};

	amd_opensil_add_memmap(&dev, &index);
	assert_int_equal(index, 7 + range_count);
	for (unsigned int i = 0; i < range_count; i++) {
		assert_true(ranges[i].base >= 4ULL * GiB);
		assert_true(ranges[i].base + ranges[i].size <= top);
		if (i)
			assert_int_equal(ranges[i - 1].base + ranges[i - 1].size,
					 ranges[i].base);
	}
}

static void check_range(unsigned int i, uint64_t base, uint64_t size, unsigned int type)
{
	unsigned long flags = IORESOURCE_MEM | IORESOURCE_FIXED | IORESOURCE_STORED;

	if (type != 1)
		flags |= IORESOURCE_CACHEABLE;
	if (type != 2)
		flags |= IORESOURCE_RESERVE;
	assert_true(i < range_count);
	assert_int_equal(ranges[i].base, base);
	assert_int_equal(ranges[i].size, size);
	assert_int_equal(ranges[i].flags, flags);
}

static void test_unsorted_disjoint_holes(void **state)
{
	holes[0] = (struct memory_hole) { 9ULL * GiB, GiB, 0 };
	holes[1] = (struct memory_hole) { 5ULL * GiB, GiB, 1 };
	hole_count = 2;
	emit();
	assert_int_equal(range_count, 5);
	check_range(0, 4ULL * GiB, GiB, 2);
	check_range(1, 5ULL * GiB, GiB, 1);
	check_range(2, 6ULL * GiB, 3ULL * GiB, 2);
	check_range(3, 9ULL * GiB, GiB, 0);
	check_range(4, 10ULL * GiB, 2ULL * GiB, 2);
}

static void test_overlapping_types_and_equal_bases(void **state)
{
	holes[0] = (struct memory_hole) { 5ULL * GiB, 5ULL * GiB, 0 };
	holes[1] = (struct memory_hole) { 6ULL * GiB, 2ULL * GiB, 1 };
	holes[2] = (struct memory_hole) { 6ULL * GiB, 3ULL * GiB, 2 };
	hole_count = 3;
	emit();
	assert_int_equal(range_count, 5);
	check_range(0, 4ULL * GiB, GiB, 2);
	check_range(1, 5ULL * GiB, GiB, 0);
	check_range(2, 6ULL * GiB, 3ULL * GiB, 1);
	check_range(3, 9ULL * GiB, GiB, 0);
	check_range(4, 10ULL * GiB, 2ULL * GiB, 2);
}

static void test_clip_and_ignore_empty_holes(void **state)
{
	holes[0] = (struct memory_hole) { 3ULL * GiB, 2ULL * GiB, 0 };
	holes[1] = (struct memory_hole) { 11ULL * GiB, 4ULL * GiB, 2 };
	holes[2] = (struct memory_hole) { 20ULL * GiB, GiB, 1 };
	holes[3] = (struct memory_hole) { 7ULL * GiB, 0, 1 };
	hole_count = 4;
	emit();
	assert_int_equal(range_count, 3);
	check_range(0, 4ULL * GiB, GiB, 0);
	check_range(1, 5ULL * GiB, 6ULL * GiB, 2);
	check_range(2, 11ULL * GiB, GiB, 1);
}

static void test_wrapping_extent_omits_upper_memory(void **state)
{
	holes[0] = (struct memory_hole) { UINT64_MAX - 0x1000, 0x2000, 0 };
	hole_count = 1;
	emit();
	assert_int_equal(range_count, 0);
}

static void test_no_holes(void **state)
{
	emit();
	assert_int_equal(range_count, 1);
	check_range(0, 4ULL * GiB, 8ULL * GiB, 2);
	top = 3ULL * GiB;
	range_count = 0;
	emit();
	assert_int_equal(range_count, 0);
}

static void test_coalesce_same_kind(void **state)
{
	/* Adjacent, nested and overlapping descriptors of the same resource kind. */
	for (unsigned int type = 0; type < 3; type++) {
		holes[0] = (struct memory_hole) { 6ULL * GiB, GiB, type };
		holes[1] = (struct memory_hole) { 5ULL * GiB, 3ULL * GiB, type };
		holes[2] = (struct memory_hole) { 8ULL * GiB, GiB, type };
		holes[3] = (struct memory_hole) { 7ULL * GiB, 3ULL * GiB, type };
		hole_count = 4;
		range_count = 0;
		emit();
		assert_int_equal(range_count, 3);
		check_range(0, 4ULL * GiB, GiB, 2);
		check_range(1, 5ULL * GiB, 5ULL * GiB, type ? 1 : 0);
		check_range(2, 10ULL * GiB, 2ULL * GiB, 2);
	}
}

static void test_invalid_map_omits_upper_memory(void **state)
{
	hole_count = CONFIG_OPENSIL_MAX_HOLES + 1;
	emit();
	assert_int_equal(range_count, 0);
	hole_count = 1;
	missing_holes = true;
	emit();
	assert_int_equal(range_count, 0);
	/* The Turin adapter clears all three outputs when rejecting a map. */
	hole_count = 0;
	top = 0;
	emit();
	assert_int_equal(range_count, 0);
}

int main(void)
{
	const struct CMUnitTest tests[] = {
		cmocka_unit_test_setup(test_unsorted_disjoint_holes, setup),
		cmocka_unit_test_setup(test_overlapping_types_and_equal_bases, setup),
		cmocka_unit_test_setup(test_clip_and_ignore_empty_holes, setup),
		cmocka_unit_test_setup(test_wrapping_extent_omits_upper_memory, setup),
		cmocka_unit_test_setup(test_no_holes, setup),
		cmocka_unit_test_setup(test_coalesce_same_kind, setup),
		cmocka_unit_test_setup(test_invalid_map_omits_upper_memory, setup),
	};
	return cb_run_group_tests(tests, NULL, NULL);
}
