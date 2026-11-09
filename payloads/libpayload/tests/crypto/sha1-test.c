/* SPDX-License-Identifier: GPL-2.0-only */

#include <libpayload.h>
#include <tests/test.h>

static void test_sha1_empty(void **state)
{
	/* FIPS 180-4 empty message digest */
	static const u8 expected[SHA1_DIGEST_LENGTH] = {
		0xda, 0x39, 0xa3, 0xee, 0x5e, 0x6b, 0x4b, 0x0d, 0x32, 0x55,
		0xbf, 0xef, 0x95, 0x60, 0x18, 0x90, 0xaf, 0xd8, 0x07, 0x09,
	};
	u8 digest[SHA1_DIGEST_LENGTH] = {0};

	assert_ptr_equal(sha1((const u8 *)"", 0, digest), digest);
	assert_memory_equal(digest, expected, SHA1_DIGEST_LENGTH);
}

static void test_sha1_abc(void **state)
{
	/* FIPS 180-4 single-block vector: "abc" */
	static const u8 expected[SHA1_DIGEST_LENGTH] = {
		0xa9, 0x99, 0x3e, 0x36, 0x47, 0x06, 0x81, 0x6a, 0xba, 0x3e,
		0x25, 0x71, 0x78, 0x50, 0xc2, 0x6c, 0x9c, 0xd0, 0xd8, 0x9d,
	};
	u8 digest[SHA1_DIGEST_LENGTH] = {0};

	assert_ptr_equal(sha1((const u8 *)"abc", 3, digest), digest);
	assert_memory_equal(digest, expected, SHA1_DIGEST_LENGTH);
}

static void test_sha1_padding_wrap_55_and_56_bytes(void **state)
{
	/*
	 * 56-byte FIPS 180-4 vector: message + 0x80 byte = 57 bytes (> 56),
	 * forcing SHA1Pad() to wrap the 64-bit bit-length into a second block.
	 */
	static const char msg56[] =
		"abcdbcdecdefdefgefghfghighijhijkijkljklmklmnlmnomnopnopq";
	static const u8 expected56[SHA1_DIGEST_LENGTH] = {
		0x84, 0x98, 0x3e, 0x44, 0x1c, 0x3b, 0xd2, 0x6e, 0xba, 0xae,
		0x4a, 0xa1, 0xf9, 0x51, 0x29, 0xe5, 0xe5, 0x46, 0x70, 0xf1,
	};
	u8 digest_oneshot[SHA1_DIGEST_LENGTH] = {0};
	u8 digest_stream[SHA1_DIGEST_LENGTH] = {0};
	SHA1_CTX ctx;
	SHA1_CTX zero_ctx;

	sha1((const u8 *)msg56, sizeof(msg56) - 1, digest_oneshot);
	assert_memory_equal(digest_oneshot, expected56, SHA1_DIGEST_LENGTH);

	/* 55-byte boundary: fits in exactly one 64-byte block (55 + 1 + 8). */
	sha1((const u8 *)msg56, 55, digest_oneshot);
	SHA1Init(&ctx);
	for (size_t i = 0; i < 55; i++)
		SHA1Update(&ctx, (const u8 *)&msg56[i], 1);
	SHA1Final(digest_stream, &ctx);
	assert_memory_equal(digest_oneshot, digest_stream, SHA1_DIGEST_LENGTH);

	/* SHA1Final must wipe context state and buffer when digest != NULL. */
	memset(&zero_ctx, 0, sizeof(zero_ctx));
	assert_memory_equal(&ctx, &zero_ctx, sizeof(ctx));
}

static void test_sha1_multiblock_and_million_a(void **state)
{
	/* FIPS 180-4 112-byte (> 64B) multi-block message */
	static const char msg112[] =
		"abcdefghbcdefghicdefghijdefghijkefghijklfghijklmghijklmnhijklmno"
		"ijklmnopjklmnopqklmnopqrlmnopqrsmnopqrstnopqrstu";
	static const u8 expected112[SHA1_DIGEST_LENGTH] = {
		0xa4, 0x9b, 0x24, 0x46, 0xa0, 0x2c, 0x64, 0x5b, 0xf4, 0x19,
		0xf9, 0x95, 0xb6, 0x70, 0x91, 0x25, 0x3a, 0x04, 0xa2, 0x59,
	};
	/* FIPS 180-4 one million 'a' characters */
	static const u8 expected_million_a[SHA1_DIGEST_LENGTH] = {
		0x34, 0xaa, 0x97, 0x3c, 0xd4, 0xc4, 0xda, 0xa4, 0xf6, 0x1e,
		0xeb, 0x2b, 0xdb, 0xad, 0x27, 0x31, 0x65, 0x34, 0x01, 0x6f,
	};
	u8 chunk[250];
	u8 digest[SHA1_DIGEST_LENGTH];
	SHA1_CTX ctx;

	sha1((const u8 *)msg112, sizeof(msg112) - 1, digest);
	assert_memory_equal(digest, expected112, SHA1_DIGEST_LENGTH);

	/* Verify unaligned chunk splits across 64-byte block boundaries. */
	SHA1Init(&ctx);
	SHA1Update(&ctx, (const u8 *)msg112, 7);
	SHA1Update(&ctx, (const u8 *)msg112 + 7, 63);
	SHA1Update(&ctx, (const u8 *)msg112 + 70, 42);
	SHA1Final(digest, &ctx);
	assert_memory_equal(digest, expected112, SHA1_DIGEST_LENGTH);

	/* Feed 4,000 chunks of 250 'a's to exercise multi-block inner loop. */
	memset(chunk, 'a', sizeof(chunk));
	SHA1Init(&ctx);
	for (size_t i = 0; i < 4000; i++)
		SHA1Update(&ctx, chunk, sizeof(chunk));
	SHA1Final(digest, &ctx);
	assert_memory_equal(digest, expected_million_a, SHA1_DIGEST_LENGTH);
}

static void test_sha1_final_null_digest(void **state)
{
	SHA1_CTX ctx;

	SHA1Init(&ctx);
	SHA1Update(&ctx, (const u8 *)"abc", 3);
	SHA1Final(NULL, &ctx);
	/* State holds final hash words when digest output pointer is NULL. */
	assert_int_equal(ctx.state[0], 0xa9993e36U);
	assert_int_equal(ctx.state[4], 0x9cd0d89dU);
}

int main(void)
{
	const struct CMUnitTest tests[] = {
		cmocka_unit_test(test_sha1_empty),
		cmocka_unit_test(test_sha1_abc),
		cmocka_unit_test(test_sha1_padding_wrap_55_and_56_bytes),
		cmocka_unit_test(test_sha1_multiblock_and_million_a),
		cmocka_unit_test(test_sha1_final_null_digest),
	};

	return lp_run_group_tests(tests, NULL, NULL);
}
