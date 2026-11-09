# SPDX-License-Identifier: GPL-2.0-only

tests-y += fmap_locate_area-test string-test malloc-test printf-test

fmap_locate_area-test-srcs += tests/libc/fmap_locate_area-test.c

string-test-srcs += tests/libc/string-test.c
string-test-srcs += libc/string.c

malloc-test-srcs += tests/libc/malloc-test.c

printf-test-srcs += tests/libc/printf-test.c
