/* SPDX-License-Identifier: GPL-2.0-only */

#include <boardid.h>
#include <bootmem.h>
#include <commonlib/device_tree.h>
#include <commonlib/helpers.h>
#include <endian.h>
#include <fit.h>
#include <identity.h>
#include <stdlib.h>
#include <string.h>
#include <tests/test.h>
#include <types.h>

static uint32_t mock_board_id = UNDEFINED_STRAPPING_ID;
static uint32_t mock_sku_id = UNDEFINED_STRAPPING_ID;

uint32_t board_id(void)
{
	return mock_board_id;
}

uint32_t sku_id(void)
{
	return mock_sku_id;
}

bool bootmem_walk_os_mem(range_action_t action, void *arg)
{
	struct range_entry ram = {0};
	struct range_entry rsvd = {0};

	/* 2.5 GiB RAM range starting at 256 MiB: splits across 2 GiB max_range(1) */
	range_entry_init(&ram, 0x10000000ULL, 0xb0000000ULL, BM_MEM_RAM);
	/* 1 MiB reserved range at 0x7f000000 */
	range_entry_init(&rsvd, 0x7f000000ULL, 0x7f100000ULL, BM_MEM_RESERVED);

	if (!action(&ram, arg))
		return true;
	if (!action(&rsvd, arg))
		return true;
	return false;
}

#include "../lib/fit.c"

static void free_fit_lists(void)
{
	struct list_node *node;

	while ((node = list_pop(&config_nodes)) != NULL) {
		struct fit_config_node *cfg =
			container_of(node, struct fit_config_node, list_node);
		struct list_node *ovl;

		while ((ovl = list_pop(&cfg->overlays)) != NULL)
			free(container_of(ovl, struct fit_overlay_chain, list_node));
		free(cfg);
	}
	while ((node = list_pop(&image_nodes)) != NULL)
		free(container_of(node, struct fit_image_node, list_node));
	while ((node = list_pop(&compat_strings)) != NULL) {
		struct compat_string_entry *compat =
			container_of(node, struct compat_string_entry, list_node);
		free((void *)compat->compat_string);
		free(compat);
	}
	memset(&image_nodes, 0, sizeof(image_nodes));
	memset(&config_nodes, 0, sizeof(config_nodes));
	memset(&compat_strings, 0, sizeof(compat_strings));
}

static int setup_fit_test(void **state)
{
	(void)state;
	free_fit_lists();
	mock_board_id = UNDEFINED_STRAPPING_ID;
	mock_sku_id = UNDEFINED_STRAPPING_ID;
	return 0;
}

static int teardown_fit_test(void **state)
{
	(void)state;
	free_fit_lists();
	return 0;
}

static void *flatten_tree(const struct device_tree *tree)
{
	uint32_t sz = dt_flat_size(tree);
	void *blob = xzalloc(sz);

	dt_flatten(tree, blob);
	return blob;
}

static struct device_tree_node *add_fit_image(struct device_tree *tree, const char *name,
					      void *data, size_t size, const char *comp)
{
	char path[64];
	struct device_tree_node *node;

	snprintf(path, sizeof(path), "/images/%s", name);
	node = dt_find_node_by_path(tree, path, NULL, NULL, 1);
	if (data)
		dt_add_bin_prop(node, "data", data, size);
	if (comp)
		dt_add_string_prop(node, "compression", comp);
	return node;
}

static void test_fit_load_invalid_and_empty(void **state)
{
	uint32_t bad_blob[16] = { 0x12345678 };
	struct device_tree *tree;
	void *blob;

	(void)state;

	/* Invalid FDT magic returns NULL */
	assert_null(fit_load(bad_blob));

	/* Valid empty FDT with no /images or /configurations returns NULL */
	tree = dt_create_empty();
	blob = flatten_tree(tree);
	assert_null(fit_load(blob));
	free(blob);
}

static void test_fit_compat_ranking_and_overlays(void **state)
{
	uint8_t kern_data[] = { 1, 2, 3, 4 };
	uint8_t fdt_data[] = { 5, 6, 7, 8 };
	uint8_t ovl_data[] = { 9, 10 };
	uint8_t ramdisk_data[] = { 11, 12 };
	char fdt_with_ovl[] = "fdt-base\0ovl-1";
	char fdt_missing_ovl[] = "fdt-base\0ovl-missing";
	char multi_compat[] = "other,board\0google,test-board-rev2-sku5";
	struct device_tree *tree = dt_create_empty();
	struct device_tree_node *cfg;
	struct fit_config_node *chosen;
	void *blob;

	(void)state;
	mock_board_id = 2;
	mock_sku_id = 5;

	add_fit_image(tree, "kern-1", kern_data, sizeof(kern_data), "lz4");
	add_fit_image(tree, "fdt-base", fdt_data, sizeof(fdt_data), "none");
	add_fit_image(tree, "ovl-1", ovl_data, sizeof(ovl_data), "lzma");
	add_fit_image(tree, "ramdisk-ok", ramdisk_data, sizeof(ramdisk_data), "lz4");
	add_fit_image(tree, "ramdisk-bad", ramdisk_data, sizeof(ramdisk_data), "zstd");

	cfg = dt_find_node_by_path(tree, "/configurations", NULL, NULL, 1);
	dt_add_string_prop(cfg, "default", "cfg-generic");

	/* Skipped configs: missing kernel, missing fdt/overlay, unsupported ramdisk */
	cfg = dt_find_node_by_path(tree, "/configurations/cfg-no-kern", NULL, NULL, 1);
	dt_add_string_prop(cfg, "fdt", "fdt-base");
	dt_add_string_prop(cfg, "compatible", "google,test-board-rev2-sku5");

	cfg = dt_find_node_by_path(tree, "/configurations/cfg-missing-fdt", NULL, NULL, 1);
	dt_add_string_prop(cfg, "kernel", "kern-1");
	dt_add_string_prop(cfg, "fdt", "no-such-fdt");
	dt_add_string_prop(cfg, "compatible", "google,test-board-rev2-sku5");

	cfg = dt_find_node_by_path(tree, "/configurations/cfg-missing-ovl", NULL, NULL, 1);
	dt_add_string_prop(cfg, "kernel", "kern-1");
	dt_add_bin_prop(cfg, "fdt", fdt_missing_ovl, sizeof(fdt_missing_ovl));
	dt_add_string_prop(cfg, "compatible", "google,test-board-rev2-sku5");

	cfg = dt_find_node_by_path(tree, "/configurations/cfg-bad-ramdisk", NULL, NULL, 1);
	dt_add_string_prop(cfg, "kernel", "kern-1");
	dt_add_string_prop(cfg, "fdt", "fdt-base");
	dt_add_string_prop(cfg, "ramdisk", "ramdisk-bad");
	dt_add_string_prop(cfg, "compatible", "google,test-board-rev2-sku5");

	/* Lower-rank generic match vs higher-rank rev2-sku5 match with overlay + ramdisk */
	cfg = dt_find_node_by_path(tree, "/configurations/cfg-generic", NULL, NULL, 1);
	dt_add_string_prop(cfg, "kernel", "kern-1");
	dt_add_string_prop(cfg, "fdt", "fdt-base");
	dt_add_string_prop(cfg, "compatible", "google,test-board");

	cfg = dt_find_node_by_path(tree, "/configurations/cfg-exact", NULL, NULL, 1);
	dt_add_string_prop(cfg, "kernel", "kern-1");
	dt_add_bin_prop(cfg, "fdt", fdt_with_ovl, sizeof(fdt_with_ovl));
	dt_add_string_prop(cfg, "ramdisk", "ramdisk-ok");
	dt_add_bin_prop(cfg, "compatible", multi_compat, sizeof(multi_compat));

	blob = flatten_tree(tree);
	chosen = fit_load(blob);
	assert_non_null(chosen);
	assert_string_equal(chosen->name, "cfg-exact");
	assert_int_equal(chosen->compat_pos, 1);
	assert_string_equal(chosen->compat_string, "google,test-board-rev2-sku5");
	assert_int_equal(chosen->kernel->compression, CBFS_COMPRESS_LZ4);
	assert_non_null(chosen->ramdisk);
	assert_false(list_is_empty(&chosen->overlays));
	free(blob);
}

static void test_fit_custom_compat_and_default_fallback(void **state)
{
	static uint8_t dummy[] = { 0xaa };
	struct device_tree *tree = dt_create_empty();
	struct device_tree_node *cfg;
	struct fit_config_node *chosen;
	void *blob;

	(void)state;
	add_fit_image(tree, "kern-1", dummy, sizeof(dummy), NULL);
	add_fit_image(tree, "fdt-1", dummy, sizeof(dummy), "none");

	cfg = dt_find_node_by_path(tree, "/configurations", NULL, NULL, 1);
	dt_add_string_prop(cfg, "default", "cfg-default");

	cfg = dt_find_node_by_path(tree, "/configurations/cfg-default", NULL, NULL, 1);
	dt_add_string_prop(cfg, "kernel", "kern-1");
	dt_add_string_prop(cfg, "fdt", "fdt-1");
	dt_add_string_prop(cfg, "compatible", "unmatched,board");

	cfg = dt_find_node_by_path(tree, "/configurations/cfg-custom", NULL, NULL, 1);
	dt_add_string_prop(cfg, "kernel", "kern-1");
	dt_add_string_prop(cfg, "fdt", "fdt-1");
	dt_add_string_prop(cfg, "compatible", "oem-co,my-board");

	blob = flatten_tree(tree);

	/* Without custom compat string, falls back to default config */
	chosen = fit_load(blob);
	assert_non_null(chosen);
	assert_string_equal(chosen->name, "cfg-default");

	/* Reset and register custom compat string with uppercase, '_', and space */
	setup_fit_test(state);
	fit_add_compat_string("OEM_Co,My Board");
	chosen = fit_load(blob);
	assert_non_null(chosen);
	assert_string_equal(chosen->name, "cfg-custom");
	assert_string_equal(chosen->compat_string, "oem-co,my-board");

	free(blob);
}

static void test_fit_legacy_fdt_compat_extraction(void **state)
{
	uint8_t kern_data[] = { 1, 2 };
	uint8_t ovl_data[] = { 3, 4 };
	char legacy_ovl_prop[] = "fdt-good\0ovl-1";
	struct device_tree *good_fdt = dt_create_empty();
	struct device_tree *no_compat_fdt = dt_create_empty();
	struct device_tree *tree = dt_create_empty();
	struct fdt_header bad_struct_fdt = {
		.magic = htobe32(FDT_HEADER_MAGIC),
		.totalsize = htobe32(sizeof(struct fdt_header) + sizeof(uint32_t)),
		.structure_offset = htobe32(sizeof(struct fdt_header)),
		.structure_size = htobe32(sizeof(uint32_t)),
		.reserve_map_offset = htobe32(sizeof(struct fdt_header)),
		.version = htobe32(FDT_SUPPORTED_VERSION),
		.last_comp_version = htobe32(16),
	};
	uint8_t bad_struct_buf[sizeof(struct fdt_header) + sizeof(uint32_t)];
	uint32_t end_tok = htobe32(FDT_TOKEN_END);
	void *good_fdt_blob;
	void *no_compat_fdt_blob;
	void *fit_blob;
	struct device_tree_node *cfg;
	struct fit_config_node *chosen;

	(void)state;

	/* Embedded FDT with preceding property ("model") + "compatible" */
	dt_add_string_prop(good_fdt->root, "model", "Test Model");
	dt_add_string_prop(good_fdt->root, "compatible", "google,test-board");
	good_fdt_blob = flatten_tree(good_fdt);

	/* Embedded FDT with no "compatible" property */
	dt_add_string_prop(no_compat_fdt->root, "model", "No Compat");
	no_compat_fdt_blob = flatten_tree(no_compat_fdt);

	/* Embedded FDT whose structure block starts directly with FDT_TOKEN_END */
	memcpy(bad_struct_buf, &bad_struct_fdt, sizeof(bad_struct_fdt));
	memcpy(bad_struct_buf + sizeof(bad_struct_fdt), &end_tok, sizeof(end_tok));

	add_fit_image(tree, "kern-1", kern_data, sizeof(kern_data), "none");
	add_fit_image(tree, "ovl-1", ovl_data, sizeof(ovl_data), "none");
	add_fit_image(tree, "fdt-compressed", good_fdt_blob, dt_flat_size(good_fdt), "lz4");
	add_fit_image(tree, "fdt-nocompat", no_compat_fdt_blob,
		      dt_flat_size(no_compat_fdt), "none");
	add_fit_image(tree, "fdt-badroot", bad_struct_buf, sizeof(bad_struct_buf), "none");
	add_fit_image(tree, "fdt-good", good_fdt_blob, dt_flat_size(good_fdt), "none");

	/* Legacy config with compressed FDT -> rejected */
	cfg = dt_find_node_by_path(tree, "/configurations/cfg-comp", NULL, NULL, 1);
	dt_add_string_prop(cfg, "kernel", "kern-1");
	dt_add_string_prop(cfg, "fdt", "fdt-compressed");

	/* Legacy config with overlay -> rejected */
	cfg = dt_find_node_by_path(tree, "/configurations/cfg-ovl", NULL, NULL, 1);
	dt_add_string_prop(cfg, "kernel", "kern-1");
	dt_add_bin_prop(cfg, "fdt", legacy_ovl_prop, sizeof(legacy_ovl_prop));

	/* Legacy config with FDT missing root node name -> rejected */
	cfg = dt_find_node_by_path(tree, "/configurations/cfg-badroot", NULL, NULL, 1);
	dt_add_string_prop(cfg, "kernel", "kern-1");
	dt_add_string_prop(cfg, "fdt", "fdt-badroot");

	/* Legacy config with FDT missing compatible property -> rejected */
	cfg = dt_find_node_by_path(tree, "/configurations/cfg-nocompat", NULL, NULL, 1);
	dt_add_string_prop(cfg, "kernel", "kern-1");
	dt_add_string_prop(cfg, "fdt", "fdt-nocompat");

	/* Valid legacy config extracts compatible from embedded uncompressed FDT */
	cfg = dt_find_node_by_path(tree, "/configurations/cfg-legacy-ok", NULL, NULL, 1);
	dt_add_string_prop(cfg, "kernel", "kern-1");
	dt_add_string_prop(cfg, "fdt", "fdt-good");

	fit_blob = flatten_tree(tree);
	chosen = fit_load(fit_blob);
	assert_non_null(chosen);
	assert_string_equal(chosen->name, "cfg-legacy-ok");
	assert_string_equal(chosen->compat_string, "google,test-board");

	free(fit_blob);
	free(no_compat_fdt_blob);
	free(good_fdt_blob);
}

static void test_fit_devicetree_updates(void **state)
{
	struct device_tree *tree = dt_create_empty();
	struct device_tree_node *old_mem;
	struct device_tree_node *chosen;
	struct device_tree_node *mem_node = NULL;
	struct device_tree_node *child;
	struct device_tree_reserve_map_entry *rsvd;
	struct device_tree_region regs[4] = {0};
	const void *initrd_start = NULL;
	const void *initrd_end = NULL;
	size_t len = 0;
	size_t reg_count;

	(void)state;

	dt_add_u32_prop(tree->root, "#address-cells", 1);
	dt_add_u32_prop(tree->root, "#size-cells", 1);

	/* Preexisting memory node with stale reg must be replaced by fit_update_memory() */
	old_mem = dt_find_node_by_path(tree, "/memory@0", NULL, NULL, 1);
	dt_add_string_prop(old_mem, "device_type", "memory");
	dt_add_u32_prop(old_mem, "stale", 1);

	/* Non-memory sibling node must be preserved */
	child = dt_find_node_by_path(tree, "/soc", NULL, NULL, 1);
	dt_add_string_prop(child, "device_type", "soc");

	fit_update_chosen(tree, "console=ttyS0 root=/dev/mmcblk0p1");
	fit_add_ramdisk(tree, (void *)(uintptr_t)0x90000000UL, 0x00400000);
	fit_update_memory(tree);

	chosen = dt_find_node_by_path(tree, "/chosen", NULL, NULL, 0);
	assert_non_null(chosen);
	assert_string_equal(dt_find_string_prop(chosen, "bootargs"),
			    "console=ttyS0 root=/dev/mmcblk0p1");

	dt_find_bin_prop(chosen, "linux,initrd-start", &initrd_start, &len);
	assert_int_equal(len, sizeof(uint64_t));
	assert_int_equal(be64dec(initrd_start), 0x90000000ULL);

	dt_find_bin_prop(chosen, "linux,initrd-end", &initrd_end, &len);
	assert_int_equal(len, sizeof(uint64_t));
	assert_int_equal(be64dec(initrd_end), 0x90400000ULL);

	/* Old /memory@0 removed; new /memory has 2 split regions (2 GiB + 512 MiB) */
	assert_null(dt_find_node_by_path(tree, "/memory@0", NULL, NULL, 0));
	assert_non_null(dt_find_node_by_path(tree, "/soc", NULL, NULL, 0));

	mem_node = dt_find_node_by_path(tree, "/memory", NULL, NULL, 0);
	assert_non_null(mem_node);
	assert_string_equal(dt_find_string_prop(mem_node, "device_type"), "memory");
	reg_count = dt_read_reg_prop(mem_node, 1, 1, regs, ARRAY_SIZE(regs));
	assert_int_equal(reg_count, 2);
	assert_int_equal(regs[0].addr, 0x10000000ULL);
	assert_int_equal(regs[0].size, 0x80000000ULL);
	assert_int_equal(regs[1].addr, 0x90000000ULL);
	assert_int_equal(regs[1].size, 0x20000000ULL);

	/* Reserved region [0x7f000000, +0x100000) recorded in tree->reserve_map */
	assert_false(list_is_empty(&tree->reserve_map));
	rsvd = NULL;
	list_for_each(rsvd, tree->reserve_map, list_node) {
		assert_int_equal(rsvd->start, 0x7f000000ULL);
		assert_int_equal(rsvd->size, 0x00100000ULL);
		break;
	}
	assert_non_null(rsvd);
}

int main(void)
{
	const struct CMUnitTest tests[] = {
		cmocka_unit_test_setup_teardown(test_fit_load_invalid_and_empty,
						setup_fit_test, teardown_fit_test),
		cmocka_unit_test_setup_teardown(test_fit_compat_ranking_and_overlays,
						setup_fit_test, teardown_fit_test),
		cmocka_unit_test_setup_teardown(test_fit_custom_compat_and_default_fallback,
						setup_fit_test, teardown_fit_test),
		cmocka_unit_test_setup_teardown(test_fit_legacy_fdt_compat_extraction,
						setup_fit_test, teardown_fit_test),
		cmocka_unit_test_setup_teardown(test_fit_devicetree_updates,
						setup_fit_test, teardown_fit_test),
	};

	return cb_run_group_tests(tests, NULL, NULL);
}
