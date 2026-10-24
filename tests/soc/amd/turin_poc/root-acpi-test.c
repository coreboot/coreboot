/* SPDX-License-Identifier: GPL-2.0-only */

#include <acpi/acpi_device.h>
#include <acpi/acpigen.h>
#include <acpi/acpigen_pci.h>
#include <amdblocks/acpi.h>
#include <amdblocks/data_fabric.h>
#include <device/device.h>
#include <soc/acpi.h>
#include <tests/test.h>

static struct device domain;
static struct bus bus, parent_bus;
static bool path_present;
static unsigned int resource_calls;
static char aml[256];

const char *acpi_device_path(const struct device *dev)
{
	assert_ptr_equal(dev, &domain);
	return path_present ? "\\_SB.S0B0" : NULL;
}

const char *acpi_device_name(const struct device *dev)
{
	assert_ptr_equal(dev, &domain);
	return "S0B0";
}

void amd_pci_domain_fill_ssdt(const struct device *dev)
{
	assert_ptr_equal(dev, &domain);
	resource_calls++;
	pci_domain_fill_ssdt(dev);
}

static int setup(void **state)
{
	bus = (struct bus) { .segment_group = 3, .max_subordinate = 0xff };
	domain = (struct device) {
		.path.type = DEVICE_PATH_DOMAIN, .enabled = 1, .downstream = &bus,
		.upstream = &parent_bus,
	};
	path_present = true;
	resource_calls = 0;
	memset(aml, 0, sizeof(aml));
	acpigen_set_current(aml);
	return 0;
}

static void test_root_publication_without_affinity(void **state)
{
	const char store[] = { STORE_OP, BYTE_PREFIX, 0x0f, 'R', 'B', 'E', 'N' };
	const char segment[] = { '_', 'S', 'E', 'G', 0, RETURN_OP, BYTE_PREFIX, 3 };
	unsigned int segments = 0;
	bool segment_matches = false;

	turin_pci_domain_fill_ssdt(&domain);
	assert_int_equal(resource_calls, 1);
	char *end = acpigen_get_current();
	assert_true(end > aml + sizeof(store) && end < aml + sizeof(aml));
	assert_memory_equal(end - sizeof(store), store, sizeof(store));
	for (char *p = aml; p + 4 <= end; p++) {
		if (memcmp(p, "_SEG", 4))
			continue;
		segments++;
		if (p + sizeof(segment) <= end && !memcmp(p, segment, sizeof(segment)))
			segment_matches = true;
	}
	assert_int_equal(segments, 1);
	assert_true(segment_matches);
}

static void test_unnamed_root(void **state)
{
	path_present = false;
	turin_pci_domain_fill_ssdt(&domain);
	assert_int_equal(resource_calls, 0);
	assert_ptr_equal(acpigen_get_current(), aml);
}

int main(void)
{
	const struct CMUnitTest tests[] = {
		cmocka_unit_test_setup(test_root_publication_without_affinity, setup),
		cmocka_unit_test_setup(test_unnamed_root, setup),
	};
	return cb_run_group_tests(tests, NULL, NULL);
}
