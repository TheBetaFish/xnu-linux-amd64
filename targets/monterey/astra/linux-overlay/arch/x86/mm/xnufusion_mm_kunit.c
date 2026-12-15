// SPDX-License-Identifier: GPL-2.0-only
/* Owner-run in-kernel resource test. No CPU entry or task mm switching. */
#include <kunit/test.h>
#include <linux/mm.h>
#include <linux/pagewalk.h>
#include <linux/sizes.h>
#include <asm/xnufusion_mm.h>

struct pte_observation {
	unsigned long count;
	unsigned long pfn;
	bool ro_nx;
};

static int observe_pte(pte_t *p, unsigned long addr, unsigned long next,
		       struct mm_walk *walk)
{
	struct pte_observation *o = walk->private;
	pte_t val = ptep_get(p);

	if (pte_present(val)) {
		o->count++;
		o->pfn = pte_pfn(val);
		o->ro_nx = !pte_write(val) && !pte_exec(val);
	}
	return 0;
}

static const struct mm_walk_ops observations = { .pte_entry = observe_pte };

static void resource_lifetime(struct kunit *test)
{
	struct xnufusion_mm_loan *loan = NULL;
	struct xnufusion_mm_binding *b = NULL;
	struct xnufusion_mm_lease lease = {}, copy, second = {};
	struct xnufusion_mm_span span = { .loan = 0, .nr_pages = 1 };
	struct pte_observation seen = {};
	struct page *held_page = NULL;
	struct mm_struct *mm;
	unsigned long pfn, nr, addr;
	int ret;

	ret = xnufusion_mm_alloc_loan(SZ_2M >> PAGE_SHIFT, &loan);
	if (ret == -ENOMEM) {
		kunit_skip(test, "No 2 MiB contiguous allocation available");
		return;
	}
	KUNIT_ASSERT_EQ(test, ret, 0);
	KUNIT_EXPECT_EQ(test, xnufusion_mm_loan_bounds(loan, &pfn, &nr), 0);
	span.offset_pages = nr;
	ret = xnufusion_mm_create(7, &loan, 1, &span, 1, NULL, &b);
	KUNIT_EXPECT_EQ(test, ret, -ERANGE);
	KUNIT_EXPECT_NOT_NULL(test, loan);
	span.offset_pages = 1;
	ret = xnufusion_mm_create(7, &loan, 1, &span, 1, NULL, &b);
	KUNIT_EXPECT_EQ(test, ret, 0);
	if (ret)
		goto free_loan;
	KUNIT_EXPECT_PTR_EQ(test, loan, NULL);
	KUNIT_EXPECT_EQ(test, xnufusion_mm_destroy(&b), -EBUSY);
	KUNIT_EXPECT_EQ(test, xnufusion_mm_acquire(b, 6, &lease), -ESTALE);
	ret = xnufusion_mm_acquire(b, 7, &lease);
	KUNIT_EXPECT_EQ(test, ret, 0);
	if (ret)
		goto revoke;
	copy = lease;
	KUNIT_EXPECT_PTR_EQ(test, xnufusion_mm_task_root(&copy), NULL);
	KUNIT_EXPECT_EQ(test, xnufusion_mm_release(&copy), -ESTALE);
	KUNIT_EXPECT_EQ(test, xnufusion_mm_acquire(b, 7, &second), -EBUSY);
	mm = xnufusion_mm_task_root(&lease);
	KUNIT_EXPECT_NOT_NULL(test, mm);
	if (mm) {
		addr = (pfn + 1) << PAGE_SHIFT;
		mmap_read_lock(mm);
		KUNIT_EXPECT_FALSE(test, vma_lookup(mm, addr - PAGE_SIZE));
		KUNIT_EXPECT_EQ(test, walk_page_range(mm, addr, addr + PAGE_SIZE,
						   &observations, &seen), 0);
		KUNIT_EXPECT_FALSE(test, vma_lookup(mm, addr + PAGE_SIZE));
		mmap_read_unlock(mm);
		KUNIT_EXPECT_EQ(test, seen.count, 1UL);
		KUNIT_EXPECT_EQ(test, seen.pfn, pfn + 1);
		KUNIT_EXPECT_TRUE(test, seen.ro_nx);
		if (seen.count == 1 && seen.pfn == pfn + 1) {
			held_page = pfn_to_page(seen.pfn);
			get_page(held_page);
		}
	}
	KUNIT_EXPECT_EQ(test, xnufusion_mm_revoke(b, 6), -ESTALE);
	KUNIT_EXPECT_EQ(test, xnufusion_mm_revoke(b, 7), 0);
	KUNIT_EXPECT_PTR_EQ(test, xnufusion_mm_task_root(&lease), mm);
	KUNIT_EXPECT_EQ(test, xnufusion_mm_destroy(&b), -EBUSY);
	KUNIT_EXPECT_EQ(test, xnufusion_mm_release(&lease), 0);
	KUNIT_EXPECT_EQ(test, xnufusion_mm_acquire(b, 7, &lease), -ESHUTDOWN);
	if (held_page) {
		KUNIT_EXPECT_EQ(test, xnufusion_mm_destroy(&b), -EBUSY);
		put_page(held_page);
	}
revoke:
	KUNIT_EXPECT_EQ(test, xnufusion_mm_revoke(b, 7), 0);
	KUNIT_EXPECT_EQ(test, xnufusion_mm_destroy(&b), 0);
	KUNIT_EXPECT_PTR_EQ(test, b, NULL);
	return;
free_loan:
	if (loan)
		KUNIT_EXPECT_EQ(test, xnufusion_mm_free_loan(&loan), 0);
}

static struct kunit_case mm_cases[] = {
	KUNIT_CASE(resource_lifetime),
	{}
};

static struct kunit_suite mm_suite = {
	.name = "xnufusion-mm-binding",
	.test_cases = mm_cases,
};

kunit_test_suite(mm_suite);
