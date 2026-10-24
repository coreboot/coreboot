/* SPDX-License-Identifier: GPL-2.0-only */

#include <opensil_config.h>
#include <APOB/Common/ApobCmn.h>
#include <tests/test.h>
#include <vendorcode/amd/opensil/opensil.h>
#include <xPRF-api.h>

static APOB_SYSTEM_MEMORY_MAP_TYPE_STRUCT map;
static uint32_t reported;
static SIL_STATUS status;
static bool missing_holes;

SIL_STATUS xPrfGetSystemMemoryMap(uint32_t *count, uint64_t *top, void **holes)
{
	*count = reported;
	*top = 8ULL * GiB;
	*holes = missing_holes ? NULL : &map;
	return status;
}

void SIL_STATUS_report(const char *function, const int value)
{
	assert_string_equal(function, "xPrfGetSystemMemoryMap");
	assert_int_equal(value, status);
}

static void test_hole_count_boundary(void **state)
{
	const uint32_t capacity = ARRAY_SIZE(((SYSTEM_MEMORY_MAP *)0)->HoleInfo) +
		ARRAY_SIZE(map.AdditionalHoleInfo);
	const uint32_t counts[] = {0, capacity, capacity + 1, UINT32_MAX};

	for (size_t i = 0; i < ARRAY_SIZE(counts); i++) {
		uint32_t count = 123;
		uint64_t top = 123;
		void *holes = NULL;

		reported = counts[i];
		status = SilPass;
		opensil_get_hole_info(&count, &top, &holes);
		if (reported <= capacity) {
			assert_int_equal(count, reported);
			assert_int_equal(top, 8ULL * GiB);
			assert_ptr_equal(holes, &map);
		} else {
			assert_int_equal(count, 0);
			assert_int_equal(top, 0);
			assert_null(holes);
		}
	}
}

static void test_error_discards_partial_outputs(void **state)
{
	uint32_t count = 123;
	uint64_t top = 123;
	void *holes = missing_holes ? NULL : &map;

	reported = 1;
	status = SilNotFound;
	opensil_get_hole_info(&count, &top, &holes);
	assert_int_equal(count, 0);
	assert_int_equal(top, 0);
	assert_null(holes);
}

static void test_missing_hole_array(void **state)
{
	uint32_t count;
	uint64_t top;
	void *holes;

	missing_holes = true;
	status = SilPass;
	reported = 1;
	opensil_get_hole_info(&count, &top, &holes);
	assert_int_equal(count, 0);
	assert_int_equal(top, 0);
	assert_null(holes);
	reported = 0;
	opensil_get_hole_info(&count, &top, &holes);
	assert_int_equal(count, 0);
	assert_int_equal(top, 8ULL * GiB);
	assert_null(holes);
	missing_holes = false;
}

int main(void)
{
	const struct CMUnitTest tests[] = {
		cmocka_unit_test(test_hole_count_boundary),
		cmocka_unit_test(test_error_discards_partial_outputs),
		cmocka_unit_test(test_missing_hole_array),
	};
	return cb_run_group_tests(tests, NULL, NULL);
}
