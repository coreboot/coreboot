/* SPDX-License-Identifier: GPL-2.0-only */

#include <libpayload.h>

/*
 * Prefix libpayload allocator symbols so they do not collide with host libc
 * allocations performed by CMocka.
 */
void *lp_malloc(size_t size);
void lp_free(void *ptr);
void *lp_calloc(size_t nmemb, size_t size);
void *lp_realloc(void *ptr, size_t size);
void *lp_memalign(size_t align, size_t size);
void lp_halt(void);

#define malloc lp_malloc
#define free lp_free
#define calloc lp_calloc
#define realloc lp_realloc
#define memalign lp_memalign
#define halt lp_halt

#include "../../libc/malloc.c"

#undef malloc
#undef free
#undef calloc
#undef realloc
#undef memalign
#undef halt

#include <tests/test.h>

#define TEST_HEAP_SZ (64 * KiB)

__weak extern uint8_t _test_heap[];
__weak extern uint8_t _etest_heap[];
TEST_REGION(test_heap, TEST_HEAP_SZ);
TEST_SYMBOL(_heap, _test_heap);
TEST_SYMBOL(_eheap, _etest_heap);

static uint8_t test_dma_region[16 * KiB] __aligned(16);
static int halt_called;

void lp_halt(void)
{
	halt_called++;
}

static int setup_malloc_test(void **state)
{
	memset(_test_heap, 0, TEST_HEAP_SZ);
	memset(test_dma_region, 0, sizeof(test_dma_region));
	default_type.start = &_heap;
	default_type.end = &_eheap;
	default_type.align_regions = NULL;
	dma = &default_type;
	halt_called = 0;
	return 0;
}

static void test_malloc_bounds_and_exact_fit(void **state)
{
	void *p1, *p2;

	assert_null(lp_malloc(0));
	assert_null(lp_malloc(TEST_HEAP_SZ));
	assert_null(lp_malloc((size_t)MAX_SIZE + 8));

	p1 = lp_malloc(13);
	p2 = lp_malloc(7);
	assert_non_null(p1);
	assert_non_null(p2);
	assert_int_equal((uintptr_t)p1 % HDRSIZE, 0);
	assert_int_equal((uintptr_t)p2 % HDRSIZE, 0);
	assert_true(p2 > p1);

	/* Reset and allocate exact remaining usable payload (nsize == -HDRSIZE). */
	setup_malloc_test(state);
	p1 = lp_malloc(TEST_HEAP_SZ - HDRSIZE);
	assert_non_null(p1);
	assert_null(lp_malloc(8));
	lp_free(p1);
	assert_non_null(lp_malloc(TEST_HEAP_SZ - HDRSIZE));
}

static void test_calloc_zero_init_and_oom(void **state)
{
	/* Dirty payload bytes after first-word header=0 so magic initializes. */
	memset(_test_heap + HDRSIZE, 0xa5, TEST_HEAP_SZ - HDRSIZE);

	assert_null(lp_calloc(0, 16));
	assert_null(lp_calloc(TEST_HEAP_SZ, 2));

	u32 *arr = lp_calloc(32, sizeof(*arr));
	assert_non_null(arr);
	for (size_t i = 0; i < 32; i++)
		assert_int_equal(arr[i], 0);
}

static void test_free_coalescing_and_safety_guards(void **state)
{
	int stack_local = 0;
	u8 *a = lp_malloc(1024);
	u8 *b = lp_malloc(1024);
	u8 *c = lp_malloc(1024);

	assert_non_null(a);
	assert_non_null(b);
	assert_non_null(c);

	/* NULL and out-of-heap pointers must be ignored safely. */
	lp_free(NULL);
	lp_free(&stack_local);

	/* Freeing out-of-order then middle block consolidates full heap. */
	lp_free(a);
	lp_free(c);
	/* Double-free must be ignored without corrupting free block headers. */
	lp_free(a);
	lp_free(b);

	void *whole = lp_malloc(TEST_HEAP_SZ - HDRSIZE);
	assert_non_null(whole);
	lp_free(whole);

	/* Poisoned header on free() is ignored without halting. */
	a = lp_malloc(64);
	assert_non_null(a);
	*((hdrtype_t *)(a - HDRSIZE)) = 0;
	lp_free(a);
	assert_int_equal(halt_called, 0);
}

static void test_realloc_shrink_grow_overlap_and_oom(void **state)
{
	/* realloc(NULL, size) acts as malloc(size). */
	u8 *p = lp_realloc(NULL, 64);
	assert_non_null(p);
	for (size_t i = 0; i < 64; i++)
		p[i] = (u8)(i + 1);

	/* Shrink in place preserves prefix. */
	u8 *shrunk = lp_realloc(p, 32);
	assert_ptr_equal(shrunk, p);
	for (size_t i = 0; i < 32; i++)
		assert_int_equal(shrunk[i], (u8)(i + 1));

	/* Allocate barrier after shrunk so growing forces relocation. */
	u8 *barrier = lp_malloc(64);
	assert_non_null(barrier);
	u8 *moved = lp_realloc(shrunk, 128);
	assert_non_null(moved);
	assert_ptr_not_equal(moved, shrunk);
	for (size_t i = 0; i < 32; i++)
		assert_int_equal(moved[i], (u8)(i + 1));

	/*
	 * Free barrier before `moved`, then realloc `moved` so _consolidate()
	 * merges backward and exercises overlapping memmove(ret < ptr).
	 */
	lp_free(barrier);
	u8 *compacted = lp_realloc(moved, 96);
	assert_non_null(compacted);
	assert_true(compacted < moved);
	for (size_t i = 0; i < 32; i++)
		assert_int_equal(compacted[i], (u8)(i + 1));

	/* OOM realloc returns NULL; poisoned header returns NULL. */
	assert_null(lp_realloc(compacted, TEST_HEAP_SZ));
	u8 *bad = lp_malloc(32);
	assert_non_null(bad);
	*((hdrtype_t *)(bad - HDRSIZE)) = 0;
	assert_null(lp_realloc(bad, 64));
}

static void test_memalign_small_and_large_regions(void **state)
{
	void *ptrs[20];

	assert_null(lp_memalign(64, 0));
	assert_null(lp_memalign(4096, TEST_HEAP_SZ));

	/* Multi-chunk sub-1024 allocation (size=100, align=64 -> 2 chunks). */
	for (size_t i = 0; i < ARRAY_SIZE(ptrs); i++) {
		ptrs[i] = lp_memalign(64, 100);
		assert_non_null(ptrs[i]);
		assert_int_equal((uintptr_t)ptrs[i] % 64, 0);
		memset(ptrs[i], (int)(0x30 + i), 100);
	}
	for (size_t i = 0; i < ARRAY_SIZE(ptrs); i++)
		lp_free(ptrs[i]);

	/* Large aligned regions (size >= 1024 and align >= 1024). */
	void *large_sz = lp_memalign(64, 2048);
	void *large_al = lp_memalign(2048, 128);
	assert_non_null(large_sz);
	assert_non_null(large_al);
	assert_int_equal((uintptr_t)large_sz % 64, 0);
	assert_int_equal((uintptr_t)large_al % 2048, 0);
	lp_free(large_sz);
	lp_free(large_al);
}

static void test_dma_allocator(void **state)
{
	void *range_start = (void *)0x1;
	size_t range_size = 99;
	int stack_var = 0;

	assert_int_equal(dma_initialized(), 0);
	assert_int_equal(dma_coherent(&stack_var), 1);
	dma_allocator_range(&range_start, &range_size);
	assert_null(range_start);
	assert_int_equal(range_size, 0);

	init_dma_memory(test_dma_region, sizeof(test_dma_region));
	assert_int_equal(dma_initialized(), 1);
	/* Second init_dma_memory() call must be rejected without resetting dma. */
	init_dma_memory(test_dma_region, 1024);
	dma_allocator_range(&range_start, &range_size);
	assert_ptr_equal(range_start, test_dma_region);
	assert_int_equal(range_size, sizeof(test_dma_region));

	u8 *dptr = dma_malloc(128);
	u8 *dalign = dma_memalign(256, 128);
	u8 *hptr = lp_malloc(64);
	assert_non_null(dptr);
	assert_non_null(dalign);
	assert_non_null(hptr);
	assert_int_equal((uintptr_t)dalign % 256, 0);
	assert_int_equal(dma_coherent(dptr), 1);
	assert_int_equal(dma_coherent(dalign), 1);
	assert_int_equal(dma_coherent(hptr), 0);

	dptr[0] = 0x77;
	dptr = lp_realloc(dptr, 256);
	assert_non_null(dptr);
	assert_int_equal(dptr[0], 0x77);
	assert_int_equal(dma_coherent(dptr), 1);

	lp_free(dptr);
	lp_free(dalign);
	lp_free(hptr);
}

int main(void)
{
	const struct CMUnitTest tests[] = {
		cmocka_unit_test_setup(test_malloc_bounds_and_exact_fit, setup_malloc_test),
		cmocka_unit_test_setup(test_calloc_zero_init_and_oom, setup_malloc_test),
		cmocka_unit_test_setup(test_free_coalescing_and_safety_guards,
				       setup_malloc_test),
		cmocka_unit_test_setup(test_realloc_shrink_grow_overlap_and_oom,
				       setup_malloc_test),
		cmocka_unit_test_setup(test_memalign_small_and_large_regions,
				       setup_malloc_test),
		cmocka_unit_test_setup(test_dma_allocator, setup_malloc_test),
	};

	return lp_run_group_tests(tests, NULL, NULL);
}
