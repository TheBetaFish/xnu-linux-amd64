// SPDX-License-Identifier: GPL-2.0-only
/*
 * Linux-owned state for a foreign CPL0 interval on one CPU: the anchor
 * block (descriptor tables, IST stacks, saved state), the per-entry MSR and
 * xstate exchange, the noinstr switch wrapper and the event dispatch to
 * Linux's own handlers. CONFIG_X86_FKI_INTERVAL_ENTRY.
 */
#include <linux/context_tracking.h>
#include <linux/ftrace.h>
#include <linux/errno.h>
#include <linux/gfp.h>
#include <linux/highmem.h>
#include <linux/sizes.h>
#include <linux/lockdep.h>
#include <linux/mm.h>
#include <linux/rcupdate.h>
#include <linux/slab.h>
#include <linux/cpu.h>
#include <linux/cpumask.h>
#include <linux/list.h>
#include <linux/smp.h>
#include <linux/string.h>
#include <linux/irqflags.h>
#include <linux/memblock.h>
#include <asm/apic.h>
#include <asm/cpu.h>
#include <asm/cpu_entry_area.h>
#include <asm/desc.h>
#include <asm/entry-common.h>
#include <asm/fki_switch.h>
#include <asm/irq_vectors.h>
#include <asm/cpuid/api.h>
#include <asm/debugreg.h>
#include <asm/fpu/api.h>
#include <asm/fpu/xcr.h>
#include <asm/mce.h>
#include <asm/mem_encrypt.h>
#include <asm/msr.h>
#include <asm/nospec-branch.h>
#include <asm/pgalloc.h>
#include <asm/pkru.h>
#include <asm/processor.h>
#include <asm/trapnr.h>
#include <asm/xnufusion_mm.h>
#include <asm/tlbflush.h>

extern const char __fki_user_syscall[], __fki_user_syscall_after[];
extern const char __fki_stubs[];
extern const char __fki_enter_commit[], __fki_enter_commit_end[];

#define CHECK_OFF(field, off) static_assert(offsetof(struct fki_cpu, field) == (off))
CHECK_OFF(linux_rsp, FKI_A_LINUX_RSP);
CHECK_OFF(linux_cr3, FKI_A_LINUX_CR3);
CHECK_OFF(linux_gs, FKI_A_LINUX_GS);
CHECK_OFF(linux_kgs, FKI_A_LINUX_KGS);
CHECK_OFF(linux_fs, FKI_A_LINUX_FS);
CHECK_OFF(foreign_cr3, FKI_A_FOREIGN_CR3);
CHECK_OFF(foreign_gs, FKI_A_FOREIGN_GS);
CHECK_OFF(foreign_kgs, FKI_A_FOREIGN_KGS);
CHECK_OFF(foreign_fs, FKI_A_FOREIGN_FS);
CHECK_OFF(tss_ist, FKI_A_TSS_IST);
CHECK_OFF(held, FKI_A_HELD);
CHECK_OFF(reason, FKI_A_REASON);
CHECK_OFF(linux_gdt, FKI_A_LINUX_GDT);
CHECK_OFF(linux_idt, FKI_A_LINUX_IDT);
CHECK_OFF(foreign_gdt, FKI_A_FOREIGN_GDT);
CHECK_OFF(foreign_idt, FKI_A_FOREIGN_IDT);
CHECK_OFF(trans_gdt, FKI_A_TRANS_GDT);
CHECK_OFF(saved_ist, FKI_A_SAVED_IST);
CHECK_OFF(foreign_ist, FKI_A_FOREIGN_IST);
CHECK_OFF(linux_callee, FKI_A_LINUX_CALLEE);
CHECK_OFF(linux_sel, FKI_A_LINUX_SEL);
CHECK_OFF(foreign_sel, FKI_A_FOREIGN_SEL);
CHECK_OFF(entries, FKI_A_ENTRIES);
CHECK_OFF(exits, FKI_A_EXITS);
CHECK_OFF(holds, FKI_A_HOLDS);
CHECK_OFF(linux_tsc_aux, FKI_A_LINUX_TSC_AUX);
CHECK_OFF(foreign_tsc_aux, FKI_A_FOREIGN_TSC_AUX);
CHECK_OFF(foreign_cr2, FKI_A_FOREIGN_CR2);
CHECK_OFF(cr3_at_exit, FKI_A_CR3_AT_EXIT);
CHECK_OFF(recall, FKI_A_RECALL);
CHECK_OFF(linux_cr2, FKI_A_LINUX_CR2);
CHECK_OFF(handoff_idt, FKI_A_HANDOFF_IDT);
CHECK_OFF(inject_rip, FKI_A_INJECT_RIP);
CHECK_OFF(inject_rsp, FKI_A_INJECT_RSP);
CHECK_OFF(linux_ldtr, FKI_A_LINUX_LDTR);
CHECK_OFF(foreign_ldtr, FKI_A_FOREIGN_LDTR);
CHECK_OFF(spec_ctrl_kernel, FKI_A_SPEC_KERNEL);
CHECK_OFF(spec_ctrl_foreign, FKI_A_SPEC_FOREIGN);
CHECK_OFF(regs, FKI_A_REGS);
static_assert(sizeof(struct fki_regs) == FKI_R_SIZE);
static_assert(offsetof(struct fki_regs, vector) == FKI_R_VECTOR);
static_assert(offsetof(struct fki_regs, rip) == FKI_R_RIP);
static_assert(offsetof(struct fki_regs, ss) == FKI_R_SS);
static_assert(sizeof(struct fki_cpu) <= PAGE_SIZE);
static_assert(FKI_TGDT_OFFSET + GDT_SIZE <= FKI_ROOTS_OFFSET);

static void *block_page(struct fki_cpu *c, unsigned int pg)
{
	return (void *)c + pg * PAGE_SIZE;
}

/* A 64-bit DPL0 present code descriptor with the accessed bit set. */
static bool code64_dpl0(u64 d)
{
	return (d & (1ULL << 47)) && !((d >> 45) & 3) && (d & (1ULL << 44)) &&
	       (d & (1ULL << 43)) && (d & (1ULL << 53)) && !(d & (1ULL << 54));
}

static void set_dt(struct fki_dt *dt, void *base, unsigned int size)
{
	dt->dp.address = (unsigned long)base;
	dt->dp.size = size - 1;
}

/*
 * Allocate and initialize the block on cpu's node. The caller has refused
 * hosts with active FRED, CET, LA57 or SEV (fki_cpu_host_supported()).
 */
struct fki_cpu *fki_cpu_alloc(unsigned int cpu, const struct fki_foreign_layout *layout)
{
	const unsigned int cs_index = FKI_FOREIGN_CS >> 3;
	struct x86_hw_tss *tss;
	struct desc_struct *tgdt;
	gate_desc *idt, *handoff;
	struct fki_cpu *c;
	struct page *page;
	u64 *gdt;
	unsigned int v, i, slots;

	if (!layout || layout->nr_gdt <= cs_index ||
	    layout->nr_gdt > ARRAY_SIZE(layout->gdt) ||
	    !code64_dpl0(layout->gdt[cs_index] | (1ULL << 40)))
		return NULL;
	slots = layout->nr_gdt;
	if (layout->nr_ldt) {
		if (!layout->ldt || slots + 2 > ARRAY_SIZE(layout->gdt) ||
		    layout->nr_ldt > (FKI_TGDT_OFFSET - sizeof(layout->gdt)) / sizeof(u64))
			return NULL;
		slots += 2;
	}
	page = alloc_pages_node(cpu_to_node(cpu), GFP_KERNEL | __GFP_ZERO, FKI_BLOCK_ORDER);
	if (!page)
		return NULL;
	c = page_address(page);
	if (WARN_ON_ONCE((unsigned long)c & (FKI_BLOCK_SIZE - 1))) {
		__free_pages(page, FKI_BLOCK_ORDER);
		return NULL;
	}
	handoff = (gate_desc *)__get_free_page(GFP_KERNEL | __GFP_ZERO);
	if (!handoff) {
		__free_pages(page, FKI_BLOCK_ORDER);
		return NULL;
	}
	c->cpu = cpu;

	/* Foreign GDT: the provider's selector layout, accessed bits preset. */
	gdt = block_page(c, FKI_PG_GDT);
	for (i = 0; i < layout->nr_gdt; i++)
		gdt[i] = layout->gdt[i] ? layout->gdt[i] | (1ULL << 40) : 0;
	/* Keep the LDT on the same RO/NX page, outside both GDT limits.
	 * Only code/data entries have an accessed bit. Build the 16-byte
	 * system descriptor separately, with the actual per-CPU address. */
	if (layout->nr_ldt) {
		u64 *ldt = gdt + ARRAY_SIZE(layout->gdt);

		for (i = 0; i < layout->nr_ldt; i++)
			ldt[i] = layout->ldt[i] ? layout->ldt[i] | BIT_ULL(40) : 0;
		set_tssldt_descriptor(gdt + layout->nr_gdt, (unsigned long)ldt,
				      DESC_LDT, layout->nr_ldt * sizeof(*ldt) - 1);
	}
	set_dt(&c->foreign_gdt, gdt, slots * sizeof(*gdt));

	/* Transition GDT: Linux's, with 0x08 also 64-bit kernel code. */
	tgdt = block_page(c, FKI_PG_GDT) + FKI_TGDT_OFFSET;
	memcpy(tgdt, get_cpu_gdt_ro(cpu), GDT_SIZE);
	tgdt[GDT_ENTRY_KERNEL32_CS] = tgdt[GDT_ENTRY_KERNEL_CS];
	set_dt(&c->trans_gdt, tgdt, GDT_SIZE);

	/* Foreign IDT: every vector to a Linux stub on a block IST stack. */
	idt = block_page(c, FKI_PG_IDT);
	for (v = 0; v < 256; v++) {
		unsigned int ist = FKI_IST_EXIT;

		if (v == X86_TRAP_NMI)
			ist = FKI_IST_NMI;
		else if (v == X86_TRAP_DF)
			ist = FKI_IST_DF;
		else if (v == X86_TRAP_MC)
			ist = FKI_IST_MCE;
		pack_gate(&idt[v], GATE_INTERRUPT, (unsigned long)__fki_stubs + 16 * v,
			  0, ist, FKI_FOREIGN_CS);
		idt[v].segment = FKI_FOREIGN_CS;
		/*
		 * While copying IST slots, NMI, #MC and #DF retain separate
		 * stacks, but the stack can belong to Linux or to the block.
		 * The Linux gate CS tells the stub to use the anchor in RBX.
		 */
		handoff[v] = idt[v];
		handoff[v].segment = FKI_LINUX_CS;
		/* Only the architectural breakpoint may be invoked at DPL3. */
		if (v == X86_TRAP_BP)
			idt[v].bits.dpl = 3;
		handoff[v].bits.ist = ist == FKI_IST_EXIT ? 0 : ist;
	}
	set_dt(&c->foreign_idt, idt, 256 * sizeof(gate_desc));
	set_dt(&c->handoff_idt, handoff, 256 * sizeof(gate_desc));

	/* IST slots used in foreign mode; the others keep Linux's values. */
	tss = &per_cpu(cpu_tss_rw, cpu).x86_tss;
	c->tss_ist = tss->ist;
	for (i = 0; i < 7; i++)
		c->foreign_ist[i] = tss->ist[i];
	c->foreign_ist[FKI_IST_DF - 1] = (unsigned long)c + FKI_STACK_TOP(FKI_PG_DF_STACK);
	c->foreign_ist[FKI_IST_NMI - 1] = (unsigned long)c + FKI_STACK_TOP(FKI_PG_NMI_STACK);
	c->foreign_ist[FKI_IST_MCE - 1] = (unsigned long)c + FKI_STACK_TOP(FKI_PG_MCE_STACK);
	c->foreign_ist[FKI_IST_EXIT - 1] = (unsigned long)c + FKI_STACK_TOP(FKI_PG_EXIT_STACK);
	return c;
}

void fki_cpu_free(struct fki_cpu *c)
{
	if (c) {
		kvfree(c->owned);
		free_page(c->handoff_idt.dp.address);
		__free_pages(virt_to_page(c), FKI_BLOCK_ORDER);
	}
}

/* ---- Linux-owned execution roots ---- */

struct fki_view {
	u8 *roles;
	unsigned long role_start, role_pages;
	/* Validated only on import from a currently bound loan. */
	unsigned long loan_pa, loan_bytes;
	pgd_t *pgd;
	struct fki_view_seal seal;
	struct list_head tables;	/* every paging-structure page, via page->lru */
	unsigned long nr_tables;
	bool published;			/* changed only under interval_lock */
	cpumask_t pending_flush;	/* set at commit, cleared only by that CPU at landing */
#ifdef CONFIG_X86_FKI_XROOT_SELFTEST
	bool recalled_in_entry;
#endif
};

/* Test physical overlap, not the virtual address. This covers large
 * leaves straddling either boundary and every later transition mapping. */
static bool seal_conflict(const struct fki_view_seal *seal, unsigned long pa,
			  unsigned long size, unsigned long flags)
{
	return seal->end && pa < seal->end && pa + size > seal->start &&
	       ((flags & _PAGE_RW) || !(flags & _PAGE_NX));
}

static unsigned long *view_table_alloc(struct fki_view *v)
{
	struct page *page = alloc_page(GFP_KERNEL | __GFP_ZERO);

	if (!page)
		return NULL;
	list_add_tail(&page->lru, &v->tables);
	v->nr_tables++;
	return page_address(page);
}

static bool view_owns_table(const struct fki_view *v, unsigned long pa)
{
	struct page *page;

	list_for_each_entry(page, &v->tables, lru)
		if (page_to_phys(page) == pa)
			return true;
	return false;
}

struct fki_view *fki_view_alloc(void)
{
	struct fki_view *v = kzalloc(sizeof(*v), GFP_KERNEL);

	if (!v)
		return NULL;
	INIT_LIST_HEAD(&v->tables);
	v->pgd = (pgd_t *)view_table_alloc(v);
	if (!v->pgd) {
		kfree(v);
		return NULL;
	}
	return v;
}

unsigned long fki_view_cr3(const struct fki_view *v)
{
	return __pa(v->pgd);	/* PCID 0, no NOFLUSH: every load flushes PCID 0 */
}

void fki_view_mark_published(struct fki_view *v, bool published)
{
	WRITE_ONCE(v->published, published);
}

bool fki_view_published(const struct fki_view *v)
{
	return READ_ONCE(v->published);
}

void fki_view_note_cpu(struct fki_view *v, unsigned int cpu)
{
	cpumask_set_cpu(cpu, &v->pending_flush);
}

/*
 * Linux never runs with PCID 0 loaded while PCIDs are enabled (kern_pcid()
 * is asid + 1), and every load of a foreign root flushes PCID 0. A full
 * flush, globals included, nevertheless runs on each CPU that loaded the
 * root before any of its pages or any loaned page is reused, so that no
 * translation or paging-structure cache entry created under it survives.
 */
#ifdef CONFIG_X86_FKI_XROOT_SELFTEST
void fki_view_test_note_active_revoke(struct fki_view *v)
{
	WRITE_ONCE(v->recalled_in_entry, true);
}
bool fki_view_test_recalled_in_entry(const struct fki_view *v)
{
	return READ_ONCE(v->recalled_in_entry);
}

static struct fki_cpu *fail_map_cpu;
void fki_test_fail_map_once(struct fki_cpu *c)
{
	WRITE_ONCE(fail_map_cpu, c);
}

static atomic_t view_test_acks;
unsigned int fki_view_test_acks(void)
{
	return atomic_read(&view_test_acks);
}
#endif

/* The first-root provider discharges each use on the same CPU while the
 * interval still pins it. No remote notifier needs the hotplug lock or
 * a worker that might be blocked on the invalidating mm's mmap_lock.
 */
bool fki_view_land(struct fki_view *v)
{
	unsigned int cpu = raw_smp_processor_id();

	bool owed;

	lockdep_assert_irqs_disabled();
	owed = cpumask_test_cpu(cpu, &v->pending_flush);
	/* Flush even on a bookkeeping error. Never issue a valid receipt
	 * for an unrecorded CPU or with another CPU still outstanding. */
	__flush_tlb_all();
	cpumask_clear_cpu(cpu, &v->pending_flush);
#ifdef CONFIG_X86_FKI_XROOT_SELFTEST
	atomic_inc(&view_test_acks);
#endif
	return owed && cpumask_empty(&v->pending_flush);
}

bool fki_view_drained(const struct fki_view *v)
{
	return cpumask_empty(&v->pending_flush);
}

static int view_retire(struct fki_view *v)
{
	/* Never intersect the obligation with cpu_online_mask. */
	return fki_view_published(v) || !fki_view_drained(v) ? -EBUSY : 0;
}

int fki_view_free(struct fki_view *v)
{
	struct page *page, *next;
	int rc;

	if (!v)
		return 0;
	rc = view_retire(v);
	if (rc)
		return rc;
	list_for_each_entry_safe(page, next, &v->tables, lru) {
		list_del(&page->lru);
		__free_page(page);
	}
	kvfree(v->roles);
	kfree(v);
	return 0;
}

/* Both the imported tables and their source roles stay immutable
 * through publication, revoke and the last local TLB receipt. */
void fki_view_set_roles(struct fki_view *v, u8 *roles, unsigned long start, unsigned long nr)
{
	v->roles = roles;
	v->role_start = start;
	v->role_pages = nr;
}

bool fki_view_role_busy(const struct fki_view *v, unsigned long pa)
{
	unsigned long index;

	if (!v || !v->roles || pa < v->role_start)
		return false;
	index = PHYS_PFN(pa - v->role_start);
	return index < v->role_pages && v->roles[index];
}

static bool owned_private(const struct fki_view *v, const struct fki_cpu *c, unsigned long pa)
{
	return c->owned && c->dynamic_start && pa >= c->dynamic_start &&
	       pa >= c->irq_loan_pa && pa - c->irq_loan_pa < c->irq_loan_bytes &&
	       c->owned[PHYS_PFN(pa - c->irq_loan_pa)] == FKI_VM_ALLOCATED &&
	       !fki_view_role_busy(v, pa);
}

/* XNULINUX 2026-12-13. Report the rejecting predicate on the quiescent
 * build path. Only loan-relative offsets, never a host PFN or address.
 * No state survives a rejection. The worker records sequence and revision. */
static noinline int view_denied(const char *stage, const char *reason,
			       unsigned long offset, unsigned long bytes,
			       unsigned int level, unsigned int slot,
			       unsigned long rights, unsigned long ceiling)
{
	if (IS_ENABLED(CONFIG_DEBUG_ENTRY))
		pr_info("fki: view rejected stage=%s reason=%s off=%#lx bytes=%#lx level=%u slot=%u want=%#lx have=%#lx\n",
			stage, reason, offset, bytes, level, slot, rights, ceiling);
	return -EACCES;
}

#define FKI_DIAG_BITS (_PAGE_PRESENT | _PAGE_RW | _PAGE_USER | _PAGE_NX | _PAGE_GLOBAL | \
		       _PAGE_PWT | _PAGE_PCD | _PAGE_PSE)

/* Descend only into tables this view allocated; never into a large leaf. */
static unsigned long *next_level(struct fki_view *v, unsigned long *entry, unsigned long leaf, unsigned int level)
{
	unsigned long *page;

	if (*entry & _PAGE_PRESENT) {
		if ((*entry & _PAGE_PSE) || !view_owns_table(v, *entry & PTE_PFN_MASK))
			return ERR_PTR(-EEXIST);
		if (((leaf & _PAGE_RW) && !(*entry & _PAGE_RW)) ||
		    (!(leaf & _PAGE_NX) && (*entry & _PAGE_NX)))
			return ERR_PTR(view_denied("transition", "ancestor", 0, PAGE_SIZE,
						   level, 0, leaf & FKI_DIAG_BITS,
						   *entry & FKI_DIAG_BITS));
		return __va(*entry & PTE_PFN_MASK);
	}
	if (*entry)
		return ERR_PTR(-EEXIST);
	page = view_table_alloc(v);
	if (!page)
		return ERR_PTR(-ENOMEM);
	*entry = __pa(page) | _KERNPG_TABLE_NOENC;
	return page;
}

int fki_view_map(struct fki_view *v, unsigned long va, unsigned long pfn,
		 unsigned long nr, pgprot_t prot)
{
	pteval_t leaf = (pgprot_val(prot) & ~_PAGE_GLOBAL & ~_PAGE_USER) & __supported_pte_mask;

	if (fki_view_published(v))
		return -EBUSY;
	for (; nr; nr--, va += PAGE_SIZE, pfn++) {
		unsigned long *t = (unsigned long *)v->pgd;

		if (seal_conflict(&v->seal, PFN_PHYS(pfn), PAGE_SIZE, leaf))
			return view_denied("transition", "sealed", 0, PAGE_SIZE,
					   1, 0, leaf & FKI_DIAG_BITS, 0);
		t = next_level(v, &t[pgd_index(va)], leaf, 4);
		if (!IS_ERR(t))
			t = next_level(v, &t[pud_index(va)], leaf, 3);
		if (!IS_ERR(t))
			t = next_level(v, &t[pmd_index(va)], leaf, 2);
		if (IS_ERR(t))
			return PTR_ERR(t);
		if (t[pte_index(va)])
			return -EEXIST;
		t[pte_index(va)] = (pfn << PAGE_SHIFT) | leaf;
	}
	return 0;
}

/* Map Linux kernel pages at their own addresses, 4 KiB at a time. */
int fki_view_map_kernel(struct fki_view *v, unsigned long va, unsigned long size,
			pgprot_t prot)
{
	unsigned long end = PAGE_ALIGN(va + size);
	int rc;

	for (va &= PAGE_MASK; va < end; va += PAGE_SIZE) {
		unsigned int level;
		pte_t *pte = lookup_address(va, &level);
		unsigned long pfn;

		if (!pte || !pte_present(*pte))
			return -EFAULT;
		pfn = pte_pfn(*pte);
		if (level == PG_LEVEL_2M)
			pfn += (va & ~PMD_MASK) >> PAGE_SHIFT;
		else if (level == PG_LEVEL_1G)
			pfn += (va & ~PUD_MASK) >> PAGE_SHIFT;
		rc = fki_view_map(v, va, pfn, 1, prot);
		if (rc)
			return rc;
	}
	return 0;
}

/*
 * Copy a validated first-start table image into Linux-owned pages. Hardware
 * then walks only these copies: concurrent writes to the loaned table block
 * or to its writable staging alias cannot reach the root, and no snapshot of
 * live loan bytes is needed. Every non-leaf pointer must stay inside the
 * serialized table block and is rewritten to the copy; every leaf must stay
 * inside the grant, write-back, supervisor-only and non-global.
 */
#define FKI_LEAF_BAD	(_PAGE_USER | _PAGE_GLOBAL | _PAGE_PWT | _PAGE_PCD)

/* Look up a translation in a Linux-owned four-level tree. Only validated
 * or Linux-created nonleaf entries can reach this walker. */
struct fki_translation {
	unsigned long pa;
	unsigned long remaining;
	bool write;
	bool execute;
	bool user;
};

static bool lookup_view(const struct fki_view *v, unsigned long va, struct fki_translation *x)
{
	const unsigned long *t = (const unsigned long *)v->pgd;
	int shift;

	if ((unsigned long)((long)(va << 16) >> 16) != va)
		return false;
	x->write = true;
	x->execute = true;
	x->user = true;
	for (shift = 39; shift >= PAGE_SHIFT; shift -= 9) {
		unsigned long e = t[(va >> shift) & 511];
		unsigned long size = 1UL << shift, off = va & (size - 1);

		if (!(e & _PAGE_PRESENT))
			return false;
		x->write &= !!(e & _PAGE_RW);
		x->execute &= !(e & _PAGE_NX);
		x->user &= !!(e & _PAGE_USER);
		if (shift == PAGE_SHIFT || (e & _PAGE_PSE)) {
			x->pa = ((e & PTE_PFN_MASK) & ~(size - 1)) + off;
			x->remaining = size - off;
			return true;
		}
		t = __va(e & PTE_PFN_MASK);
	}
	return false;
}

/*
 * The published root includes Linux transition mappings. Neither a
 * supervisor PTE nor pfn_valid() proves loan ownership. Check physical
 * bounds again for each access. A huge leaf can span many 4 KiB pages.
 */
#define MONTEREY_ALIAS 0xffffff8000000000UL
static bool irq_loan_page(const struct fki_view *v, unsigned long va,
			  struct fki_translation *x)
{
	return (long)va < 0 && lookup_view(v, va, x) && !x->user &&
	       v->loan_bytes >= PAGE_SIZE && x->pa >= v->loan_pa &&
	       (x->pa & PAGE_MASK) - v->loan_pa <= v->loan_bytes - PAGE_SIZE &&
	       pfn_valid(PHYS_PFN(x->pa));
}

/* Monterey objects/811/config/assym.s. Read XNU BSP and thread state
 * from the quiescent loan only. The BSP symbol has a fixed physical
 * identity in this grant even after XNU replaces the bootstrap map.
 */
static bool irq_word(const struct fki_view *v, unsigned long va, bool image,
		     unsigned long *value)
{
	struct fki_translation x;

	if ((va & 7) || !irq_loan_page(v, va, &x) || !x.write || x.execute ||
	    (image && (va < MONTEREY_ALIAS || x.pa != va - MONTEREY_ALIAS)))
		return false;
	memcpy(value, __va(x.pa), sizeof(*value));
	return true;
}

/* ce799fc9 has inlined DebuggerSaveState just before the INT3. Inspect the
 * landed, pinned kernel view only. Never follow a foreign VA in Linux's MM.
 * All stack/va_list reads must resolve to the original bootstrap stack PFNs.
 */
static bool debugger_stack_word(const struct fki_view *v, unsigned long low,
				unsigned long va, unsigned long *word)
{
	return va >= low && va - low <= SZ_16K - sizeof(*word) &&
	       irq_word(v, va, true, word);
}

void fki_cpu_debugger_snapshot(const struct fki_cpu *c, const struct fki_view *v,
			       struct fki_debugger_snapshot *s)
{
	const struct fki_regs *r = &c->regs;
	unsigned long base = MONTEREY_ALIAS + c->irq_loan_pa;
	unsigned long low = base + 0x194000; /* _low_intstack */
	unsigned long state, bias, fields[7], gp_fp, saved, overflow;
	unsigned int gp, i;
	struct fki_translation x;

	lockdep_assert_irqs_disabled();
	if (!v || !fki_view_published(v) || !fki_view_drained(v) ||
	    c->user_mode || c->user_window || c->foreign_cr3 != c->kernel_cr3 ||
	    c->cr3_at_exit != fki_view_cr3(v) || c->foreign_cr3 != c->cr3_at_exit ||
	    c->irq_loan_pa != v->loan_pa || c->irq_loan_bytes != v->loan_bytes ||
	    c->reason != FKI_EXIT_EVENT || (r->vector & 0xff) != X86_TRAP_BP ||
	    r->error || r->cs != FKI_FOREIGN_CS || r->ss != 0x10 ||
	    r->rip != base + 0x70c1b9 || !irq_loan_page(v, r->rip - 1, &x) ||
	    x.pa != r->rip - 1 - MONTEREY_ALIAS || x.write || !x.execute ||
	    READ_ONCE(*(const u8 *)__va(x.pa)) != 0xcc)
		return;

	s->matched = true;
	/* Retain this invocation's arguments if the saved slot is unreadable.
	 * A nested call may differ from the first panic retained in the slot.
	 */
	s->message = r->r13;
	s->format = r->r15;
	s->data = r->r12;
	/* Five saved registers and 24 local bytes below the frame pointer. */
	if (r->rsp >= low && r->rsp - low <= SZ_16K - 0x60 && r->rbp == r->rsp + 0x40)
		s->stack_ok = debugger_stack_word(v, low, r->rbp + 8, &s->immediate) &&
			      debugger_stack_word(v, low, r->rbp + 0x18, &s->frame_caller);

	/* _current_percpu_base returned gs:8 in RAX. R14 is the relocated
	 * _percpu_slot_debugger_state. Bias addition follows XNU's LEA.
	 */
	if (r->r14 != base + 0xc968b8 || c->foreign_gs != c->irq_cpu_data ||
	    !irq_word(v, c->irq_cpu_data + 8, true, &bias) || bias != r->rax)
		return;
	state = r->r14 + bias;
	if (state > ULONG_MAX - 0x40)
		return;
	/* Seven aligned words from op at +8 through entry_count at +0x38. */
	for (i = 0; i < ARRAY_SIZE(fields); i++) {
		if (!irq_word(v, state + (i + 1) * sizeof(*fields), false, &fields[i]))
			return;
	}
	s->op = (u32)fields[0];
	s->message = fields[1];
	s->format = fields[2];
	s->args = fields[3];
	s->data = fields[4];
	s->caller = fields[5];
	s->depth = (u32)fields[6];
	s->state_ok = true;

	/* Darwin x86-64 va_list. Copy available scalar slots, without
	 * advancing the saved cursor or using the panic string as a format.
	 */
	if (s->op != 3 || !s->format || !debugger_stack_word(v, low, s->args, &gp_fp) ||
	    !debugger_stack_word(v, low, s->args + 8, &overflow) ||
	    !debugger_stack_word(v, low, s->args + 16, &saved))
		return;
	gp = (u32)gp_fp;
	if (gp > 48 || (gp & 7))
		return;
	for (; s->count < ARRAY_SIZE(s->values); s->count++) {
		unsigned long va;

		if (gp < 48) {
			if (check_add_overflow(saved, (unsigned long)gp, &va))
				break;
			gp += 8;
		} else {
			va = overflow;
			if (check_add_overflow(overflow, sizeof(unsigned long), &overflow))
				break;
		}
		if (!debugger_stack_word(v, low, va, &s->values[s->count]))
			break;
	}
}

#define MONTEREY_STACK_PAGES 4
#define MONTEREY_STACK_SIZE (MONTEREY_STACK_PAGES * PAGE_SIZE)
#define MONTEREY_IKS_SIZE 80
#define MONTEREY_DISPATCH_SIZE (64 + 160)

/* scdatas[0] is installed by cpu_desc_load. Load_context/Switch_context
 * set CPU_ACTIVE_STACK and CPU_KERNEL_STACK from TH_KERNEL_STACK. Verify
 * all three before treating any part of the current stack as writable.
 * This profile only accepts Monterey's default 16 KiB guarded kstack.
 */
static bool irq_stack_pages(const struct fki_view *v, const struct fki_cpu *c,
			    unsigned long *base, unsigned long *pages)
{
	struct fki_translation x;
	unsigned long gs = c->user_mode ? c->foreign_kgs : c->foreign_gs, thread, top, value, ist;
	unsigned int n, j;

	if (gs != c->irq_cpu_data || gs < MONTEREY_ALIAS ||
	    gs - MONTEREY_ALIAS >= c->irq_args_pa ||
	    !irq_word(v, gs, true, &value) || value != gs ||
	    !irq_word(v, gs + 32, true, &value) || (u32)value ||
	    !irq_word(v, gs + 40, true, &value) || value ||
	    !irq_word(v, gs + 80, true, &value) || (value >> 32) ||
	    !irq_word(v, gs + 88, true, &value) || !(value >> 32) ||
	    !irq_word(v, gs + 4296, true, &value) || (u32)value ||
	    !irq_word(v, gs + 16, true, &thread) || (long)thread >= 0 ||
	    !irq_word(v, gs + 48, true, base) || (*base & ~PAGE_MASK) ||
	    (long)*base >= 0 || *base > ULONG_MAX - MONTEREY_STACK_SIZE ||
	    !irq_word(v, gs + 56, true, &top) ||
	    top != *base + MONTEREY_STACK_SIZE - MONTEREY_IKS_SIZE ||
	    !irq_word(v, thread + 136, false, &value) || value != *base ||
	    !irq_word(v, gs + 64, true, &ist) || (long)ist >= 0 ||
	    (ist & ~PAGE_MASK) || (ist > *base && ist - *base < 2 * MONTEREY_STACK_SIZE) ||
	    (!c->user_mode && (c->regs.rsp > top ||
	     (c->regs.rsp & ~15UL) < *base + MONTEREY_DISPATCH_SIZE)) ||
	    lookup_view(v, *base - 1, &x) || lookup_view(v, *base + MONTEREY_STACK_SIZE, &x))
		return false;

	/* Validate all stack pages before taking any direct map address.
	 * The active stack must be dynamic RAM beyond the entire loader
	 * prefix. Disallow page aliasing within either stack and between
	 * them. hndl_allintrs uses the stack at CPU_INT_STACK_TOP. */
	for (n = 0; n < 2 * MONTEREY_STACK_PAGES; n++) {
		unsigned long va = n < MONTEREY_STACK_PAGES ?
			*base + n * PAGE_SIZE : ist - (2 * MONTEREY_STACK_PAGES - n) * PAGE_SIZE;

		if (!irq_loan_page(v, va, &x) || !x.write || x.execute ||
		    (n < MONTEREY_STACK_PAGES && !owned_private(v, c, x.pa)) ||
		    seal_conflict(&v->seal, x.pa, PAGE_SIZE, _PAGE_RW))
			return false;
		for (j = 0; j < n; j++)
			if (pages[j] == x.pa)
				return false;
		pages[n] = x.pa;
	}
	return true;
}

/*
 * Called under interval_lock, on the owner CPU with IRQs off. The
 * published root, the pin and the epoch remain live until commit.
 * Keep IF in the original context. This entry has no user-mode path.
 */
unsigned long fki_view_prepare_irq_frame(const struct fki_view *v,
					 const struct fki_cpu *c)
{
	const struct fki_regs *r = &c->regs;
	const u64 frame[5] = { r->rip, r->cs, r->rflags, r->rsp, r->ss };
	unsigned long pages[2 * MONTEREY_STACK_PAGES], base, sp, done = 0;
	unsigned long entry = c->inject_rip;
	struct fki_translation x;

	lockdep_assert_irqs_disabled();
	if (!v || !fki_view_published(v) || c->cpu != raw_smp_processor_id() ||
	    c->foreign_cr3 != fki_view_cr3(v) || v->loan_pa != c->irq_loan_pa ||
	    v->loan_bytes != c->irq_loan_bytes || !v->loan_bytes ||
	    r->cs != FKI_FOREIGN_CS || r->ss != 0x10 ||
	    (r->vector & 0xff) != LOCAL_TIMER_VECTOR || r->error ||
	    !(r->rflags & X86_EFLAGS_IF) || entry != c->irq_vector_entry ||
	    entry < MONTEREY_ALIAS || entry - MONTEREY_ALIAS >= c->irq_args_pa ||
	    !irq_loan_page(v, entry, &x) || x.pa != entry - MONTEREY_ALIAS ||
	    !x.execute || x.write || !irq_stack_pages(v, c, &base, pages))
		return 0;

	/* Use only the already verified PFNs. No second walk can fail
	 * between writes when the five words straddle a page boundary. */
	sp = (r->rsp & ~15UL) - sizeof(frame);
	while (done < sizeof(frame)) {
		unsigned long offset = sp + done - base;
		unsigned long in_page = offset & ~PAGE_MASK;
		unsigned long bytes = min(sizeof(frame) - done, PAGE_SIZE - in_page);

		memcpy(__va(pages[offset >> PAGE_SHIFT] + in_page),
		       (const u8 *)frame + done, bytes);
		done += bytes;
	}
	return sp;
}

/* Only the selected original stubs. #PF and #GP consume the
 * hardware error word. #BP and #UD synthesize it in idt64.s. */
int fki_cpu_kernel_deliver(struct fki_cpu *c, const struct fki_view *v)
{
	struct fki_regs *r = &c->regs;
	struct fki_translation x;
	unsigned long entry, pages[2 * MONTEREY_STACK_PAGES], base, sp, n;
	u64 frame[] = { r->error, r->rip, r->cs, r->rflags, r->rsp, r->ss };
	unsigned int first = 0;

	lockdep_assert_irqs_disabled();
	if (!v || !c->user_abi || c->user_mode || c->user_window || c->inject_rip ||
	    c->foreign_cr3 != c->kernel_cr3 || fki_view_cr3(v) != c->kernel_cr3 ||
	    !fki_view_published(v) || r->cs != FKI_FOREIGN_CS || r->ss != 0x10 ||
	    (long)r->rip >= 0 || !irq_loan_page(v, r->rip, &x) || x.write || !x.execute ||
	    !irq_stack_pages(v, c, &base, pages))
		return -EACCES;
	switch (r->vector & 0xff) {
	case X86_TRAP_PF:
		if (fki_cpu_fault_owner(c) != FKI_FAULT_FOREIGN || (r->error & (BIT(2) | BIT(3))))
			return -EFAULT;
		entry = c->pf_entry;
		break;
	case X86_TRAP_GP: entry = c->gp_entry; break;
	case X86_TRAP_UD: entry = c->ud_entry; first = 1; break;
	case X86_TRAP_BP: entry = c->bp_entry; first = 1; break;
	default: return -EINVAL;
	}
	if ((first && r->error) || entry < MONTEREY_ALIAS ||
	    entry - MONTEREY_ALIAS >= c->irq_args_pa || !irq_loan_page(v, entry, &x) ||
	    x.pa != entry - MONTEREY_ALIAS || !x.execute || x.write)
		return -EFAULT;
	sp = (r->rsp & ~15UL) - (ARRAY_SIZE(frame) - first) * sizeof(u64);
	for (n = first; n < ARRAY_SIZE(frame); n++) {
		unsigned long off = sp - base + (n - first) * sizeof(u64);

		memcpy(__va(pages[off >> PAGE_SHIFT] + offset_in_page(off)), &frame[n], sizeof(u64));
	}
	r->rip = entry;
	r->rsp = sp;
	r->rflags &= ~(X86_EFLAGS_IF | X86_EFLAGS_TF | X86_EFLAGS_NT | X86_EFLAGS_RF);
	c->handler_pending = true;
	return 0;
}

static unsigned long view_rights(const struct fki_translation *x)
{
	return _PAGE_PRESENT | (x->write ? _PAGE_RW : 0) | (x->execute ? 0 : _PAGE_NX);
}

static int check_idle_leaf(const struct fki_view *first, unsigned long pa,
			   unsigned long size, unsigned long e)
{
	struct fki_translation x;

	while (size) {
		unsigned long bytes;

		if (!lookup_view(first, pa, &x) || x.pa != pa ||
		    ((e & _PAGE_RW) && !x.write) || (!(e & _PAGE_NX) && !x.execute))
			return -EACCES;
		bytes = min(size, x.remaining);
		size -= bytes;
		pa += bytes;
	}
	return 0;
}

static bool same_translation(const struct fki_view *first, const struct fki_view *next,
			     unsigned long addr, bool write, bool execute)
{
	struct fki_translation a, b;

	return lookup_view(first, addr, &a) && lookup_view(next, addr, &b) &&
	       a.pa == b.pa && (!write || b.write) && (!execute || b.execute);
}

/* An early FS/GS base can deliberately name an unmapped guard. Keep
 * that guard absent as well as preserving live per-CPU translations. */
static bool same_base(const struct fki_view *first, const struct fki_view *next,
		      unsigned long addr)
{
	struct fki_translation a, b;
	bool mapped = lookup_view(first, addr, &a);

	if (!addr)
		return true;
	if (lookup_view(next, addr, &b) != mapped)
		return false;
	return !mapped || (a.pa == b.pa && (!a.write || b.write));
}

/* The first instructions after Idle use the high boot_args alias and
 * the paired sample in the adjacent EFI page. Per-PFN permission checks
 * alone cannot exclude substituting a different read-only loan page. */
static bool monterey_boot_aliases(const struct fki_view *view, unsigned long args_pa)
{
	const unsigned long high = 0xffffff8000000000UL;
	struct fki_translation args, efi;

	if ((args_pa & ~PAGE_MASK) || args_pa > (1UL << 32) - 2 * PAGE_SIZE)
		return false;
	return lookup_view(view, high + args_pa, &args) && args.pa == args_pa &&
	       args.write && !args.execute &&
	       lookup_view(view, high + args_pa + PAGE_SIZE, &efi) &&
	       efi.pa == args_pa + PAGE_SIZE && !efi.write && !efi.execute;
}

/* Inspect only validated Linux-owned copies after the original test failed.
 * A zero rights mask means absent. Equality of translations is recorded
 * without printing the addresses. */
static noinline void resume_reason(const struct fki_view *prev, const struct fki_view *next,
				   const struct fki_cpu *cpu, unsigned long args_pa)
{
	const unsigned long high = 0xffffff8000000000UL;
	const unsigned long addr[] = { high + args_pa, high + args_pa + PAGE_SIZE,
		cpu->regs.rip, cpu->regs.rsp - 1, cpu->foreign_gs, cpu->foreign_fs };
	static const char * const names[] = { "args", "efi", "rip", "stack", "gs", "fs" };
	unsigned int i;

	if ((args_pa & ~PAGE_MASK) || args_pa > (1UL << 32) - 2 * PAGE_SIZE) {
		pr_info("fki: view rejected stage=resume reason=args-range\n");
		return;
	}
	for (i = 0; i < ARRAY_SIZE(addr); i++) {
		struct fki_translation a, b;
		bool old, new, match;

		if (i >= 4 && !addr[i])
			continue;
		if (i == 3 && !cpu->regs.rsp) {
			pr_info("fki: view rejected stage=resume reason=null-stack\n");
			continue;
		}
		old = lookup_view(prev, addr[i], &a);
		new = lookup_view(next, addr[i], &b);
		match = old && new && a.pa == b.pa;
		pr_info("fki: resume %s prev=%#lx next=%#lx same=%u prev_identity=%u next_identity=%u\n",
			names[i], old ? view_rights(&a) : 0, new ? view_rights(&b) : 0,
			match, i < 2 && old && a.pa == addr[i] - high,
			i < 2 && new && b.pa == addr[i] - high);
	}
}

int fki_view_check_resume(const struct fki_view *first, const struct fki_view *next,
			  const struct fki_cpu *cpu, unsigned long args_pa)
{
	if (!monterey_boot_aliases(first, args_pa) || !monterey_boot_aliases(next, args_pa) ||
	    !same_translation(first, next, cpu->regs.rip, false, true) ||
	    !cpu->regs.rsp || !same_translation(first, next, cpu->regs.rsp - 1, true, false) ||
	    !same_base(first, next, cpu->foreign_gs) || !same_base(first, next, cpu->foreign_fs)) {
		if (IS_ENABLED(CONFIG_DEBUG_ENTRY)) {
			pr_info("fki: view rejected stage=resume reason=continuity\n");
			resume_reason(first, next, cpu, args_pa);
		}
		return -EACCES;
	}
	return 0;
}

static bool seal_translation(const struct fki_view *v, unsigned long va,
			     unsigned long pa, bool writable)
{
	struct fki_translation x;

	return lookup_view(v, va, &x) && x.pa == pa && !x.execute && x.write == writable;
}

/* Both aliases must still name the exact original writable data.
 * Never copy services through a read-only alias or the sealed extent. */
bool fki_view_service_pages(const struct fki_view *v, unsigned long first, size_t bytes)
{
	const struct fki_view_seal *s = &v->seal;
	unsigned long pa, base = s->physmap_start - s->start;

	if (!s->end || !bytes || ((first | bytes) & ~PAGE_MASK) || first >= SZ_4G ||
	    bytes > SZ_4G - first || (first < s->end && first + bytes > s->start))
		return false;
	for (pa = first; pa < first + bytes; pa += PAGE_SIZE)
		if (!seal_translation(v, 0xffffff8000000000UL + pa, pa, true) ||
		    !seal_translation(v, base + pa, pa, true))
			return false;
	return true;
}

/*
 * Monterey physmap_init() maps at most 4 GiB of loan plus 4 GiB of
 * address-space allowance and an 8-bit PUD offset. That fits exactly one
 * PML4 slot below KERNEL_KEXTS_INDEX (510). The old view must already
 * identify both aliases. Neither the direct VA nor an unrelated read-only
 * alias may stand in for the physmap. All overlaps were checked on import.
 */
int fki_view_check_seal(const struct fki_view *first, const struct fki_view *prev,
			const struct fki_view *next, bool sealing)
{
	const unsigned long direct = 0xffffff8000000000UL;
	const unsigned long phys_slot = 0xfffffe8000000000UL;
	const struct fki_view_seal *s = &next->seal;
	unsigned long base = s->physmap_start - s->start, pa;

	if (s->start >= s->end || s->end > SZ_4G ||
	    ((s->start | s->end) & ~PAGE_MASK) || (base & (PUD_SIZE - 1)) ||
	    base < phys_slot || base - phys_slot > 255 * PUD_SIZE)
		return -ERANGE;
	if (sealing ? !!prev->seal.end : (prev->seal.start != s->start ||
					  prev->seal.end != s->end ||
					  prev->seal.physmap_start != s->physmap_start))
		return -ESTALE;
	for (pa = s->start; pa < s->end; pa += PAGE_SIZE) {
		if (!seal_translation(first, pa, pa, true) ||
		    !seal_translation(first, direct + pa, pa, true) ||
		    !seal_translation(prev, direct + pa, pa, sealing) ||
		    !seal_translation(prev, base + pa, pa, sealing) ||
		    !seal_translation(next, direct + pa, pa, false) ||
		    !seal_translation(next, base + pa, pa, false))
			return view_denied("seal", "alias", pa >= next->loan_pa &&
					   pa - next->loan_pa < next->loan_bytes ?
					   pa - next->loan_pa : ~0UL, PAGE_SIZE, 0, 0, 0, 0);
		cond_resched();
	}
	return 0;
}

/*
 * All source PFNs for a landed view are checked against the same live
 * allocation before this walk. A sparse table can be high in that loan,
 * but must be ordinary writable, non-executable RAM in the original
 * identity mapping. Copy once into an unpublished hardware page. Only
 * these bytes are interpreted, never a second read of the staging alias.
 */
static int copy_import_table(const struct fki_view_import *in, unsigned long index,
			     unsigned long *table)
{
	struct fki_translation x;
	struct page *page;
	unsigned long pa;
	void *src;

	if (!in->loan) {
		memcpy(table, in->image + index * PAGE_SIZE, PAGE_SIZE);
		return 0;
	}
	if (index >= in->nr_pages)
		return -ERANGE;
	if (in->kernel_sync && index >= in->first_dynamic &&
	    (!in->owned || !in->owned[index]))
		return view_denied("import", "table-owner",
				   in->table_pa - in->leaf_pa + PFN_PHYS(index),
				   PAGE_SIZE, 0, 0, 1, 0);
	pa = in->table_pa + PFN_PHYS(index);
	if (!lookup_view(in->first_view, pa, &x))
		return view_denied("import", "table-absent", pa - in->leaf_pa, PAGE_SIZE,
				   0, 0, _PAGE_PRESENT | _PAGE_RW | _PAGE_NX, 0);
	if (x.pa != pa || !x.write || x.execute)
		return view_denied("import", x.pa != pa ? "table-alias" : "table-rights",
				   pa - in->leaf_pa, PAGE_SIZE, 0, 0,
				   _PAGE_PRESENT | _PAGE_RW | _PAGE_NX, view_rights(&x));
	page = pfn_to_page(PHYS_PFN(pa));
	if (is_page_hwpoison(page))
		return -EHWPOISON;
	src = kmap_local_page(page);
	memcpy(table, src, PAGE_SIZE);
	kunmap_local(src);
	return 0;
}

/* Monterey osfmk/i386/pmap.h. Neither bit belongs in a Linux hardware
 * translation. A pmap invalidation may land with the PTE lock still set. */
#define XNU_PTE_SWLOCK	BIT_ULL(52)
#define XNU_PTE_WIRED	BIT_ULL(54)
/* pmap_nest() tags the PDPTE of each whole 1 GiB subtree it shares from
 * a nested (shared region) pmap. pmap_unnest() and
 * pmap_adjust_unnest_parameters() read it back from the logical tables,
 * so it is cleared only in an unpublished Linux copy. */
#define XNU_PDPTE_NESTED	BIT_ULL(53)

/*
 * Monterey pmap_create_options copies the kernel PML4 slots and keeps
 * only the doublemap in the upper half of the separate user PML4. In
 * the selected owned BSP that slot is KERNEL_KASAN_PML4_FIRST - 1.
 * pmap_expand_pml4 installs the SAME lower subtrees in both. Compare
 * those roots before any pointer is rewritten and walk each shared
 * child exactly once. This proves shape only, never user entry.
 */
#define MONTEREY_DBLMAP_SLOT (494 - 1)

/* view_denied() offsets are loan-relative; ~0UL when outside the loan. */
static unsigned long import_off(const struct fki_view_import *in, unsigned long pa)
{
	return pa >= in->leaf_pa && pa - in->leaf_pa < in->leaf_bytes ? pa - in->leaf_pa : ~0UL;
}

static int check_task_roots(const struct fki_view_import *in, const unsigned long *root)
{
	unsigned long *user, *idle;
	bool shape = false;
	int i, rc;

	user = kmalloc(PAGE_SIZE, GFP_KERNEL);
	idle = kmalloc(PAGE_SIZE, GFP_KERNEL);
	rc = -ENOMEM;
	if (!user || !idle)
		goto out;
	rc = copy_import_table(in, in->user_index, user);
	if (!rc)
		rc = copy_import_table(in, in->idle_index, idle);
	if (rc)
		goto out;
	/* Copy failures above report their own reason. From here on the
	 * slot names the first mismatch; PTRS_PER_PTE means the whole table. */
	rc = -EACCES;
	shape = true;
	i = MONTEREY_DBLMAP_SLOT;
	if (!(idle[MONTEREY_DBLMAP_SLOT] & _PAGE_PRESENT))
		goto out;
	/* The CPL3 member is imported from the same user PML4. Its source
	 * upper half holds exactly the doublemap, which the Linux copy
	 * drops: every CPL3 exit lands in Linux, never in __HIB. */
	if (in->user_root) {
		i = PTRS_PER_PTE;
		if (memcmp(user, root, PAGE_SIZE))
			goto out;
		for (i = PTRS_PER_PTE / 2; i < PTRS_PER_PTE; i++)
			if (user[i] != (i == MONTEREY_DBLMAP_SLOT ? idle[i] : 0))
				goto out;
		rc = 0;
		goto out;
	}
	for (i = 0; i < PTRS_PER_PTE; i++) {
		if (i < PTRS_PER_PTE / 2) {
			if (idle[i] || user[i] != root[i])
				goto out;
		} else if (root[i] != idle[i] ||
			   user[i] != (i == MONTEREY_DBLMAP_SLOT ? idle[i] : 0)) {
			goto out;
		}
	}
	rc = 0;
out:
	if (shape && rc)
		view_denied("task", in->user_root ? "user-root" : "kernel-root",
			    import_off(in, in->table_pa + PFN_PHYS(in->root_index)), PAGE_SIZE,
			    4, i, 0, 0);
	kfree(idle);
	kfree(user);
	return rc;
}

/* Debug-only reason for an import refusal that is not a rights decision.
 * Same offset rule as view_denied(); want names unrecognized or offending
 * entry bits (never a frame), have the entry's diagnostic flags. */
static noinline int import_invalid(const struct fki_view_import *in, int rc,
				   const char *reason, unsigned long pa, int level,
				   int slot, unsigned long want, unsigned long have)
{
	if (IS_ENABLED(CONFIG_DEBUG_ENTRY))
		pr_info("fki: view rejected stage=import reason=%s off=%#lx level=%d slot=%d want=%#lx have=%#lx rc=%d\n",
			reason, import_off(in, pa), level, slot, want, have, rc);
	return rc;
}

/* In a landed walk copies is NULL. Levels 1..4 mark source tables.
 * Mark task data in the same PFN array, including all large-leaf PFNs.
 * A table discovered later will therefore reject a prior data alias.
 * A user mapping is neither evidence of allocation ownership nor a
 * reason to weaken the execute ceiling on its identity mapping. */
#define FKI_USER_DATA	BIT(7)
#define FKI_USER_WRITE	BIT(6)
#define FKI_USER_EXEC	BIT(5)

static int check_task_leaf(const struct fki_view_import *in, u8 *levels,
			   unsigned long pa, unsigned long size, unsigned long access)
{
	unsigned long index, pages = PHYS_PFN(size);
	u8 rights = FKI_USER_DATA;

	if (pa < in->table_pa || !(access & _PAGE_USER))
		return view_denied("task", pa < in->table_pa ? "user-range" : "user-supervisor",
				   import_off(in, pa), size, 1, 0, access, 0);
	index = PHYS_PFN(pa - in->table_pa);
	if (index < in->first_dynamic || index >= in->nr_pages ||
	    pages > in->nr_pages - index)
		return view_denied("task", "user-range", import_off(in, pa), size, 1, 0, access, 0);
	if (access & _PAGE_RW)
		rights |= FKI_USER_WRITE;
	if (!(access & _PAGE_NX))
		rights |= FKI_USER_EXEC;
	while (pages--) {
		u8 old = levels[index];

		if (!in->owned || in->owned[index] != FKI_VM_ALLOCATED ||
		    (old && !(old & FKI_USER_DATA)) ||
		    (((old | rights) & (FKI_USER_WRITE | FKI_USER_EXEC)) ==
		     (FKI_USER_WRITE | FKI_USER_EXEC)))
			return view_denied("task", !in->owned || in->owned[index] != FKI_VM_ALLOCATED ?
					   "user-owner" : old && !(old & FKI_USER_DATA) ? "user-role" :
					   "user-wx", import_off(in, in->table_pa + PFN_PHYS(index)),
					   PAGE_SIZE, 1, 0, access, old);
		levels[index++] = old | rights;
	}
	return 0;
}

/* A large leaf may fail inside the range. Walk the immutable ceiling
 * only on rejection. Do not read a guest table again. */
static noinline void report_idle_leaf(const struct fki_view_import *in, unsigned long pa,
				      unsigned long size, unsigned long e, int level, int slot)
{
	while (size) {
		struct fki_translation x;
		unsigned long step;
		bool found = lookup_view(in->first_view, pa, &x);

		if (!found || x.pa != pa || ((e & _PAGE_RW) && !x.write) ||
		    (!(e & _PAGE_NX) && !x.execute)) {
			view_denied("import", !found ? "idle-absent" :
				    x.pa != pa ? "idle-alias" : "idle-rights",
				    pa - in->leaf_pa, size, level, slot,
				    e & FKI_DIAG_BITS, found ? view_rights(&x) : 0);
			break;
		}
		step = min(size, x.remaining);
		pa += step;
		size -= step;
	}
}

static int import_level(struct fki_view *v, const struct fki_view_import *in,
			unsigned long **copies, u8 *levels, unsigned long *table, int level,
			bool user, unsigned long inherited)
{
	int i, rc;

	for (i = 0; i < PTRS_PER_PTE; i++) {
		unsigned long e = table[i], pa = e & PTE_PFN_MASK, size, child;
		bool leaf = level == 1 || (level < 4 && (e & _PAGE_PSE));
		bool u = level == 4 ? (in->user_half && i < PTRS_PER_PTE / 2) : user;
		unsigned long access = (e & inherited & (_PAGE_USER | _PAGE_RW)) |
				       ((e | inherited) & _PAGE_NX);
		unsigned long allowed;
		unsigned long *copy;

		if (level == 4 && in->user_root && i >= PTRS_PER_PTE / 2) {
			table[i] = 0;
			continue;
		}
		if (in->kernel_sync && leaf) {
			/* The logical pmap may retain metadata on removal. A
			 * non-present leaf never carries a frame in the copy. */
			if (!(e & _PAGE_PRESENT)) {
				table[i] = 0;
				continue;
			}
			e &= ~(XNU_PTE_SWLOCK | XNU_PTE_WIRED);
			table[i] = e;
		}
		/* Monterey shared region (vm_shared_region_enter -> pmap_nest):
		 * only a present table pointer in the user half of a task
		 * pmap may carry the nesting tag. Everything below, including
		 * ownership, rights, roles and range, applies unchanged to the
		 * shared subtree. A tag anywhere else stays an unknown bit. */
		if (in->kernel_sync && u && level == 3 && !leaf &&
		    (e & (_PAGE_PRESENT | XNU_PDPTE_NESTED)) ==
		    (_PAGE_PRESENT | XNU_PDPTE_NESTED)) {
			e &= ~XNU_PDPTE_NESTED;
			table[i] = e;
		}
		if (in->first_view) {
			/* This snapshot came from writable staging. Admit only the
			 * bits used by Monterey, including hardware A/D status. */
			allowed = PTE_PFN_MASK | _PAGE_PRESENT | _PAGE_RW |
				  _PAGE_NX | _PAGE_ACCESSED;
			if (leaf)
				allowed |= _PAGE_DIRTY;
			if (level == 2)
				allowed |= _PAGE_PSE;
			if (u)
				allowed |= _PAGE_USER;
			if (e & ~allowed)
				return import_invalid(in, -EINVAL, "entry-bits", pa, level, i,
						      e & ~allowed, e & FKI_DIAG_BITS);
		}

		if (!(e & _PAGE_PRESENT)) {
			if (e)
				return import_invalid(in, -EINVAL, "absent-bits", pa, level, i,
						      e & ~PTE_PFN_MASK, 0);
			continue;
		}
		/* A lower-half tag cannot override a supervisor ancestor. */
		if (u && !(access & _PAGE_USER))
			return view_denied("task", "user-ancestor", ~0UL, 0, level, i,
					   e & FKI_DIAG_BITS, inherited);
		if (level == 4 && ((e & _PAGE_PSE) ||
				   (in->loan && i < PTRS_PER_PTE / 2 && !in->user_half)))
			return import_invalid(in, -EINVAL, "root-entry", pa, level, i,
					      e & _PAGE_PSE, e & FKI_DIAG_BITS);
		if (leaf) {
			size = level == 1 ? PAGE_SIZE : level == 2 ? PMD_SIZE : PUD_SIZE;
			if (in->first_view && (pa & (size - 1)))
				return import_invalid(in, -EINVAL, "leaf-align", pa, level, i,
						      size - 1, e & FKI_DIAG_BITS);
			if (level > 1)
				pa &= ~(size - 1) & PTE_PFN_MASK;
			if ((e & (u ? FKI_LEAF_BAD & ~_PAGE_USER : FKI_LEAF_BAD)) ||
			    (level > 1 && (e & _PAGE_PAT_LARGE)) ||
			    (level == 1 && (e & _PAGE_PAT)) ||
			    pa < in->leaf_pa || size > in->leaf_bytes ||
			    pa - in->leaf_pa > in->leaf_bytes - size) {
				bool outside = pa < in->leaf_pa || size > in->leaf_bytes ||
					pa - in->leaf_pa > in->leaf_bytes - size;

				return view_denied("import", outside ? "leaf-range" : "leaf-flags",
						   outside ? ~0UL : pa - in->leaf_pa, size,
						   level, i, e & FKI_DIAG_BITS, 0);
			}
			if (seal_conflict(&in->seal, pa, size, e))
				return view_denied("import", "sealed", pa - in->leaf_pa, size,
						   level, i, e & FKI_DIAG_BITS, _PAGE_NX);
			if (u) {
				rc = check_task_leaf(in, levels, pa, size, access);
				if (rc)
					return rc;
			}
			if (in->first_view) {
				/* Keep the original, conservative raw leaf ceiling
				 * even when an ancestor further narrows the access.
				 * XNULINUX 2026-12-12: a CPL3-executable leaf of a
				 * task pair is admitted on lease evidence instead of
				 * the loader's NX identity right. check_task_leaf()
				 * has confined it to dynamic pages of the bound loan
				 * above Idle, with no writable user alias and no table
				 * role in this view; fki_view_pair_levels() extends
				 * both checks across the pair. Supervisor execution
				 * stays refused by SMEP (fki_cpu_user_entry_safe). */
				bool uexec = u && in->user_half && !(access & _PAGE_NX);

				rc = check_idle_leaf(in->first_view, pa, size,
						     uexec ? e | _PAGE_NX : e);
				if (rc) {
					if (IS_ENABLED(CONFIG_DEBUG_ENTRY) && rc == -EACCES)
						report_idle_leaf(in, pa, size, uexec ? e | _PAGE_NX : e,
								 level, i);
					return rc;
				}
			}
			continue;
		}
		if ((e & ((u ? 0 : _PAGE_USER) | _PAGE_PWT | _PAGE_PCD)) || pa < in->table_pa ||
		    pa - in->table_pa >= in->nr_pages * PAGE_SIZE)
			return import_invalid(in, -EINVAL, pa < in->table_pa ||
					      pa - in->table_pa >= in->nr_pages * PAGE_SIZE ?
					      "table-range" : "table-flags", pa, level, i,
					      e & ((u ? 0 : _PAGE_USER) | _PAGE_PWT | _PAGE_PCD),
					      e & FKI_DIAG_BITS);
		child = (pa - in->table_pa) >> PAGE_SHIFT;
		/* The loader shares subtrees between its two known aliases.
		 * IdlePML4 has independent kernel, physmap and doublemap tables.
		 * Reject sharing here before adding Linux transition mappings. */
		if (u && (child < in->first_dynamic || !in->owned ||
			  in->owned[child] != FKI_VM_ALLOCATED))
			return view_denied("task", child < in->first_dynamic ? "user-table-range" :
					   "user-table-owner", import_off(in, pa), PAGE_SIZE,
					   level, i, e & FKI_DIAG_BITS, 0);
		if (child == in->root_index)
			return import_invalid(in, -EINVAL, "table-root", pa, level, i, 0,
					      e & FKI_DIAG_BITS);
		if (levels[child]) {
			if (!copies || levels[child] != level - 1)
				return import_invalid(in, -EINVAL, "table-reuse", pa, level, i,
						      level - 1, levels[child]);
			copy = copies[child];
		} else {
			if (v->nr_tables >= FKI_VIEW_IMPORT_MAX)
				return import_invalid(in, -E2BIG, "table-limit", pa, level, i,
						      FKI_VIEW_IMPORT_MAX, v->nr_tables);
			cond_resched();
			levels[child] = level - 1;
			copy = view_table_alloc(v);
			if (!copy)
				return -ENOMEM;
			if (copies)
				copies[child] = copy;
			rc = copy_import_table(in, child, copy);
			if (rc)
				return rc;
			rc = import_level(v, in, copies, levels, copy, level - 1, u, access);
			if (rc)
				return rc;
		}
		table[i] = __pa(copy) | (e & ~PTE_PFN_MASK);
	}
	return 0;
}

int fki_view_import(struct fki_view *v, const struct fki_view_import *in)
{
	unsigned long **copies = NULL;
	u8 *levels;
	int rc;

	if (!v || !in || !in->nr_pages || in->root_index >= in->nr_pages ||
	    (in->table_pa | in->leaf_pa | in->leaf_bytes) & ~PAGE_MASK || !in->leaf_bytes)
		return -EINVAL;
	/* User halves only for a landed task pmap in the bound loan. */
	if (in->user_half && (!in->kernel_sync || !in->loan || !in->seal.end ||
	    !in->first_dynamic || in->first_dynamic >= in->nr_pages ||
	    in->idle_index >= in->first_dynamic || in->root_index < in->first_dynamic ||
	    in->user_index < in->first_dynamic || in->user_index >= in->nr_pages ||
	    (in->user_root ? in->user_index != in->root_index : in->user_index == in->root_index)))
		return -EINVAL;
	if (in->user_half && (!in->owned || in->owned[in->root_index] != FKI_VM_ALLOCATED ||
			      in->owned[in->user_index] != FKI_VM_ALLOCATED))
		return view_denied("task", "root-owner", ~0UL, PAGE_SIZE, 4, 0, 0, 0);
	if (in->user_root && !in->user_half)
		return -EINVAL;
	if (in->loan) {
		unsigned long pfn, n, start = PHYS_PFN(in->table_pa);

		if (!in->first_view || in->image ||
		    xnufusion_mm_loan_bounds(in->loan, &pfn, &n) ||
		    in->leaf_pa != PFN_PHYS(pfn) || in->leaf_bytes != PFN_PHYS(n) ||
		    start < pfn || start - pfn >= n || in->nr_pages > n - (start - pfn))
			return -ERANGE;
	} else if (!in->image || in->kernel_sync) {
		return -EINVAL;
	}
	/* Monterey bootstrap uses at most the first 4 GiB. Only the byte
	 * visitation array spans sparse RAM, never an image of the loan. */
	if (in->nr_pages > (in->kernel_sync ? PHYS_PFN(SZ_4G) : FKI_VIEW_IMPORT_MAX))
		return -E2BIG;
	if (fki_view_published(v) || v->nr_tables != 1 ||
	    memchr_inv(v->pgd, 0, PAGE_SIZE))
		return -EBUSY;
	/* Only the validated loader image shares identity and high tables.
	 * Never alias an Idle subtree into a Linux transition mapping. */
	if (!in->first_view)
		copies = kvcalloc(in->nr_pages, sizeof(*copies), GFP_KERNEL);
	levels = in->levels;
	if (levels && memchr_inv(levels, 0, in->nr_pages))
		levels = NULL;
	else if (!levels)
		levels = kvcalloc(in->nr_pages, 1, GFP_KERNEL);
	rc = -ENOMEM;
	if ((copies || in->first_view) && levels) {
		levels[in->root_index] = 4;
		rc = copy_import_table(in, in->root_index, (unsigned long *)v->pgd);
		if (!rc && in->user_half) {
			/* Mark the partner and Idle PML4s as tables. For the
			 * user member the root and user index coincide. */
			levels[in->user_index] = levels[in->idle_index] = 4;
			rc = check_task_roots(in, (unsigned long *)v->pgd);
		}
		if (!rc)
			rc = import_level(v, in, copies, levels, (unsigned long *)v->pgd,
					  4, false, _PAGE_USER | _PAGE_RW);
	}
	if (!rc) {
		v->seal = in->seal;
		if (in->loan) {
			v->loan_pa = in->leaf_pa;
			v->loan_bytes = in->leaf_bytes;
		}
	}
	kvfree(copies);
	if (levels != in->levels)
		kvfree(levels);
	else if (rc && levels)
		memset(levels, 0, in->nr_pages);
	if (rc) {
		struct page *page, *next;

		/* Drop every partial copy; the empty root may be reused. */
		list_for_each_entry_safe(page, next, &v->tables, lru) {
			if (page_address(page) == (void *)v->pgd)
				continue;
			list_del(&page->lru);
			__free_page(page);
		}
		v->nr_tables = 1;
		memset(v->pgd, 0, PAGE_SIZE);
	}
	return rc;
}

/*
 * XNULINUX 2026-12-12. Both members of a task pair are imported from the
 * same quiescent loan with independent role arrays. A page may be a table
 * in both (the shared lower subtrees), but never a table in one and user
 * data in the other, and never user-writable in one and user-executable
 * in the other. Levels 1..4 are table roles; FKI_USER_* are data roles.
 */
/* The role arrays are indexed from table_pa, not from the loan: name the
 * basis instead of passing an index as a loan offset to view_denied(). */
static noinline int pair_denied(const char *reason, unsigned long index, u8 kernel, u8 user)
{
	if (IS_ENABLED(CONFIG_DEBUG_ENTRY))
		pr_info("fki: view rejected stage=pair reason=%s table_index=%#lx kernel_role=%#x user_role=%#x\n",
			reason, index, kernel, user);
	return -EACCES;
}

int fki_view_pair_levels(const u8 *kernel, const u8 *user, unsigned long nr_pages)
{
	unsigned long i;

	if (!kernel || !user || !nr_pages)
		return -EINVAL;
	for (i = 0; i < nr_pages; i++) {
		u8 a = kernel[i], b = user[i];
		bool ta = a && !(a & FKI_USER_DATA), tb = b && !(b & FKI_USER_DATA);

		if (((a | b) & FKI_USER_DATA) && a != b)
			return pair_denied("data-role", i, a, b);
		if (!a || !b)
			continue;
		if (ta != tb || (ta && a != b) ||
		    (((a | b) & (FKI_USER_WRITE | FKI_USER_EXEC)) ==
		     (FKI_USER_WRITE | FKI_USER_EXEC)))
			return pair_denied(ta != tb || (ta && a != b) ? "table-role" : "wx", i, a, b);
		if (!(i & 4095))
			cond_resched();
	}
	return 0;
}

/*
 * CPL3 runs on the user member, which maps no anchor and no Linux data
 * beyond what PTI's cpu_entry_area exposes; the exit to CPL3 executes VERW
 * where Linux clears CPU buffers, and every exit restores SPEC_CTRL,
 * untrains and clears BHB as Linux's user entry does (fki_switch_64.S).
 * That covers Meltdown and the VERW-based classes (MDS, TAA, MMIO, RFDS,
 * TSA) on every CPU through Linux's own feature bits.
 *
 * L1TF: Linux protects against user space only through PTE inversion,
 * effective when L1TF_PTEINV is set and no RAM lies at or above
 * MAX_PA/2 (l1tf_apply_mitigation sets the bit even under l1tf=off). The
 * tables a CPL3 slice walks are Linux-built and immutable once published
 * (fki_view_map refuses a published view); their only non-present
 * entries are all-zero (import_level), the one value Linux itself leaves
 * uninverted (pgtable-invert.h).
 *
 * SMEP and SMAP stay required: the kernel member maps the user half.
 */
bool fki_cpu_user_entry_safe(void)
{
	unsigned long cr4 = cr4_read_shadow();
	bool l1tf = !boot_cpu_has_bug(X86_BUG_L1TF) ||
		    (boot_cpu_has(X86_FEATURE_L1TF_PTEINV) && max_pfn <= l1tf_pfn_limit());

	return l1tf &&
	       cpu_feature_enabled(X86_FEATURE_SMEP) && cpu_feature_enabled(X86_FEATURE_SMAP) &&
	       (cr4 & X86_CR4_SMEP) && (cr4 & X86_CR4_SMAP) &&
	       (__read_cr4() & (X86_CR4_SMEP | X86_CR4_SMAP)) == (X86_CR4_SMEP | X86_CR4_SMAP);
}

/* A supervisor RW NX word of dynamic loan RAM, above the bootstrap
 * prefix and outside the seal. Used only for XNU thread state. */
static bool user_abi_page(const struct fki_view *v, const struct fki_cpu *c,
			  unsigned long va, struct fki_translation *x)
{
	return irq_loan_page(v, va, x) && x->write && !x->execute &&
	       owned_private(v, c, x->pa) &&
	       !seal_conflict(&v->seal, x->pa & PAGE_MASK, PAGE_SIZE, _PAGE_RW);
}

static bool user_abi_access(const struct fki_view *v, const struct fki_cpu *c,
			    unsigned long va, void *buf, size_t bytes, bool write)
{
	struct fki_translation x;

	while (bytes) {
		size_t n;

		if (!user_abi_page(v, c, va, &x))
			return false;
		n = min_t(size_t, bytes, PAGE_SIZE - (x.pa & ~PAGE_MASK));
		if (write)
			memcpy(__va(x.pa), buf, n);
		else
			memcpy(buf, __va(x.pa), n);
		buf += n;
		va += n;
		bytes -= n;
	}
	return true;
}

static bool user_abi_word(const struct fki_view *v, const struct fki_cpu *c,
			  unsigned long va, u64 *value)
{
	return !(va & 7) && user_abi_access(v, c, va, value, sizeof(*value), false);
}

#define FKI_USER_RFLAGS_OK (X86_EFLAGS_CF | X86_EFLAGS_FIXED | X86_EFLAGS_PF | \
			    X86_EFLAGS_AF | X86_EFLAGS_ZF | X86_EFLAGS_SF | \
			    X86_EFLAGS_TF | X86_EFLAGS_IF | X86_EFLAGS_DF | \
			    X86_EFLAGS_OF | X86_EFLAGS_RF | X86_EFLAGS_AC | X86_EFLAGS_ID)
#define FKI_USER_VA_END	(1UL << 47)

static bool user_pair_current(const struct fki_cpu *c, const struct fki_view *kview)
{
	return c->user_abi && kview && fki_view_published(kview) &&
	       c->cpu == raw_smp_processor_id() && c->kernel_cr3 == fki_view_cr3(kview) &&
	       c->user_cr3 && c->user_cr3 != c->kernel_cr3 &&
	       kview->loan_pa == c->irq_loan_pa && kview->loan_bytes == c->irq_loan_bytes;
}

/* scdatas is static image data, not a freshly grabbed page. The PCB
 * and the kernel stack must be independent private VM allocations. */
static bool current_user_state(const struct fki_view *v, const struct fki_cpu *c,
			       u64 *state, u64 *top)
{
	const struct fki_xnu_user_abi *a = c->user_abi;
	unsigned long gs = c->irq_cpu_data, uber, th, base, ktop, val;
	u64 tstack, iss;

	if (gs < MONTEREY_ALIAS || gs - MONTEREY_ALIAS >= c->irq_args_pa ||
	    !irq_word(v, gs, true, &val) || val != gs ||
	    !irq_word(v, gs + a->cpu_task_map, true, &val) || (u32)val != a->task64 ||
	    !irq_word(v, gs + (a->cpu_has_ldt & ~7), true, &val) ||
	    (u32)(val >> (8 * (a->cpu_has_ldt & 7))) ||
	    !irq_word(v, gs + a->cpu_active_thread, true, &th) || (long)th >= 0 ||
	    th > ULONG_MAX - max(a->th_stack, a->th_iss) ||
	    !user_abi_word(v, c, th + a->th_iss, &iss) ||
	    !user_abi_word(v, c, th + a->th_stack, &tstack) ||
	    !irq_word(v, gs + a->cpu_active_stack, true, &base) || base != tstack ||
	    (long)base >= 0 || (base & ~PAGE_MASK) || base > ULONG_MAX - MONTEREY_STACK_SIZE ||
	    !irq_word(v, gs + a->cpu_kernel_stack, true, &ktop) ||
	    ktop != base + MONTEREY_STACK_SIZE - MONTEREY_IKS_SIZE ||
	    !irq_word(v, gs + a->cpu_uber_isf, true, &uber) ||
	    (long)iss >= 0 || (iss & 15) || iss > ULONG_MAX - a->r64_size ||
	    uber != iss + a->r64_trapno || (iss < base + MONTEREY_STACK_SIZE &&
	    iss + a->r64_size > base))
		return false;
	*top = ktop;
	*state = iss;
	return true;
}

/* Failure-only reason for a refused XNUURET1 frame. Flag bits and
 * selectors only; never a user or kernel address. */
static noinline int uret_denied(const char *reason, u64 value)
{
	if (IS_ENABLED(CONFIG_DEBUG_ENTRY))
		pr_info("fki: uret rejected reason=%s value=%#llx\n", reason, value);
	return -EPERM;
}

/*
 * XNUURET1. Replaces Monterey's CR3 switch, SWAPGS and IRETQ/SYSRET in
 * ret_to_user. The saved state is read once from the kernel member, the
 * frame is checked as the CPU would on IRETQ to CPL3 plus the Linux
 * policy (IF set, IOPL 0, lower-half canonical RIP/RSP, XNU's 64-bit user
 * selectors), and the next entry loads only the user member.
 */
int fki_cpu_user_load(struct fki_cpu *c, const struct fki_view *kview,
		      unsigned long state_va)
{
	const struct fki_xnu_user_abi *a = c->user_abi;
	struct fki_regs saved = {};
	u64 gpr[15], word, flavor, frame[5], state, top, rfl;
	bool syscall;
	u32 i;

	lockdep_assert_irqs_disabled();
	if (!user_pair_current(c, kview) || c->user_mode || c->user_window ||
	    c->foreign_cr3 != c->kernel_cr3 || c->regs.cs != FKI_FOREIGN_CS ||
	    c->foreign_gs != c->irq_cpu_data || (state_va & 15) || !a->r64_size ||
	    state_va > ULONG_MAX - a->r64_size ||
	    !current_user_state(kview, c, &state, &top) || state_va != state)
		return -EINVAL;
	/* The whole save area must be dynamic loan RAM, not only the words read. */
	for (word = state_va & PAGE_MASK; word < state_va + a->r64_size; word += PAGE_SIZE) {
		struct fki_translation x;

		if (!user_abi_page(kview, c, word, &x))
			return -EFAULT;
	}
	flavor = 0;
	if (!user_abi_access(kview, c, state_va + a->ss_flavor, &flavor, sizeof(u32), false) ||
	    (u32)flavor != a->ss_64)
		return -EPROTO;
	if (!user_abi_word(kview, c, state_va + a->r64_rip, &frame[0]) ||
	    !user_abi_word(kview, c, state_va + a->r64_cs, &frame[1]) ||
	    !user_abi_word(kview, c, state_va + a->r64_rflags, &frame[2]) ||
	    !user_abi_word(kview, c, state_va + a->r64_rsp, &frame[3]) ||
	    !user_abi_word(kview, c, state_va + a->r64_ss, &frame[4]))
		return -EFAULT;
	syscall = frame[1] == a->syscall_cs;
	if (syscall)
		frame[1] = a->user64_cs;
	/* Monterey stores (rflags & ~EFL_USER_CLEAR) | EFL_USER_SET, i.e. IF
	 * without the always-one bit 1 (set_thread_state64, machine_thread_create).
	 * Its IRETQ and SYSRET set bit 1 in RFLAGS whatever the image holds.
	 * Do the same for the local frame only; every other bit is checked as
	 * read, and SYSRET's R11 below keeps the saved word unchanged. */
	rfl = frame[2];
	frame[2] |= X86_EFLAGS_FIXED;
	if (frame[0] >= FKI_USER_VA_END)
		return uret_denied("rip", 0);
	if (frame[3] >= FKI_USER_VA_END)
		return uret_denied("rsp", 0);
	if (frame[1] != a->user64_cs || (frame[1] & 3) != 3)
		return uret_denied("cs", frame[1]);
	if (frame[4] != a->user_ds || (frame[4] & 3) != 3)
		return uret_denied("ss", frame[4]);
	if (frame[2] & ~FKI_USER_RFLAGS_OK)
		return uret_denied("rflags", frame[2] & ~FKI_USER_RFLAGS_OK);
	if (!(frame[2] & X86_EFLAGS_IF))
		return uret_denied("rflags-if", frame[2]);
	for (i = 0; i < ARRAY_SIZE(a->r64_gpr); i++)
		if (!user_abi_word(kview, c, state_va + a->r64_gpr[i], &gpr[i]))
			return -EFAULT;
	/* Read each GPR once. Model the RCX/R11 result of XNU's SYSRET
	 * even though the hardware return uses the checked IRET frame. */
	static_assert(sizeof(gpr) == offsetof(struct fki_regs, vector));
	memcpy(&saved, gpr, sizeof(gpr));
	saved.rip = frame[0];
	saved.cs = frame[1];
	saved.rflags = frame[2];
	saved.rsp = frame[3];
	saved.ss = frame[4];
	if (syscall) {
		/* idt64.s L_sysret: RCX = saved RIP, R11 = saved RFL word. */
		saved.rcx = saved.rip;
		saved.r11 = rfl;
	}
	c->regs = saved;
	/* Monterey's SWAPGS: kernel GS base becomes the inactive one. */
	swap(c->foreign_gs, c->foreign_kgs);
	/* Null data selectors at CPL3; the bases come from the MSR images. */
	memset(c->foreign_sel, 0, sizeof(c->foreign_sel));
	c->foreign_cr3 = c->user_cr3;
	c->user_mode = true;
	return 0;
}

/*
 * A CPL3 exception, or an IRQ owed to XNU while in CPL3, enters Monterey
 * exactly where its own trampolines would have arrived after the CR3 and
 * GS switch: ks_dispatch_user with the 8-word ISF at CPU_UBER_ISF of the
 * current thread. Linux writes only that ISF, in the kernel member, and
 * the next entry loads only the kernel member. IF is clear at original handler entry. The
 * interrupted IF is in the ISF. Delivery stays deferred by user_window until
 * XNU is on its kernel stack. CR2 is the saved foreign_cr2.
 */
int fki_cpu_user_deliver(struct fki_cpu *c, const struct fki_view *kview,
			 unsigned int trapno, u64 error, bool intr, bool syscall)
{
	const struct fki_xnu_user_abi *a = c->user_abi;
	u64 isf[8], uber, top, base, state, va;
	unsigned long pages[2 * MONTEREY_STACK_PAGES], stack;
	unsigned int j;
	struct fki_translation x;

	lockdep_assert_irqs_disabled();
	if (!user_pair_current(c, kview) || !c->user_mode ||
	    c->foreign_cr3 != c->user_cr3 || c->regs.cs != a->user64_cs ||
	    c->regs.ss != a->user_ds || c->foreign_kgs != c->irq_cpu_data ||
	    a->isf64_size != sizeof(isf) || trapno > 0xff ||
	    !(c->regs.rflags & X86_EFLAGS_IF) || (intr && syscall) ||
	    !current_user_state(kview, c, &state, &top) ||
	    !irq_stack_pages(kview, c, &stack, pages))
		return -EFAULT;
	uber = state + a->r64_trapno;
	base = top + MONTEREY_IKS_SIZE - MONTEREY_STACK_SIZE;
	if (base != stack || (uber & 15))
		return -EFAULT;
	for (va = state & PAGE_MASK; va < state + a->r64_size; va += PAGE_SIZE) {
		if (!user_abi_page(kview, c, va, &x))
			return -EFAULT;
		for (j = 0; j < ARRAY_SIZE(pages); j++)
			if (pages[j] == x.pa)
				return -EFAULT;
	}
	if (!irq_loan_page(kview, a->ks_dispatch_user, &x) || !x.execute || x.write ||
	    a->ks_dispatch_user < MONTEREY_ALIAS ||
	    x.pa != a->ks_dispatch_user - MONTEREY_ALIAS ||
	    a->ks_dispatch_user - MONTEREY_ALIAS >= c->irq_args_pa)
		return -EFAULT;
	isf[0] = syscall ? a->t_syscall : trapno;
	isf[1] = syscall ? a->hndl_syscall : intr ? a->hndl_allintrs : a->hndl_alltraps;
	isf[2] = error;
	isf[3] = c->regs.rip;
	isf[4] = syscall ? a->syscall_cs : c->regs.cs;
	isf[5] = c->regs.rflags;
	isf[6] = c->regs.rsp;
	isf[7] = c->regs.ss;
	if (!user_abi_access(kview, c, uber, isf, sizeof(isf), true))
		return -EFAULT;
	c->regs.rip = a->ks_dispatch_user;
	c->regs.rsp = uber;
	c->regs.cs = FKI_FOREIGN_CS;
	c->regs.ss = 0x10;
	c->regs.rflags = X86_EFLAGS_FIXED;
	c->handler_pending = true;
	swap(c->foreign_gs, c->foreign_kgs);
	memset(c->foreign_sel, 0, sizeof(c->foreign_sel));
	c->foreign_cr3 = c->kernel_cr3;
	c->user_mode = false;
	c->user_window = true;
	c->user_kstack_base = base;
	return 0;
}

/*
 * Everything the transition touches while the foreign root is loaded: its
 * text, the block (tables read-only, the rest read/write) and this CPU's
 * hardware TSS, through which IST stacks are found. Nothing else of Linux.
 */
/*
 * The CPL3 member omits the anchor (Linux CR3, RSP, GS bases, callee-saved
 * registers, MSRs): as with PTI's cpu_entry_area it keeps only entry text,
 * descriptor tables, stacks and the TSS. Gates leave it through the GDT
 * page roots before their first anchor access (fki_switch_64.S).
 */
static int map_transition(struct fki_cpu *c, struct fki_view *v, bool anchor)
{
	unsigned long b = (unsigned long)c;
	struct cpu_entry_area *cea = get_cpu_entry_area(c->cpu);
	int rc;

	rc = fki_view_map_kernel(v, (unsigned long)__fki_text_start,
				 __fki_text_end - __fki_text_start, PAGE_KERNEL_ROX);
	if (!rc && anchor)
		rc = fki_view_map_kernel(v, b, PAGE_SIZE, PAGE_KERNEL);
	if (!rc)
		rc = fki_view_map_kernel(v, b + FKI_PG_IDT * PAGE_SIZE, 2 * PAGE_SIZE, PAGE_KERNEL_RO);
	if (!rc)
		rc = fki_view_map_kernel(v, b + FKI_PG_ENTRY_STACK * PAGE_SIZE,
					 (FKI_PG_XSAVE - FKI_PG_ENTRY_STACK) * PAGE_SIZE, PAGE_KERNEL);
#ifdef CONFIG_X86_FKI_XROOT_SELFTEST
	if (!rc && cmpxchg(&fail_map_cpu, c, NULL) == c)
		rc = -ENOMEM;
#endif
	if (!rc)
		rc = fki_view_map_kernel(v, (unsigned long)&cea->tss.x86_tss, sizeof(cea->tss.x86_tss),
					 PAGE_KERNEL_RO);
	return rc;
}

int fki_cpu_map_into(struct fki_cpu *c, struct fki_view *v)
{
	return map_transition(c, v, true);
}

int fki_cpu_map_user_into(struct fki_cpu *c, struct fki_view *v)
{
	return map_transition(c, v, false);
}

/* Linux owns the classification; the frame and CR2 stay in c for the owner. */
enum fki_fault_owner fki_cpu_fault_owner(const struct fki_cpu *c)
{
	unsigned long a = c->foreign_cr2;
	unsigned long tss = (unsigned long)&get_cpu_entry_area(c->cpu)->tss.x86_tss & PAGE_MASK;

	if ((c->regs.vector & 0xff) != X86_TRAP_PF)
		return FKI_FAULT_NONE;
	if (in_range(a, (unsigned long)__fki_text_start, __fki_text_end - __fki_text_start) ||
	    in_range(a, (unsigned long)c, FKI_BLOCK_SIZE) || in_range(a, tss, PAGE_SIZE) ||
	    in_range(c->regs.rip, (unsigned long)__fki_text_start,
		     __fki_text_end - __fki_text_start))
		return FKI_FAULT_LINUX;
	return FKI_FAULT_FOREIGN;
}

/* ---- entry/exit around the switch ---- */

bool fki_cpu_host_supported(void)
{
	return boot_cpu_has(X86_FEATURE_APIC) && !apic_is_disabled &&
	       apic != &apic_noop && apic->send_IPI && num_online_cpus() > 1 &&
	       fki_nmi_recall_admissible() &&
	       !cpu_feature_enabled(X86_FEATURE_FRED) && !pgtable_l5_enabled() &&
	       !(__read_cr4() & X86_CR4_CET) && !cpu_feature_enabled(X86_FEATURE_SEV_ES) &&
	       cpu_feature_enabled(X86_FEATURE_XSAVE);
}

/* Linux eagerly switches PKRU (x86_pkru_load). kernel_fpu_end() does
 * not undo a PKRU restore. Like XFEATURE_MASK_USER_RESTORE, omit that
 * component in both directions, including XRSTOR of the initial state.
 * Keep the full active XCR0 for policy comparison and layout sizing.
 */
static u64 fki_xstate_mask(const struct fki_cpu *c)
{
	return c->xcr0 & ~(u64)XFEATURE_MASK_PKRU;
}
static void fki_xstate_enter(struct fki_cpu *c)
{
	void *area = block_page(c, FKI_PG_XSAVE);
	u64 mask = fki_xstate_mask(c);
	u32 lo = mask, hi = mask >> 32;

	kernel_fpu_begin();
	asm volatile("xrstor64 (%0)" : : "r"(area), "a"(lo), "d"(hi) : "memory");
}

static void fki_xstate_exit(struct fki_cpu *c)
{
	void *area = block_page(c, FKI_PG_XSAVE);
	u64 mask = fki_xstate_mask(c);
	u32 lo = mask, hi = mask >> 32;

	asm volatile("xsave64 (%0)" : : "r"(area), "a"(lo), "d"(hi) : "memory");
	kernel_fpu_end();
}

static bool monterey_avx_state(u32 max_basic);

/* Initial foreign xstate: legacy region valid, every component initial. */
int fki_cpu_xstate_init(struct fki_cpu *c)
{
	unsigned int eax, ebx, ecx, edx;
	u8 *area = block_page(c, FKI_PG_XSAVE);

	if (!(__read_cr4() & X86_CR4_OSXSAVE))
		return -EOPNOTSUPP;
	cpuid_count(0xd, 0, &eax, &ebx, &ecx, &edx);
	if (ebx > 3 * PAGE_SIZE)
		return -E2BIG;
	/* Only the Intel Monterey path successfully prepares SYSENTER.
	 * Check the actual enabled layout before the first guest restore.
	 * Keep the original oversize errno and all native Intel checks. */
	if (c->monterey_sysenter) {
		unsigned int cpu = get_cpu();
		int rc = 0;

		if (cpu != c->cpu)
			rc = -EXDEV;
		else if (!monterey_avx_state(cpuid_eax(0)))
			rc = -EOPNOTSUPP;

		put_cpu();
		if (rc)
			return rc;
	}
	c->xcr0 = xgetbv(XCR_XFEATURE_ENABLED_MASK);
	*(u16 *)(area + 0) = 0x37f;		/* FCW */
	*(u32 *)(area + 24) = 0x1f80;		/* MXCSR */
	*(u64 *)(area + 512) = XFEATURE_MASK_FPSSE;	/* XSTATE_BV */
	return 0;
}

static const u32 fki_msrs[FKI_NR_ENTRY_MSRS] = {
	MSR_LSTAR, MSR_STAR, MSR_CSTAR, MSR_SYSCALL_MASK,
	[FKI_NR_SYSCALL_MSRS] = MSR_IA32_SYSENTER_CS,
	MSR_IA32_SYSENTER_ESP, MSR_IA32_SYSENTER_EIP,
};

/*
 * Both decoders need L1D, L1I and unified L2. xnul_amd_plan also
 * requires unified L3, consistent line sizes and whole SMT groups.
 * Bound the walk and ensure the size fits Monterey's u32 cache slots.
 */
static bool monterey_cache_geometry(u32 leaf, u32 threads)
{
	bool amd = leaf == 0x8000001d;
	u32 a, b, c, d, seen = 0, line = 0;
	unsigned int i;

	for (i = 0; i < 16; i++) {
		u32 slot, width, sharing;
		u64 bytes;

		cpuid_count(leaf, i, &a, &b, &c, &d);
		if (!(a & 0x1f))
			return amd ? seen == 0xf : (seen & 7) == 7;
		switch (a & 0xff) { /* level[7:5], type[4:0] */
		case 0x21:
			slot = BIT(0);
			break;
		case 0x22:
			slot = BIT(1);
			break;
		case 0x43:
			slot = BIT(2);
			break;
		case 0x63:
			slot = BIT(3);
			break;
		default:
			/* Apple ignores additional Intel levels such as L4. */
			if (!amd && (a & 0x1f) <= 3 && ((a >> 5) & 7) > 3)
				continue;
			return false;
		}
		if (seen & slot)
			return false;
		seen |= slot;
		width = (b & 0xfff) + 1;
		bytes = (u64)width * (((b >> 12) & 0x3ff) + 1) * ((b >> 22) + 1);
		if (bytes > U32_MAX || c == U32_MAX)
			return false;
		bytes *= c + 1;
		if (bytes > U32_MAX)
			return false;

		if (amd) {
			sharing = ((a >> 14) & 0xfff) + 1;
			if ((line && line != width) || !threads || sharing % threads ||
			    (slot == BIT(2) && bytes % 1024))
				return false;
			line = width;
		}
	}
	return false;
}

static bool monterey_amd_topology(u32 max_basic, u32 max_ext)
{
	u32 a, b, c, d, logical, threads, smt = 0, package = 0;
	u32 apic = 0, shift = 0;
	unsigned int i;

	if (max_ext < 0x8000001e || !this_cpu_has(X86_FEATURE_TOPOEXT) ||
	    !(cpuid_ecx(0x80000001) & BIT(22)))
		return false;
	logical = (cpuid_ecx(0x80000008) & 0xff) + 1;
	threads = ((cpuid_ebx(0x8000001e) >> 8) & 0xff) + 1;
	if (logical % threads)
		return false;

	/* xnul_discover prefers a complete 0xb topology when present. */
	if (max_basic >= 0xb) {
		for (i = 0; i < 32; i++) {
			cpuid_count(0xb, i, &a, &b, &c, &d);
			b &= 0xffff;
			if (!b) {
				if (smt && package) {
					if (package % smt)
						return false;
					threads = smt;
				}
				break;
			}
			if (i && (d != apic || (a & 31) < shift))
				return false;
			apic = d;
			shift = a & 31;
			switch ((c >> 8) & 0xff) {
			case 1:
				if (smt)
					return false;
				smt = b;
				break;
			case 2:
				if (package)
					return false;
				package = b;
				break;
			}
		}
		if (i == 32)
			return false;
	}
	return monterey_cache_geometry(0x8000001d, threads);
}

/*
 * Both vendors use the same owned AVX layout.
 * CPUID.0D.0:EBX reports the current standard layout, not the
 * maximum size in ECX. Linux owns XCR0 and CR4 throughout.
 */
static bool monterey_avx_state(u32 max_basic)
{
	const u32 required = BIT(0) | BIT(24) | BIT(25) | BIT(26); /* FPU, FXSR, SSE, SSE2 */
	const u32 control = X86_CR4_OSFXSR | X86_CR4_OSXMMEXCPT | X86_CR4_OSXSAVE;
	const u32 avx = BIT(26) | BIT(27) | BIT(28); /* XSAVE, OSXSAVE, AVX */
	const u32 pku = BIT(3) | BIT(4); /* PKU, OSPKE */
	u32 a, b, c, d, size;
	u64 xcr0;

	if (max_basic < 0xd || max_basic >= 0x80000000 ||
	    (cpuid_edx(1) & required) != required || (cpuid_ecx(1) & avx) != avx ||
	    (read_cr0() & (X86_CR0_TS | X86_CR0_EM | X86_CR0_NE | X86_CR0_MP)) !=
		    (X86_CR0_NE | X86_CR0_MP) ||
	    !this_cpu_has(X86_FEATURE_XSAVE) || !this_cpu_has(X86_FEATURE_OSXSAVE) ||
	    !this_cpu_has(X86_FEATURE_AVX) || (__read_cr4() & control) != control)
		return false;

	cpuid_count(0xd, 0, &a, &b, &c, &d);
	xcr0 = xgetbv(XCR_XFEATURE_ENABLED_MASK);
	if ((xcr0 != 7 && xcr0 != 0x207 && xcr0 != 0x1f) || (xcr0 & a) != xcr0 ||
	    b < 832 || b > c || b > 3 * PAGE_SIZE)
		return false;
	size = b;
	cpuid_count(0xd, 2, &a, &b, &c, &d);
	if (a != 256 || b != 576 || (c & 1))
		return false;
	if (xcr0 == 7)
		return size == 832;

	/* This path uses standard XSAVE64. BNDCSR contains BNDCFGU and
	 * BNDSTATUS only. Leave Linux's separate supervisor MSR untouched. */
	if (xcr0 == 0x1f) {
		u64 bndcfgs;

		if (cpu_data(smp_processor_id()).x86_vendor != X86_VENDOR_INTEL ||
		    cpuid_eax(1) != 0x906e9 || size != 1088 || !this_cpu_has(X86_FEATURE_MPX))
			return false;
		cpuid_count(7, 0, &a, &b, &c, &d);
		if (!(b & BIT(14)))
			return false;
		cpuid_count(0xd, 3, &a, &b, &c, &d);
		if (a != 64 || b != 960 || (c & 1))
			return false;
		cpuid_count(0xd, 4, &a, &b, &c, &d);
		if (a != 64 || b != 1024 || (c & 1))
			return false;
		return !rdmsrq_safe(MSR_IA32_BNDCFGS, &bndcfgs) && !bndcfgs;
	}

	if (!this_cpu_has(X86_FEATURE_PKU) || !this_cpu_has(X86_FEATURE_OSPKE) ||
	    !(__read_cr4() & X86_CR4_PKE) || (cpuid_ecx(7) & pku) != pku)
		return false;
	cpuid_count(0xd, 9, &a, &b, &c, &d);
	return a == 8 && b >= 832 && b == size - 8 && !(c & 1);
}

/*
 * Apple 8020.140.41 cpuid_set_cpufamily() panics on an unknown family.
 * Keep its model table and machine_check.c pre-C0 exclusions separate
 * from hardware capability discovery. Never substitute another family.
 */
static bool monterey_intel_compatible(const struct cpuinfo_x86 *host)
{
	if (host->x86 != 6)
		return false;
	switch (host->x86_model) {
	case 0x3c: /* Haswell */
		return host->x86_stepping >= 3;
	case 0x45: /* Haswell ULT */
	case 0x46: /* Crystalwell */
		return host->x86_stepping >= 1;
	case 0x17: case 0x1a: case 0x1e: case 0x1f: case 0x2e:
	case 0x25: case 0x2c: case 0x2f: case 0x2a: case 0x2d:
	case 0x3a: case 0x3e: case 0x3f: case 0x3d: case 0x47:
	case 0x4e: case 0x5e: case 0x55: case 0x8e: case 0x9e:
	case 0x7e: case 0x9f: case 0x7d:
		return true;
	default:
		return false;
	}
}

/* Monterey reads CPUID directly on this pinned CPU. Match the signature
 * against Linux's local CPU record before inspecting vendor-specific data.
 */
static bool monterey_cpu_supported(void)
{
	const struct cpuinfo_x86 *host = &cpu_data(smp_processor_id());
	/* Extended EDX: SYSCALL, NX, RDTSCP and long mode. */
	const u32 required = BIT(11) | BIT(20) | BIT(27) | BIT(29);
	u32 max_basic, ebx, ecx, edx, max_ext, signature;
	u64 caps;

	cpuid(0, &max_basic, &ebx, &ecx, &edx);
	max_ext = cpuid_eax(0x80000000);
	if (max_basic < 4 || max_basic >= 0x80000000 || max_ext < 0x80000001 ||
	    !(cpuid_edx(1) & BIT(5)) || !this_cpu_has(X86_FEATURE_MSR) ||
	    (cpuid_edx(0x80000001) & required) != required ||
	    !this_cpu_has(X86_FEATURE_SYSCALL) || !this_cpu_has(X86_FEATURE_NX) ||
	    !this_cpu_has(X86_FEATURE_RDTSCP) || !this_cpu_has(X86_FEATURE_LM))
		return false;

	signature = cpuid_eax(1);
	if (x86_family(signature) != host->x86 || x86_model(signature) != host->x86_model ||
	    x86_stepping(signature) != host->x86_stepping)
		return false;
	/* One CPU record cannot qualify heterogeneous core types. */
	if (this_cpu_has(X86_FEATURE_HYBRID_CPU) ||
	    (max_basic >= 7 && (cpuid_edx(7) & BIT(15))))
		return false;

	if (host->x86_vendor == X86_VENDOR_AMD) {
		/* AuthenticAMD. Only families decoded by xnul_discover. */
		if (ebx != 0x68747541 || edx != 0x69746e65 || ecx != 0x444d4163 ||
		    !this_cpu_has(X86_FEATURE_ZEN) ||
		    (host->x86 != 0x17 && host->x86 != 0x19))
			return false;
		return monterey_amd_topology(max_basic, max_ext) &&
		       (cpuid_edx(0x80000007) & BIT(8)) && !(cpuid_edx(7) & BIT(29)) &&
		       monterey_avx_state(max_basic);
	}

	if (host->x86_vendor != X86_VENDOR_INTEL || ebx != 0x756e6547 ||
	    edx != 0x49656e69 || ecx != 0x6c65746e ||
	    !monterey_intel_compatible(host) || !(cpuid_edx(1) & BIT(11)) ||
	    !this_cpu_has(X86_FEATURE_SEP) || !monterey_cache_geometry(4, 0))
		return false;

	/* Retain the real SEGCHK classification. Linux must also allow
	 * the read-only capability MSR when raw leaf 7 advertises it.
	 */
	if (max_basic >= 7 && (cpuid_edx(7) & BIT(29)) &&
	    (!this_cpu_has(X86_FEATURE_ARCH_CAPABILITIES) ||
	     rdmsrq_safe(MSR_IA32_ARCH_CAPABILITIES, &caps)))
		return false;
	return true;
}

/* As in Linux idt_syscall_init(), Intel does not use CSTAR. */
static bool monterey_skip_msr(bool sysenter, unsigned int index)
{
	return sysenter && fki_msrs[index] == MSR_CSTAR;
}

int fki_cpu_prepare_monterey_sysenter(struct fki_cpu *c)
{
	const u64 required = EFER_LMA | EFER_SCE | EFER_NX;
	unsigned int cpu = get_cpu();
	bool intel = cpu_data(cpu).x86_vendor == X86_VENDOR_INTEL;
	unsigned int i, nr = intel ? ARRAY_SIZE(fki_msrs) : FKI_NR_SYSCALL_MSRS;
	u64 value;
	int rc = -EOPNOTSUPP;

	if (c->cpu != cpu) {
		rc = -EXDEV;
		goto out;
	}
	/* No encryption-bit encoding in the borrowed physical view. */
	if (sme_me_mask || !monterey_cpu_supported() ||
	    rdmsrq_safe(MSR_EFER, &value) || (value & required) != required ||
	    rdmsrq_safe(MSR_TSC_AUX, &value) || wrmsrq_safe(MSR_TSC_AUX, value))
		goto out;

	/*
	 * AMD cannot use SYSENTER in long mode and truncates SYSENTER_EIP.
	 * Leave Linux's triplet alone, including during the probes. Only
	 * the Intel path exchanges it. Neither path changes Linux's EFER.
	 */
	for (i = 0; i < nr; i++) {
		if (monterey_skip_msr(intel, i))
			continue;
		if (rdmsrq_safe(fki_msrs[i], &value) || wrmsrq_safe(fki_msrs[i], value))
			goto out;
	}
	c->monterey_sysenter = intel;
	rc = 0;
out:
	put_cpu();
	return rc;
}

/*
 * System-call entry MSRs are the foreign world's while it runs. TSC_AUX is
 * swapped by the transition itself inside the commit region, because
 * Linux's paranoid entry derives the per-CPU base from it (RDPID).
 */
static void fki_msrs_enter(struct fki_cpu *c, unsigned int nr)
{
	unsigned int i;

	for (i = 0; i < nr; i++) {
		if (monterey_skip_msr(c->monterey_sysenter, i))
			continue;
		rdmsrq(fki_msrs[i], c->linux_msr[i]);
		if (c->user_mode) {
			/* System-call MSRs are temporary on this CPU only.
			 * No EFER writes and no user access to the XNU doublemap.
			 * Intel SYSENTER_CS=0 makes unsupported SYSENTER fault. */
			static const u64 gate[FKI_NR_ENTRY_MSRS] = {
				(unsigned long)__fki_user_syscall,
				(u64)FKI_FOREIGN_CS << 32, 0,
				X86_EFLAGS_IF | X86_EFLAGS_TF | X86_EFLAGS_DF |
				X86_EFLAGS_AC | X86_EFLAGS_NT | X86_EFLAGS_IOPL,
			};

			wrmsrq(fki_msrs[i], gate[i]);
		} else {
			wrmsrq(fki_msrs[i], c->foreign_msr[i]);
		}
	}
}

static void fki_msrs_exit(struct fki_cpu *c, unsigned int nr)
{
	unsigned int i;

	for (i = 0; i < nr; i++) {
		if (monterey_skip_msr(c->monterey_sysenter, i))
			continue;
		if (!c->user_mode)
			rdmsrq(fki_msrs[i], c->foreign_msr[i]);
		wrmsrq(fki_msrs[i], c->linux_msr[i]);
	}
}

/*
 * Processor state the foreign kernel must not change (it is Linux's policy
 * or shared): a difference ends the interval after Linux's value is back.
 */
struct fki_policy {
	unsigned long cr0, cr4;
	u64 efer, xcr0;
	unsigned long dr7;
	u32 pkru;
};

static void fki_policy_read(struct fki_policy *p)
{
	p->cr0 = read_cr0();
	p->cr4 = __read_cr4();
	rdmsrq(MSR_EFER, p->efer);
	/* On return a changed CR4 must not make these reads fault. */
	p->xcr0 = p->cr4 & X86_CR4_OSXSAVE ? xgetbv(XCR_XFEATURE_ENABLED_MASK) : 0;
	p->pkru = p->cr4 & X86_CR4_PKE ? read_pkru() : 0;
	p->dr7 = native_get_debugreg(7);
}

/* Local CPU, IRQs off. Reject before PREP and before taking a flush
 * obligation. A refusal here has no switch and no landing receipt.
 */
bool fki_cpu_xstate_ready(const struct fki_cpu *c)
{
	unsigned long cr4 = __read_cr4();

	/* kernel_fpu_begin_mask may execute an FP instruction before
	 * the first XRSTOR. Reject an unusable host FPU before PREP.
	 * This does not relax the post-switch CR0 comparison. */
	return !(read_cr0() & (X86_CR0_TS | X86_CR0_EM)) && irq_fpu_usable() &&
	       (cr4 & X86_CR4_OSXSAVE) && c->xcr0 &&
	       (!(cr4 & X86_CR4_PKE) || cpu_feature_enabled(X86_FEATURE_OSPKE)) &&
	       xgetbv(XCR_XFEATURE_ENABLED_MASK) == c->xcr0;
}

static bool fki_policy_restore(const struct fki_policy *want)
{
	struct fki_policy now;
	bool changed = false;

	fki_policy_read(&now);
	if (now.cr4 != want->cr4) {
		native_write_cr4(want->cr4);
		changed = true;
	}
	if (now.xcr0 != want->xcr0) {
		xsetbv(XCR_XFEATURE_ENABLED_MASK, want->xcr0);
		changed = true;
	}
	if (now.dr7 != want->dr7) {
		native_set_debugreg(7, want->dr7);
		changed = true;
	}
	if (now.efer != want->efer) {
		wrmsrq(MSR_EFER, want->efer);
		changed = true;
	}
	if (now.cr0 != want->cr0) {
		native_write_cr0(want->cr0);
		changed = true;
	}
	/* A missing PKE bit on return prevented the snapshot. Recheck with
	 * the original CR4 in place. write_pkru skips an unchanged value.
	 */
	if ((want->cr4 & X86_CR4_PKE) &&
	    (!(now.cr4 & X86_CR4_PKE) || now.pkru != want->pkru)) {
		write_pkru(want->pkru);
		changed = true;
	}
	WARN_ONCE(changed, "fki: foreign code changed Linux's CR0/CR4/EFER/XCR0/DR7/PKRU. Restored\n");
	return changed;
}

/*
 * Per slice, IRQs off on c->cpu. The GDT page roots let a gate leave the
 * user member before touching the anchor; the user root is the one this
 * entry loads, 0 for a CPL0 slice. SPEC_CTRL values for the boundary are
 * Linux's own: the kernel value and its IBRS_EXIT form.
 */
static void fki_boundary_prepare(struct fki_cpu *c)
{
	u64 *roots = block_page(c, FKI_PG_GDT) + FKI_ROOTS_OFFSET;
	u64 kernel = c->kernel_cr3 ? c->kernel_cr3 : c->foreign_cr3;

	roots[0] = kernel;
	roots[1] = c->foreign_cr3 != kernel ? c->foreign_cr3 : 0;
	if (cpu_feature_enabled(X86_FEATURE_KERNEL_IBRS)) {
		c->spec_ctrl_kernel = this_cpu_read(x86_spec_ctrl_current);
		c->spec_ctrl_foreign = c->spec_ctrl_kernel & ~SPEC_CTRL_IBRS;
	}
}

static noinstr u64 fki_switch_irqoff(struct fki_cpu *c)
{
	u64 reason;

	/* Like guest_state_enter_irqoff(): the foreign interval is an RCU EQS. */
	instrumentation_begin();
	trace_hardirqs_on_prepare();
	lockdep_hardirqs_on_prepare();
	instrumentation_end();
	if (!context_tracking_guest_enter()) {
		instrumentation_begin();
		rcu_virt_note_context_switch();
		instrumentation_end();
	}
	lockdep_hardirqs_on(CALLER_ADDR0);

	reason = __fki_switch(c);

	lockdep_hardirqs_off(CALLER_ADDR0);
	if (!context_tracking_guest_exit()) {
		instrumentation_begin();
		rcu_virt_note_context_switch();
		instrumentation_end();
	}
	instrumentation_begin();
	trace_hardirqs_off_finish();
	instrumentation_end();
	return reason;
}

static bool in_fki_text(u64 rip)
{
	return rip >= (u64)__fki_text_start && rip < (u64)__fki_text_end;
}

static bool apic_in_service(unsigned int vector)
{
	return apic_read(APIC_ISR + (vector / 32) * 0x10) & BIT(vector % 32);
}

static void fki_deliver_mce(void)
{
#ifdef CONFIG_X86_MCE
	/* As KVM after a #MC in its guest: report it as from ring 3. */
	struct pt_regs regs = { .cs = 3, .flags = X86_EFLAGS_IF };

	do_machine_check(&regs);
#endif
}

/*
 * One foreign slice, IRQs off and preemption off on c->cpu. Returns
 * FKI_SLICE_*. Held events are delivered to Linux here, exactly once.
 */
/* Reconstruct idt64_syscall's register image. The INT3 frame uses
 * the supervisor selectors installed by SYSCALL. Only the exact LSTAR
 * return PC, saved user flags and low canonical pointers are eligible. */
static bool syscall_frame(struct fki_cpu *c)
{
	struct fki_regs *r = &c->regs;

	if (!c->user_mode || !c->user_abi || r->cs != FKI_FOREIGN_CS || r->ss != 0x10 ||
	    r->rip != (unsigned long)__fki_user_syscall_after || r->error ||
	    (r->vector & 0xff) != X86_TRAP_BP || (r->rflags & X86_EFLAGS_IF) ||
	    r->rcx >= FKI_USER_VA_END || r->rsp >= FKI_USER_VA_END ||
	    (r->r11 & ~FKI_USER_RFLAGS_OK) || !(r->r11 & X86_EFLAGS_FIXED) ||
	    !(r->r11 & X86_EFLAGS_IF))
		return false;
	r->rip = r->rcx;
	r->rcx = r->rsp;
	r->rflags = r->r11;
	r->cs = c->user_abi->user64_cs;
	r->ss = c->user_abi->user_ds;
	r->error = r->rax = (u32)r->rax;
	return true;
}

int fki_cpu_slice(struct fki_cpu *c)
{
	struct fki_policy policy;
	unsigned int nr_msrs = c->monterey_sysenter ? ARRAY_SIZE(fki_msrs) : FKI_NR_SYSCALL_MSRS;
	u64 reason, held;
	unsigned int vector;
	int kind = FKI_SLICE_ASYNC;
	bool tampered, extint = false;

	lockdep_assert_irqs_disabled();
	if (WARN_ON_ONCE(c->cpu != smp_processor_id()))
		return FKI_SLICE_FAULT;
	fki_policy_read(&policy);
	fki_boundary_prepare(c);
	fki_msrs_enter(c, nr_msrs);
	fki_xstate_enter(c);
	reason = fki_switch_irqoff(c);
#ifdef CONFIG_X86_FKI_ENTRY_SELFTEST
	c->test_return_cr3 = __read_cr3();
#endif
	tampered = fki_policy_restore(&policy);
	fki_xstate_exit(c);
	fki_msrs_exit(c, nr_msrs);

	/*
	 * The foreign kernel must not load any root other than the published
	 * one (nor another PCID). If it did, translations tagged with PCIDs
	 * Linux uses may exist: flush everything before any Linux handler runs
	 * and end the interval.
	 */
	if (reason == FKI_EXIT_EVENT && c->cr3_at_exit != c->foreign_cr3) {
		__flush_tlb_all();
		WARN_ONCE(1, "fki: foreign CR3 %llx at exit, published root %llx\n",
			  c->cr3_at_exit, c->foreign_cr3);
		tampered = true;
	}

	held = c->held;
	c->held = 0;
	vector = c->regs.vector & 0xff;
	if (reason == FKI_EXIT_EVENT && syscall_frame(c)) {
		kind = FKI_SLICE_SYSCALL;
	} else if (reason == FKI_EXIT_EVENT && !(c->regs.cs & 3) && in_fki_text(c->regs.rip)) {
		if (vector == X86_TRAP_NMI)
			held |= FKI_HELD_NMI;
		if (vector == X86_TRAP_MC)
			held |= FKI_HELD_MCE;
		WARN_ONCE(1, "fki: vector %u inside the transition at %pS\n", vector,
			  (void *)c->regs.rip);
		kind = FKI_SLICE_FAULT;
	} else if (reason == FKI_EXIT_EVENT) {
		bool user = c->user_mode && (c->regs.cs & 3) == 3;

		if (vector == X86_TRAP_NMI)
			held |= FKI_HELD_NMI;
		else if (vector == X86_TRAP_MC)
			held |= FKI_HELD_MCE;
		/* CPL3: exceptions belong to XNU; only an IRQ in service (or
		 * a spurious one) is Linux's. A user INT n is never a hostcall. */
		else if (user && (vector == X86_TRAP_DE || vector == X86_TRAP_DB ||
				  vector == X86_TRAP_BP || vector == X86_TRAP_OF ||
				  vector == X86_TRAP_UD || vector == X86_TRAP_GP ||
				  vector == X86_TRAP_MF || vector == X86_TRAP_AC ||
				  vector == X86_TRAP_XF || vector == X86_TRAP_SS ||
				  vector == X86_TRAP_NP || (vector == X86_TRAP_PF &&
				  (c->regs.error & BIT(2)) && !(c->regs.error & BIT(3)))))
			kind = FKI_SLICE_USER;
		else if (user && (vector == SPURIOUS_APIC_VECTOR ||
				  (vector >= FIRST_EXTERNAL_VECTOR && apic_in_service(vector))))
			extint = true;
		else if (c->user_mode)
			kind = FKI_SLICE_FAULT;
		else if (!c->user_mode && (c->regs.cs & 3))
			kind = FKI_SLICE_FAULT;
		else if (vector == FKI_HOSTCALL_VECTOR && !apic_in_service(vector))
			kind = FKI_SLICE_HOSTCALL;
		/* Linux sends EOI on the real APIC timer path. A software INT
		 * with the same vector is not an asynchronous timer event.
		 */
		else if (vector == LOCAL_TIMER_VECTOR && !apic_in_service(vector))
			kind = FKI_SLICE_FAULT;
		else if (vector >= FIRST_EXTERNAL_VECTOR &&
			 (vector == SPURIOUS_APIC_VECTOR || apic_in_service(vector)))
			extint = true;
		else if (c->user_abi && (vector == X86_TRAP_BP || vector == X86_TRAP_GP ||
			 vector == X86_TRAP_UD || (vector == X86_TRAP_PF &&
			 fki_cpu_fault_owner(c) == FKI_FAULT_FOREIGN)))
			kind = FKI_SLICE_KERNEL;
		else
			kind = FKI_SLICE_FAULT;
		/* A #PF on a Linux-reserved mapping is never the foreign kernel's. */
		WARN_ONCE(!user && fki_cpu_fault_owner(c) == FKI_FAULT_LINUX,
			  "fki: #PF at %lx (rip %llx) on a Linux transition mapping\n",
			  (unsigned long)c->foreign_cr2, c->regs.rip);
	} else if (reason != FKI_EXIT_ABANDONED) {
		kind = FKI_SLICE_FAULT;
	}
	/* Mode must agree with the frame the CPU saved. */
	if (reason == FKI_EXIT_EVENT && c->user_mode != ((c->regs.cs & 3) == 3))
		kind = FKI_SLICE_FAULT;
	if (c->user_window && !c->user_mode && reason == FKI_EXIT_EVENT &&
	    c->regs.rsp >= c->user_kstack_base &&
	    c->regs.rsp - c->user_kstack_base < MONTEREY_STACK_SIZE)
		c->user_window = false;
	if (tampered)
		kind = FKI_SLICE_FAULT;
	if (held & FKI_HELD_MCE) {
		fki_deliver_mce();
		/* Linux may have queued recovery work for current. This
		 * kthread has no guest-entry recovery/resume contract.
		 */
		kind = FKI_SLICE_FAULT;
	}
	if (held & FKI_HELD_NMI)
		x86_entry_from_kvm(EVENT_TYPE_NMI, NMI_VECTOR);
	if (extint)
		x86_entry_from_kvm(EVENT_TYPE_EXTINT, vector);
	return kind;
}
