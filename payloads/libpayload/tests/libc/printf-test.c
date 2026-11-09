/* SPDX-License-Identifier: GPL-2.0-only */

#include <ctype.h>
#include <libpayload.h>
#include <limits.h>
#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

int lp_vsnprintf(char *str, size_t size, const char *fmt, va_list ap);
int lp_vsprintf(char *str, const char *fmt, va_list ap);
int lp_vprintf(const char *fmt, va_list ap);

/*
 * Prefix libpayload stdio symbols so they do not collide with host libc
 * symbols used by CMocka itself.
 */
#define stdin lp_stdin
#define stdout lp_stdout
#define stderr lp_stderr
#define snprintf lp_snprintf
#define vsnprintf lp_vsnprintf
#define sprintf lp_sprintf
#define vsprintf lp_vsprintf
#define fprintf lp_fprintf
#define printf lp_printf
#define vprintf lp_vprintf

#include "../../libc/printf.c"

#undef stdin
#undef stdout
#undef stderr
#undef snprintf
#undef vsnprintf
#undef sprintf
#undef vsprintf
#undef fprintf
#undef printf
#undef vprintf

#include <tests/test.h>

static char console_buf[512];
static size_t console_len;

void console_write(const void *buffer, size_t count)
{
	assert_true(console_len < sizeof(console_buf));
	assert_true(count < sizeof(console_buf) - console_len);
	if (count == 0)
		return;
	assert_non_null(buffer);
	memcpy(&console_buf[console_len], buffer, count);
	console_len += count;
	console_buf[console_len] = '\0';
}

static void reset_console_buf(void)
{
	memset(console_buf, 0, sizeof(console_buf));
	console_len = 0;
}

static void test_snprintf_truncation_bounds(void **state)
{
	char buf[16];
	int ret;

	/* size == 0 must not write to destination and returns full length. */
	memset(buf, 0x5a, sizeof(buf));
	ret = lp_snprintf(buf, 0, "hello %d", 42);
	assert_int_equal(ret, 8);
	assert_int_equal((u8)buf[0], 0x5a);

	/* Empty format string with size > 0 NUL-terminates buf[0]. */
	memset(buf, 0x5a, sizeof(buf));
	ret = lp_snprintf(buf, sizeof(buf), "%s", "");
	assert_int_equal(ret, 0);
	assert_string_equal(buf, "");

	/* size == 1 writes only trailing NUL. */
	memset(buf, 0x5a, sizeof(buf));
	ret = lp_snprintf(buf, 1, "abcdef");
	assert_int_equal(ret, 6);
	assert_int_equal(buf[0], '\0');
	assert_int_equal((u8)buf[1], 0x5a);

	/* Partial truncation across literal + formatted chunks. */
	memset(buf, 0x5a, sizeof(buf));
	ret = lp_snprintf(buf, 6, "ab%dcde", 7);
	assert_int_equal(ret, 6);
	assert_string_equal(buf, "ab7cd");
	assert_int_equal((u8)buf[6], 0x5a);

	/* Exact-fit buffer (len + 1 == size). */
	memset(buf, 0x5a, sizeof(buf));
	ret = lp_snprintf(buf, 7, "ab%dcde", 7);
	assert_int_equal(ret, 6);
	assert_string_equal(buf, "ab7cde");
	assert_int_equal((u8)buf[7], 0x5a);
}

static void test_printf_integers_qualifiers_and_bases(void **state)
{
	char buf[256];
	const char *bin_fmt = "%b %#b";
	int ret;

	ret = lp_snprintf(buf, sizeof(buf),
			  "%hhd %hhu %hd %hu %d %i %u %ld %lu %lld %llu %zu",
			  (signed char)-128, (unsigned char)255,
			  (short)-32768, (unsigned short)65535,
			  INT_MIN, -42, UINT_MAX,
			  LONG_MIN, ULONG_MAX,
			  LLONG_MIN, ULLONG_MAX, (size_t)123456);
	assert_true(ret > 0);
	assert_non_null(strstr(buf, "-128 255 -32768 65535 -2147483648 -42 4294967295"));
	assert_non_null(strstr(buf, "18446744073709551615 123456"));

	/* Hex, octal, binary, zero, and alternate '#' prefix forms. */
	ret = lp_snprintf(buf, sizeof(buf), "%x %X %#x %#X %o %#o %d",
			  0xdeadbeefU, 0xdeadbeefU, 0x1aU, 0x1aU, 0755U, 0755U, 0);
	assert_int_equal(ret, 38);
	assert_string_equal(buf, "deadbeef DEADBEEF 0x1a 0X1A 755 0755 0");

	ret = lp_snprintf(buf, sizeof(buf), bin_fmt, 0x2aU, 0x2aU);
	assert_int_equal(ret, 15);
	assert_string_equal(buf, "101010 0b101010");
}

static void test_printf_flags_width_precision_and_strings(void **state)
{
	char buf[256];
	const char *ptr_upper_fmt = "%P";
	const char *bad_fmt = "pre%qpost";
	int ret;

	/* Sign, space, zero-pad, left-align, dynamic width/precision '*'. */
	ret = lp_snprintf(buf, sizeof(buf), "[%+d][% d][%06d][%-6d][%*.*d]",
			  7, 7, -42, 42, -8, 4, 19);
	assert_int_equal(ret, 34);
	assert_string_equal(buf, "[+7][ 7][-00042][42    ][0019    ]");

	/* Strings (including NULL, precision cutoff, left/right pad) & chars. */
	ret = lp_snprintf(buf, sizeof(buf), "[%s][%8.3s][%-6.2s][%4c][%-3c][%%]",
			  (const char *)NULL, "abcdef", "abcdef", 'A', 'Z');
	assert_int_equal(ret, 40);
	assert_string_equal(buf, "[(null)][     abc][ab    ][   A][Z  ][%]");

	/* Large padding (> PRINT_BUFFER_SIZE == 80) exercises multi-chunk spaces. */
	ret = lp_snprintf(buf, sizeof(buf), "%100s", "x");
	assert_int_equal(ret, 100);
	assert_int_equal(buf[0], ' ');
	assert_int_equal(buf[98], ' ');
	assert_int_equal(buf[99], 'x');

	/* Pointer lower/upper hex and unknown format specifier pass-through. */
	ret = lp_snprintf(buf, sizeof(buf), "%p", (void *)0x1234abcdUL);
	assert_int_equal(ret, 10);
	assert_string_equal(buf, "0x1234abcd");

	ret = lp_snprintf(buf, sizeof(buf), ptr_upper_fmt, (void *)0x1234abcdUL);
	assert_int_equal(ret, 10);
	assert_string_equal(buf, "0X1234ABCD");

	ret = lp_snprintf(buf, sizeof(buf), bad_fmt, 1);
	assert_string_equal(buf, "pre%qpost");
}

static void test_sprintf_printf_and_fprintf(void **state)
{
	char buf[64];
	int ret;

	ret = lp_sprintf(buf, "val=%u", 99U);
	assert_int_equal(ret, 6);
	assert_string_equal(buf, "val=99");

	reset_console_buf();
	ret = lp_printf("hello %s", "console");
	assert_int_equal(ret, 13);
	assert_string_equal(console_buf, "hello console");

	reset_console_buf();
	ret = lp_fprintf(lp_stdout, "out:%d;", 1);
	assert_int_equal(ret, 6);
	ret = lp_fprintf(lp_stderr, "err:%d", 2);
	assert_int_equal(ret, 5);
	assert_string_equal(console_buf, "out:1;err:2");

	/* Invalid stream (non-stdout/stderr pointer or NULL) must fail with -1. */
	assert_int_equal(lp_fprintf((struct _FILE *)buf, "nope"), -1);
	assert_int_equal(lp_fprintf(NULL, "nope"), -1);

	/* Exact max-capacity write into console_buf[512] (511 chars + NUL). */
	reset_console_buf();
	ret = lp_printf("%511s", "!");
	assert_int_equal(ret, 511);
	assert_int_equal((int)console_len, 511);
	assert_int_equal(console_buf[510], '!');
	assert_int_equal(console_buf[511], '\0');
}

int main(void)
{
	const struct CMUnitTest tests[] = {
		cmocka_unit_test(test_snprintf_truncation_bounds),
		cmocka_unit_test(test_printf_integers_qualifiers_and_bases),
		cmocka_unit_test(test_printf_flags_width_precision_and_strings),
		cmocka_unit_test(test_sprintf_printf_and_fprintf),
	};

	return lp_run_group_tests(tests, NULL, NULL);
}
