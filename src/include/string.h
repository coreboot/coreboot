/* SPDX-License-Identifier: GPL-2.0-only */

#ifndef STRING_H
#define STRING_H

#include <commonlib/bsd/compiler.h>
#include <commonlib/bsd/string.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

void *memcpy(void *dest, const void *src, size_t n);
void *memmove(void *dest, const void *src, size_t n);
void *memset(void *s, int c, size_t n);
int memcmp(const void *s1, const void *s2, size_t n);
void *memchr(const void *s, int c, size_t n);
char *strdup(const char *s);
char *strconcat(const char *s1, const char *s2);
char *strchr(const char *s, int c);
char *strncpy(char *to, const char *from, size_t count);
ssize_t strscpy(char *to, const char *from, size_t count);
char *strcpy(char *dst, const char *src);
int strcmp(const char *s1, const char *s2);
int strncmp(const char *s1, const char *s2, size_t maxlen);
size_t strspn(const char *str, const char *spn);
size_t strcspn(const char *str, const char *spn);
char *strstr(const char *haystack, const char *needle);
char *strtok_r(char *str, const char *delim, char **ptr);
char *strtok(char *str, const char *delim);
long atol(const char *str);

/*
 * Copy n bytes between non-overlapping ranges. dest_size and src_size are
 * the available bytes starting at dest and src, respectively. The caller
 * must supply valid buffers and accurate sizes.
 *
 * Return false without writing to dest if either range is too short, a
 * pointer is NULL, or the bytes to be copied overlap. A zero-byte copy
 * always succeeds without accessing either pointer.
 */
static inline bool __must_check memcpy_checked(void *dest, size_t dest_size,
					       const void *src, size_t src_size, size_t n)
{
	if (!n)
		return true;
	if (!dest || !src || n > dest_size || n > src_size)
		return false;

	/* Compare the start addresses without computing end addresses. */
	uintptr_t dest_addr = (uintptr_t)dest;
	uintptr_t src_addr = (uintptr_t)src;
	uintptr_t distance = dest_addr > src_addr ? dest_addr - src_addr : src_addr - dest_addr;
	if (distance < n)
		return false;

	memcpy(dest, src, n);
	return true;
}

/**
 * Find a character in a string.
 *
 * @param s The string.
 * @param c The character.
 * @return A pointer to the last occurrence of the character in the
 * string, or NULL if the character was not encountered within the string.
 */
char *strrchr(const char *s, int c);

#endif /* STRING_H */
