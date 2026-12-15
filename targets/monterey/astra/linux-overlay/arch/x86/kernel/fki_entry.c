// SPDX-License-Identifier: GPL-2.0-only
/* Read-only validation of the Linux entry-area views of a private Linux mm. */
#include <linux/cpumask.h>
#include <linux/errno.h>
#include <linux/mm.h>

#include <asm/cpu_entry_area.h>
#include <asm/cpufeature.h>
#include <asm/fki_entry.h>
#include <asm/pgtable.h>
#include <asm/tlbflush.h>

enum entry_access {
	ENTRY_GUARD,
	ENTRY_RO,
	ENTRY_RW,
};

/*
 * The architecture helper expects the PGD *entry* for this address. Its
 * rw/nx outputs describe the ancestors; the last returned entry also matters.
 * Inspect only the fixed entry-area addresses below, on Linux-owned roots.
 */
static int entry_page(pgd_t *pgd, unsigned long addr, enum entry_access access,
		      pteval_t *identity)
{
	unsigned int level;
	bool nx, rw;
	pte_t *ptep = lookup_address_in_pgd_attr(pgd, addr, &level, &nx, &rw);
	pteval_t val = ptep ? pte_val(ptep_get(ptep)) : 0;

	if (access == ENTRY_GUARD)
		return val ? -EACCES : 0;
	if (!(val & _PAGE_PRESENT) || level != PG_LEVEL_4K)
		return -EFAULT;
	if ((val & _PAGE_USER) || !(nx || (val & _PAGE_NX)))
		return -EACCES;
	if ((rw && (val & _PAGE_RW)) != (access == ENTRY_RW))
		return -EACCES;
	/*
	 * Include the PFN, cache/encryption attributes, global bit and leaf
	 * protection. Linux and hardware can update A/D while we examine it.
	 */
	*identity = val & ~(_PAGE_ACCESSED | _PAGE_DIRTY);
	return 0;
}

static int entry_range(struct mm_struct *mm, unsigned long addr,
		       unsigned long size, enum entry_access access, bool pti)
{
	unsigned long end = addr + size;

	for (; addr < end; addr += PAGE_SIZE) {
		pgd_t *target = pgd_offset(mm, addr);
		pteval_t reference = 0, candidate = 0;
		int ret;

		ret = entry_page(pgd_offset_k(addr), addr, access, &reference);
		if (ret)
			return ret;
		ret = entry_page(target, addr, access, &candidate);
		if (ret || candidate != reference)
			return ret ?: -EXDEV;
#ifdef CONFIG_MITIGATION_PAGE_TABLE_ISOLATION
		if (pti) {
			ret = entry_page(kernel_to_user_pgdp(target), addr, access,
					 &candidate);
			if (ret || candidate != reference)
				return ret ?: -EXDEV;
		}
#endif
	}
	return 0;
}

/*
 * The reference ranges follow setup_cpu_entry_area(), the guarded exception
 * stacks and idt_map_in_cea(). They deliberately exclude unrelated debug
 * buffers. The Kaby Lake legacy-IDT contract needs no FRED or encrypted-guest
 * exception handler. This check never installs a new root, copies a host PGD
 * entry or grants XNU access to any part of the Linux entry area.
 */
int x86_fki_check_entry_area(struct mm_struct *mm, unsigned int cpu)
{
	struct cpu_entry_area *cea;
	bool pti = cpu_feature_enabled(X86_FEATURE_PTI);
	int ret;

	if (!mm || mm == &init_mm || !mm->pgd ||
	    cpu >= nr_cpu_ids || !cpu_possible(cpu))
		return -EINVAL;
	cea = get_cpu_entry_area(cpu);
	ret = entry_range(mm, CPU_ENTRY_AREA_RO_IDT, PAGE_SIZE, ENTRY_RO, pti);
	if (ret)
		return ret;

#define CHECK_MEMBER(member, access) do {					\
	ret = entry_range(mm, (unsigned long)&cea->member, sizeof(cea->member),	\
			  access, pti);						\
	if (ret)								\
		return ret;							\
} while (0)

	CHECK_MEMBER(gdt, ENTRY_RO);
	CHECK_MEMBER(entry_stack_page, ENTRY_RW);
	CHECK_MEMBER(tss, ENTRY_RO);
	CHECK_MEMBER(estacks.DF_stack_guard, ENTRY_GUARD);
	CHECK_MEMBER(estacks.DF_stack, ENTRY_RW);
	CHECK_MEMBER(estacks.NMI_stack_guard, ENTRY_GUARD);
	CHECK_MEMBER(estacks.NMI_stack, ENTRY_RW);
	CHECK_MEMBER(estacks.DB_stack_guard, ENTRY_GUARD);
	CHECK_MEMBER(estacks.DB_stack, ENTRY_RW);
	CHECK_MEMBER(estacks.MCE_stack_guard, ENTRY_GUARD);
	CHECK_MEMBER(estacks.MCE_stack, ENTRY_RW);
	CHECK_MEMBER(estacks.VC_stack_guard, ENTRY_GUARD);
	CHECK_MEMBER(estacks.IST_top_guard, ENTRY_GUARD);
#undef CHECK_MEMBER
	return 0;
}

/*
 * A borrowed Linux mm is usable by the owner worker only after switch_mm
 * has published it on this CPU. Use the architecture's software identity
 * and flush generation. The caller keeps interrupts off through its local
 * admission check. A remote invalidation may still follow this snapshot.
 * Nothing here publishes a foreign root or advances a TLB generation.
 */
bool x86_fki_linux_mm_current(struct mm_struct *mm)
{
	u16 asid, global;

	if (!irqs_disabled() || !mm || mm == &init_mm || current->mm != mm ||
	    current->active_mm != mm || this_cpu_read(cpu_tlbstate.loaded_mm) != mm ||
	    this_cpu_read(cpu_tlbstate_shared.is_lazy) ||
	    !cpumask_test_cpu(raw_smp_processor_id(), mm_cpumask(mm)))
		return false;

	asid = this_cpu_read(cpu_tlbstate.loaded_mm_asid);
	global = mm_global_asid(mm);
	if (mm_in_asid_transition(mm) || !x86_fki_loaded_root_matches(mm, asid))
		return false;
	if (global || is_global_asid(asid))
		return global && is_global_asid(asid) && asid == global;

	return this_cpu_read(cpu_tlbstate.ctxs[asid].ctx_id) == mm->context.ctx_id &&
	       this_cpu_read(cpu_tlbstate.ctxs[asid].tlb_gen) ==
			atomic64_read(&mm->context.tlb_gen);
}
