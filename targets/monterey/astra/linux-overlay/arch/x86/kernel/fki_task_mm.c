// SPDX-License-Identifier: GPL-2.0-only
/* Linux's side of the address-space handoff for a dedicated kthread. */
#include <linux/errno.h>
#include <linux/kthread.h>
#include <linux/mm.h>
#include <linux/mmu_context.h>
#include <linux/preempt.h>
#include <linux/sched.h>
#include <asm/fki_entry.h>
#include <asm/fki_task_mm.h>

/* This root has a Linux kernel half and must never execute XNU. */
int fki_task_mm_open(struct fki_task_mm *task, unsigned int cpu,
		     struct xnufusion_mm_binding *binding, u64 map_generation)
{
	struct mm_struct *root;
	int rc;

	if (!task || !binding || !map_generation)
		return -EINVAL;
	if (!in_task() || !(current->flags & PF_KTHREAD) || !preemptible())
		return -EPERM;
	if (current->mm || task->root || task->epoch)
		return -EBUSY;
	rc = fki_interval_reserve(&task->interval, cpu, &task->epoch);
	if (rc)
		return rc;
	rc = xnufusion_mm_acquire(binding, map_generation, &task->lease);
	if (rc)
		goto release_interval;
	rc = xnufusion_mm_bind_interval(&task->lease, &task->interval, task->epoch);
	if (rc)
		goto release_lease;
	root = xnufusion_mm_task_root(&task->lease);
	if (!root) {
		rc = -ESTALE;
		goto release_lease;
	}
	migrate_disable();
	if (cpu != smp_processor_id())
		rc = -EXDEV;
	else
		rc = x86_fki_check_entry_area(root, cpu);
	if (!rc) {
		kthread_use_mm(root);
		task->root = root;
	}
	migrate_enable();
	if (!rc)
		return 0;
release_lease:
	if (WARN_ON_ONCE(xnufusion_mm_release(&task->lease)))
		return -EBUSY;
release_interval:
	if (WARN_ON_ONCE(fki_interval_release(&task->interval, task->epoch)))
		return -EBUSY;
	task->epoch = 0;
	return rc;
}

int fki_task_mm_close(struct fki_task_mm *task)
{
	int rc;

	if (!task || !task->epoch)
		return -EINVAL;
	if (!in_task() || !(current->flags & PF_KTHREAD) || !preemptible())
		return -EPERM;
	rc = fki_interval_drain_host(&task->interval, task->epoch);
	if (rc)
		return rc;
	if (task->root) {
		if (current->mm != task->root)
			return -EPERM;
		/* unuse leaves a lazy active_mm. Evict locally via arch/x86
		 * before releasing the loan. Linux owns remote invalidation.
		 */
		migrate_disable();
		kthread_unuse_mm(task->root);
		preempt_disable();
		leave_mm();
		preempt_enable();
		migrate_enable();
		task->root = NULL;
	}
	if (task->lease.binding) {
		rc = xnufusion_mm_release(&task->lease);
		if (rc)
			return rc;
	}
	rc = fki_interval_release(&task->interval, task->epoch);
	if (!rc)
		task->epoch = 0;
	return rc;
}
