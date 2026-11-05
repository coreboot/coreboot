/* SPDX-License-Identifier: GPL-2.0-only */

#include <commonlib/helpers.h>
#include <console/console.h>
#include <fsp/fsp_validation.h>
#include <fsp/util.h>

#define FSPV_MAX_TEST_CASE_NAME_LEN	64
#define FSPV_MAX_FAILURE_SIGNATURE_LEN	256

static const uint8_t fsp_validation_info_guid[16] = FSP_VALIDATION_INFO_GUID;

/*
 * Matches Intel ClientFspPkg / OneSiliconPkg FSPV_INFO_HOB (641 bytes).
 * Stored as raw byte arrays for UTF-16LE fields because offset 1 and offset 129
 * are unaligned for uint16_t pointers (-Waddress-of-packed-member).
 */
struct fspv_info_hob {
	uint8_t is_test_passed;
	uint8_t test_case_name[FSPV_MAX_TEST_CASE_NAME_LEN * sizeof(uint16_t)];
	uint8_t failure_signature[FSPV_MAX_FAILURE_SIGNATURE_LEN * sizeof(uint16_t)];
} __packed;

_Static_assert(sizeof(struct fspv_info_hob) == 641,
	       "FSP-V info HOB size mismatch");

/*
 * Convert a NUL-terminated UTF-16LE/UCS-2 string to printable ASCII.
 * Stops at the first 0x0000 code unit and replaces non-ASCII or
 * non-printable code units with '?'.
 */
static void utf16le_to_ascii(const uint8_t *utf16_le, size_t max_chars,
			     char *out, size_t out_size)
{
	size_t i;
	size_t limit;

	if (out_size == 0)
		return;

	limit = MIN(max_chars, out_size - 1);
	for (i = 0; i < limit; i++) {
		uint8_t lo = utf16_le[2 * i];
		uint8_t hi = utf16_le[2 * i + 1];

		if (!lo && !hi)
			break;
		out[i] = (!hi && lo >= 0x20 && lo <= 0x7e) ? (char)lo : '?';
	}
	out[i] = '\0';
}

void fspv_display_info(void)
{
	const struct hob_header *hob_iterator;
	const void *data;
	const struct fspv_info_hob *info;
	size_t size;
	size_t total = 0;
	size_t failed = 0;
	char test_name[FSPV_MAX_TEST_CASE_NAME_LEN + 1];

	if (fsp_hob_iterator_init(&hob_iterator) != CB_SUCCESS) {
		printk(BIOS_ERR, "FSP-V: HOB list not initialized\n");
		return;
	}

	printk(BIOS_INFO, "\n=== FSP-V ===\n");

	while (fsp_hob_iterator_get_next_guid_extension(&hob_iterator,
							fsp_validation_info_guid,
							&data, &size) == CB_SUCCESS) {
		if (size < sizeof(struct fspv_info_hob)) {
			printk(BIOS_ERR,
			       "FSP-V: Truncated HOB (expected >= %zu, received %zu bytes)\n",
			       sizeof(struct fspv_info_hob), size);
			total++;
			failed++;
			continue;
		}

		info = data;
		total++;

		utf16le_to_ascii(info->test_case_name, FSPV_MAX_TEST_CASE_NAME_LEN,
				 test_name, sizeof(test_name));
		if (info->is_test_passed) {
			printk(BIOS_INFO, "FSP-V [%zu]: PASS - %s\n", total, test_name);
		} else {
			char failure_sig[FSPV_MAX_FAILURE_SIGNATURE_LEN + 1];

			utf16le_to_ascii(info->failure_signature,
					 FSPV_MAX_FAILURE_SIGNATURE_LEN,
					 failure_sig, sizeof(failure_sig));
			printk(BIOS_ERR, "FSP-V [%zu]: FAIL - %s (%s)\n",
			       total, test_name, failure_sig);
			failed++;
		}
	}

	if (total == 0)
		printk(BIOS_WARNING,
		       "FSP-V: No validation HOBs found (check PcdFspVEnable=TRUE)\n");
	else
		printk(failed ? BIOS_ERR : BIOS_INFO,
		       "FSP-V Summary: %zu/%zu passed, %zu failed\n",
		       total - failed, total, failed);

	printk(BIOS_INFO, "=== End of FSP-V ===\n\n");
}
