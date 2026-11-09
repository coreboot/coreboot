/* SPDX-License-Identifier: GPL-2.0-only */

#include <FCH/FchMultiFch-api.h>
#include <soc/gpio.h>
#include <tests/test.h>

static FCHMULTIFCH_OUTPUT_BLK fch;
static bool fch_data_present;
static unsigned int accesses;

void *SilFindStructure(SIL_DATA_BLOCK_ID id, uint16_t instance)
{
	assert_int_equal(id, SilId_MultiFchClass);
	assert_int_equal(instance, SIL_RESERVED_0358);
	return fch_data_present ? &fch : NULL;
}

uint8_t gpio_test_read8(uintptr_t addr)
{
	accesses++;
	check_expected_uint(addr);
	return mock_type(uint8_t);
}

void gpio_test_write8(uintptr_t addr, uint8_t value)
{
	accesses++;
	check_expected_uint(addr);
	check_expected_uint(value);
}

static int setup(void **state)
{
	fch = (FCHMULTIFCH_OUTPUT_BLK) {
		.NumberOfSockets = 2, .NumberOfDiePerSocket = 1, .ArraySize = 2,
		.HasFchModule = { 1, 1 },
		.FchAcpiMmioBase = { 0xfed80000, 0xfec10000 },
	};
	fch_data_present = true;
	accesses = 0;
	return 0;
}

static void expect_pin(uintptr_t control, uintptr_t mux, uint8_t before,
		       uint8_t after, uint8_t function)
{
	expect_uint_value(gpio_test_read8, addr, control);
	will_return(gpio_test_read8, before);
	expect_uint_value(gpio_test_write8, addr, control);
	expect_uint_value(gpio_test_write8, value, after);
	expect_uint_value(gpio_test_write8, addr, mux);
	expect_uint_value(gpio_test_write8, value, function);
	expect_uint_value(gpio_test_read8, addr, mux);
	will_return(gpio_test_read8, function);
}

static void test_socket_and_remote_banks(void **state)
{
	/* Only the control byte and mux are accessed; status bytes stay untouched. */
	expect_pin(0xfed81512, 0xfed80d04, 0xff, 0xcf, 1);
	assert_int_equal(turin_gpio_configure(0, GPIO_4, GPIO_4_IOMUX_SATA_ACT_L,
			GPIO_PULL_MASK, 0), CB_SUCCESS);
	expect_pin(0xfec116b6, 0xfec10d6d, 0x6f, 0x9f, 2);
	assert_int_equal(turin_gpio_configure(1, GPIO_109, GPIO_109_IOMUX_GPIOxx,
			GPIO_PULL_MASK | GPIO_OUTPUT_MASK,
			GPIO_PULLUP_ENABLE | GPIO_OUTPUT_ENABLE), CB_SUCCESS);
	expect_pin(0xfec11206, 0xfec112c1, 0xff, 0xcf, 1);
	assert_int_equal(turin_gpio_configure(1, GPIO_257, GPIO_257_IOMUX_SGPIO1_CLK,
			GPIO_PULL_MASK, 0), CB_SUCCESS);
	assert_int_equal(accesses, 12);
}

static void reject_pin(void)
{
	assert_int_equal(turin_gpio_configure(1, GPIO_4, GPIO_4_IOMUX_SATA_ACT_L,
			GPIO_PULL_MASK, 0), CB_ERR);
	assert_int_equal(accesses, 0);
}

static void test_missing_or_invalid_socket(void **state)
{
	fch_data_present = false;
	reject_pin();
	fch_data_present = true;
	fch.NumberOfSockets = 0;
	reject_pin();
	fch.NumberOfSockets = 3;
	reject_pin();
	fch.NumberOfSockets = fch.ArraySize = 1;
	reject_pin();
	fch.NumberOfSockets = fch.ArraySize = 2;
	fch.HasFchModule[1] = 0;
	reject_pin();
	fch.HasFchModule[1] = 1;
	fch.NumberOfDiePerSocket = 2;
	reject_pin();
	fch.NumberOfDiePerSocket = 1;
	fch.ArraySize = 1;
	reject_pin();
}

static void test_invalid_apertures_and_fields(void **state)
{
	const uint64_t bases[] = { 0, 0xfec10001, UINT64_MAX & ~0xffffULL };

	for (size_t i = 0; i < ARRAY_SIZE(bases); i++) {
		fch.FchAcpiMmioBase[1] = bases[i];
		reject_pin();
	}
	fch.FchAcpiMmioBase[1] = 0xfec10000;
	assert_int_equal(turin_gpio_configure(1, SOC_GPIO_TOTAL_PINS, 0, 0, 0), CB_ERR);
	assert_int_equal(turin_gpio_configure(1, GPIO_4, 4, 0, 0), CB_ERR);
	assert_int_equal(turin_gpio_configure(1, GPIO_4, 0, GPIO_INT_STATUS, 0), CB_ERR);
	assert_int_equal(turin_gpio_configure(1, GPIO_4, 0, 0, GPIO_OUTPUT_ENABLE), CB_ERR);
	assert_int_equal(accesses, 0);
}

static void test_gpio_gaps(void **state)
{
	const unsigned int gaps[] = {
		7, 8, 11, 15, 18, 25, 33, 39, 41, 43, 63, 64, 69, 71, 73,
		77, 83, 93, 103, 111, 112, 127, 128, 153, 191, 192, 255, 262, 263,
		267, UINT32_MAX,
	};

	for (size_t i = 0; i < ARRAY_SIZE(gaps); i++)
		assert_int_equal(turin_gpio_configure(0, gaps[i], 0, 0, 0), CB_ERR);
	assert_int_equal(accesses, 0);
}

static void test_aperture_and_pin_boundaries(void **state)
{
	/* Highest base whose entire 64 KiB window fits, and the last remote pin. */
	fch.FchAcpiMmioBase[1] = ALIGN_DOWN(UINTPTR_MAX - 64 * KiB, 64 * KiB);
	expect_pin(fch.FchAcpiMmioBase[1] + 0x122a,
		   fch.FchAcpiMmioBase[1] + 0x12ca, 0xff, 0xcf, 1);
	assert_int_equal(turin_gpio_configure(1, GPIO_266, GPIO_266_IOMUX_GPIOxx,
			GPIO_PULL_MASK, 0), CB_SUCCESS);
	assert_int_equal(accesses, 4);
}

int main(void)
{
	const struct CMUnitTest tests[] = {
		cmocka_unit_test_setup(test_socket_and_remote_banks, setup),
		cmocka_unit_test_setup(test_missing_or_invalid_socket, setup),
		cmocka_unit_test_setup(test_invalid_apertures_and_fields, setup),
		cmocka_unit_test_setup(test_gpio_gaps, setup),
		cmocka_unit_test_setup(test_aperture_and_pin_boundaries, setup),
	};
	return cmocka_run_group_tests(tests, NULL, NULL);
}
