/* SPDX-License-Identifier: GPL-2.0-only */
/* Validate the Monterey loader's serialized starting pages in ordinary
 * allocator-owned memory. This bounded walk grants no mapping authority. */
#ifndef FKI_FIRST_LAYOUT_H
#define FKI_FIRST_LAYOUT_H
#include "fki_x86_exec_api.h"

#define FKI_FIRST_PAGE 4096ULL
#define FKI_FIRST_HIGH 0xffffff8000000000ULL
#define FKI_FIRST_NX (1ULL << 63)

/* All four bootstrap roles lie in the loader's split 4 KiB window.
 * Its tables use ordinary WB pages, P|W nonleaf entries, no global/user bits.
 * Every referenced table is inside the declared table allocation. */
static int fki_first_leaf(const struct fki_first_start *s, const unsigned char *image,
			  unsigned long long page_offset, unsigned long long flags)
{
	unsigned long long pa = s->grant_pa + page_offset;
	unsigned long long va, table, entry, child;
	int alias, shift;

	for (alias = 0; alias < 2; alias++) {
		va = alias ? FKI_FIRST_HIGH + pa : pa;
		table = 0;
		for (shift = 39; shift >= 12; shift -= 9) {
			unsigned long long i = (va >> shift) & 511;

			__builtin_memcpy(&entry, image + table + 8*i, sizeof(entry));
			if (shift == 12) {
				if (entry != (pa | flags))
					return -EINVAL;
				break;
			}
			if ((entry & 4095) != 3)
				return -EINVAL;
			child = (entry & ~4095ULL) - (s->grant_pa + s->tables_begin);
			if (child <= table || child > s->tables_end - s->tables_begin - FKI_FIRST_PAGE)
				return -EINVAL;
			table = child;
		}
	}
	return 0;
}

/* Both aliases must share the same low four directories. Check also
 * unused directory slots, every present leaf target, cache bits and W^X.
 * Never follow arbitrary pointers supplied by the serialized tables. */
static int fki_first_aliases(const struct fki_first_start *s, const unsigned char *image)
{
	const unsigned long long *root = (const void *)image;
	unsigned long long base = s->grant_pa + s->tables_begin;
	unsigned long long limit = s->grant_pa + s->grant_bytes;
	unsigned long long split = 7 * FKI_FIRST_PAGE;
	unsigned long long bytes = s->tables_end - s->tables_begin;
	unsigned int i, j, k;

	for (i = 0; i < 512; i++) {
		unsigned long long expected = i == 0 ? (base + FKI_FIRST_PAGE) | 3 :
					      i == 511 ? (base + 2 * FKI_FIRST_PAGE) | 3 : 0;
		if (root[i] != expected)
			return -EINVAL;
		expected = 0;
		if (i < 4 && (i + 1ULL) * (1ULL << 30) > s->grant_pa && (i * (1ULL << 30)) < limit)
			expected = (base + (3 + i) * FKI_FIRST_PAGE) | 3;
		if (root[512+i] != expected || root[1024+i] != expected)
			return -EINVAL;
	}
	for (i = 0; i < 4; i++) {
		const unsigned long long *pd = root + (3+i)*512;

		for (j = 0; j < 512; j++) {
			unsigned long long pa = ((unsigned long long)i * 512 + j) << 21;
			const unsigned long long *pt;

			if (pa < s->grant_pa || pa >= limit) {
				if (pd[j])
					return -EINVAL;
				continue;
			}
			if (pd[j] == (pa | FKI_FIRST_NX | 0x83))
				continue;
			if (split >= bytes || pd[j] != ((base + split) | 3))
				return -EINVAL;
			pt = (const void *)(image + split);
			split += FKI_FIRST_PAGE;
			for (k = 0; k < 512; k++) {
				unsigned long long target = pa + k * FKI_FIRST_PAGE;
				unsigned long long entry = pt[k];

				/* The device tree contains the consumable random seed.
				 * Its four pages, the bootstrap tables and the remaining
				 * first-grant allocator pages must stay writable and NX.
				 * The two aliases already share this exact leaf. */
				if (target >= s->grant_pa + s->args_offset + 2 * FKI_FIRST_PAGE &&
				    entry != (target | FKI_FIRST_NX | 3))
					return -EINVAL;
				if (entry && entry != (target | 1) &&
				    entry != (target | FKI_FIRST_NX | 1) &&
				    entry != (target | FKI_FIRST_NX | 3))
					return -EINVAL;
			}
		}
	}
	return split == bytes ? 0 : -EINVAL;
}

/* Validate every offset before deriving a source pointer or allocating. The
 * serialized format uses 7 upper-level pages and at most one leaf table
 * per 2 MiB of this low (at most 4 GiB) first grant.
 */
static int fki_first_table_extent(const struct fki_first_start *s,
				  unsigned long long actual_pa, unsigned long long actual_bytes,
				  size_t *bytes)
{
	unsigned long long length;

	if (!s || !bytes || s->grant_pa != actual_pa || s->grant_bytes != actual_bytes)
		return -ESTALE;
	if (actual_pa >= (1ULL << 32) || !actual_bytes ||
	    actual_bytes > (1ULL << 32) - actual_pa || ((actual_pa | actual_bytes) & ((2ULL << 20) - 1)))
		return -ERANGE;
	if ((s->stack_begin | s->stack_end | s->args_offset | s->tables_begin | s->tables_end) & 4095)
		return -EINVAL;
	if (s->stack_begin >= s->stack_end || s->stack_end > s->args_offset ||
	    s->entry_offset >= s->args_offset || s->tables_end > actual_bytes ||
	    s->tables_begin >= s->tables_end || s->args_offset >= s->tables_begin ||
	    s->tables_begin - s->args_offset != 6 * FKI_FIRST_PAGE)
		return -EINVAL;
	length = s->tables_end - s->tables_begin;
	if (length < 7 * FKI_FIRST_PAGE ||
	    length > (7 + (actual_bytes >> 21)) * FKI_FIRST_PAGE)
		return -EINVAL;
	*bytes = length;
	return 0;
}

static int fki_first_layout_check(const struct fki_first_start *s,
				  unsigned long long actual_pa, unsigned long long actual_bytes,
				  const void *image, size_t image_bytes)
{
	unsigned long long off;
	size_t bytes;
	int err;

	err = fki_first_table_extent(s, actual_pa, actual_bytes, &bytes);
	if (err)
		return err;
	if (!image || image_bytes != bytes || ((unsigned long)image & 7))
		return -EINVAL;
	if (fki_first_aliases(s, image) ||
	    fki_first_leaf(s, image, s->entry_offset & ~4095ULL, 1) ||
	    fki_first_leaf(s, image, s->args_offset, FKI_FIRST_NX | 3) ||
	    fki_first_leaf(s, image, s->args_offset + FKI_FIRST_PAGE, FKI_FIRST_NX | 1))
		return -EINVAL;
	for (off = s->stack_begin; off < s->stack_end; off += FKI_FIRST_PAGE)
		if (fki_first_leaf(s, image, off, FKI_FIRST_NX | 3))
			return -EINVAL;
	return 0;
}
#endif
