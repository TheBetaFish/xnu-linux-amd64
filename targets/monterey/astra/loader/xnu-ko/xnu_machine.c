// SPDX-License-Identifier: APSL-2.0
/* XNULINUX modification, 2026-12-12. Match a normal return to the original submission.
 * XNULINUX modification, 2026-12-12. Select the machine backend with its service owner.
 * XNULINUX modification, 2026-12-11. Retain the first guest terminal reason and serialize parameter publication and withdrawal.
 * xnu.ko, x86_64: the run. XNU's machine calls and the hosted machine state, on fki.ko's execution backend (Beringia's
 * host interface, fki-ko/x86_64/exec/include/beringia/host.h) and its exports only.
 *
 * In the ordinary backend two call families reach the one host entry (bh_hostcall_entry, written to both linux64_hook and beringia_hook):
 *  - the host services, linux64 ABI 9 (call numbers 210 and up; the x86 kernel makes only the services, 810 and up), handled by
 *    linux64_services.c unchanged; a linux64 call it does not serve is answered -ENOSYS;
 *  - the machine calls of the hosted machine glue (xnu-patches/monterey/hosted/, Beringia's XNU side on DP361), in
 *    Beringia's machine ABI (include/beringia/abi.h, MIT; call numbers below 64): console and panic text, halt,
 *    forwarded interrupts, the one-shot timer, idle, IPIs, CPU start, yield, wall clock and random bytes.
 * The numbers do not overlap, so one handler serves both. Beringia's device calls (block, input, net, GPU, channel,
 * fs) are not served: XNU on Linux has its own services for those (-BERINGIA_ENOSYS).
 *
 * Source: Beringia 39980d4b loader/hostcalls.c (ldr_hostcall_body, ldr_forward, ldr_timer_fire, console_line),
 * loader/boot.c (build_page_tables' host PDPT entries, fill_shared) and loader/main.c (shutdown, state), APSL-2.0,
 * without their bring-up and debug knobs, statistics, device events, framebuffer and disk. Changed: the Linux steps
 * Beringia's loader does inline are fki.ko's exports (fki_x86_exec_api.h); one hosted CPU (UP) until SMP is taken up;
 * file I/O of the services runs in a sleepable section, as Beringia's block I/O does.
 *
 * Owner authorization of 2026-12-10: implemented in the candidate only; not loaded, not activated, not qualified.
 */
#include <linux/module.h>
/* XNULINUX modification, 2026-12-12. Limit the Fusion consumer to its FKI contract. */
#include "xnu_fki.h"
#include "../fki-ko/x86_64/fki_x86_exec_api.h"
#include <beringia/host.h>
#include <beringia/abi.h>
#include "xrt.h"
#include "linux64_services.h"
#include "xnu_boot.h"
#include "xnu_machine.h"
#include "../xnu-patches/monterey/include/xnufusion_root_owner.h"

#define LDR_NMI_VECTOR	2
#define PTE_P		1ULL
#define CPUS		1		/* UP: the first hosted PID 1; SMP (BERINGIA_CALL_CPU_START) comes later */

_Static_assert(sizeof(struct beringia_shared) == XNU_PAYLOAD_SHARED_SIZE, "beringia_shared layout");

static int linux_cpu = -1;
module_param(linux_cpu, int, 0444);
MODULE_PARM_DESC(linux_cpu, "The Linux CPU XNU's CPU 0 runs on, one of its own (-1: the highest online CPU)");

enum xm_run_state { XM_STOPPED, XM_RUNNING, XM_DRAINING, XM_SUBMITTED };
enum xm_terminal_reason { XM_NONE, XM_HALT, XM_REBOOT, XM_PANIC, XM_UNKNOWN };

static struct {
	struct beringia_shared *shared;		/* XNU's beringia_shared, through the host's mapping of XNU's RAM */
	const struct linux64_mem *mem;		/* XNU's RAM, ascending */
	unsigned int nmem;
	int linux_cpu;
	enum xm_run_state run_state;		/* Single lifecycle writer. Parameter readers use the module parameter lock. */
	int halted;				/* First guest terminal reason, XM_NONE while running. */
	unsigned long forwarded, timers;
} m;

#if !defined(CONFIG_X86_FKI_INTERVAL) && !defined(XNULINUX_HOSTED_V2)
/* The host's address of XNU physical [pa, pa + len), when it lies in one of XNU's RAM ranges, else 0. */
static void *xm_phys(u64_t pa, u64_t len)
{
	for (unsigned int i = 0; i < m.nmem; i++) {
		const struct linux64_mem *r = &m.mem[i];

		if (pa >= r->pa && len <= r->size && pa - r->pa <= r->size - len)
			return (char *)r->va + (pa - r->pa);
	}
	return 0;
}

/* ---- the hosted machine state, before XNU runs (Beringia loader/boot.c) ---- */

int xnu_machine_prepare(const struct xnu_machine_image *x, const struct linux64_mem *mem, unsigned int nmem)
{
	static bh_u64 linux_pdpt[512];
	unsigned char used[512];
	struct beringia_shared *s;
	bh_u64 hook;
	u64_t top = 0;
	int dbl = 0, ceil_idx = 444;	/* Linux's EFI runtime region starts at PDPT 444 (0xffffffef00000000) */

	int cpu;

	s = x->shared;
	cpu = fki_exec_linux_cpu(linux_cpu);
	if (cpu < 0) {
		bh_logf("xnu: linux_cpu=%d is not an online CPU", linux_cpu);
		return -22;
	}
	/* the host's kernel image, modules and fixmap in XNU's bootstrap tables: the world switch and the host entry */
	bh_linux_pdpt(linux_pdpt);
	hook = bh_hostcall_entry();
	if (!xnufusion_legacy_root_slots(BERINGIA_ABI_VERSION, hook, linux_pdpt[510], linux_pdpt[511]))
		return -22;
	bh_pml4_used(used);
	/* XNU's physmap goes to slot 509 (KERNEL_KEXTS_INDEX - 1), outside Linux's randomized range 273..507 */
	if (used[509]) {
		bh_log("xnu: PML4 slot 509 is in use by Linux");
		return -16;
	}
	for (int i = 507; i >= 256 && !dbl; i--)
		if (!used[i])
			dbl = i;
	if (!dbl) {
		bh_log("xnu: no free PML4 slot for the XNU double map");
		return -16;
	}
	x->kernel_pdpt[510] = linux_pdpt[510];
	x->kernel_pdpt[511] = linux_pdpt[511];
	for (int i = 4; i < 510; i++)
		if (linux_pdpt[i] & PTE_P) {
			ceil_idx = i < ceil_idx ? i : ceil_idx;
			break;
		}
	for (unsigned int i = 0; i < nmem; i++)
		if (mem[i].pa + mem[i].size > top)
			top = mem[i].pa + mem[i].size;
	for (unsigned long i = 0; i < sizeof(*s); i++)
		((volatile char *)s)[i] = 0;
	s->abi_version = BERINGIA_ABI_VERSION;
	s->ncpus = CPUS;
	s->tsc_hz = bh_tsc_hz();
	s->linux_pdpt_510 = linux_pdpt[510];
	s->linux_pdpt_511 = linux_pdpt[511];
	s->physmap_pml4 = 509;
	s->dblmap_pml4 = dbl;
	s->kva_ceiling = 0xffffff8000000000ULL + ((u64_t)ceil_idx << 30);
	s->phys_top = top;
	for (int i = 0; i < BERINGIA_MAX_CPUS; i++)
		s->cpu[i].apic_id = i;
	/* one host entry for both call families */
	*x->beringia_hook = hook;
	*x->linux64_hook = hook;
	m.mem = mem;
	m.nmem = nmem;
	m.linux_cpu = cpu;
	m.shared = s;
	bh_logf("xnu: hosted on Linux CPU %d; physmap slot 509, double-map slot %d, kernel VA below %#llx, RAM top %#llx, TSC %llu Hz",
		m.linux_cpu, dbl, s->kva_ceiling, top, s->tsc_hz);
	return 0;
}

/* ---- the host calls ---- */

static void xm_timer_fire(int cpu)
{
	/*
	 * Nothing is armed any more: XNU's lazy timer (hosted 0064) sends a deadline only when it is earlier than the
	 * armed one or none is armed. Cleared before the pending bit, so an XNU that sees the bit sees nothing armed.
	 */
	__atomic_store_n(&m.shared->cpu[cpu].timer_deadline, 0, __ATOMIC_SEQ_CST);
	__atomic_fetch_or(&m.shared->cpu[cpu].pending, BERINGIA_PENDING_TIMER, __ATOMIC_SEQ_CST);
}

/* per hosted CPU: only that CPU's thread runs its host calls */
static char console_line[CPUS][sizeof(((struct beringia_cpu_shared *)0)->console) + 1];

static void xm_console(int cpu, unsigned long len, const char *what)
{
	char *b = console_line[cpu];

	if (len > sizeof(console_line[0]) - 1)
		len = sizeof(console_line[0]) - 1;
	x_memcpy(b, (const char *)m.shared->cpu[cpu].console, len);
	b[len] = 0;
	bh_logf("%s%d: %s", what, cpu, b);
}

/* A hardware vector or an NMI XNU took (Beringia ldr_forward): the host's NMIs claimed first, the rest to Linux. */
static long xm_forward(int cpu, unsigned long vec, unsigned long where)
{
	if (vec == LDR_NMI_VECTOR && bh_cpu_claim_recall_nmi(cpu)) {
		bh_logf("xnu: cpu %d recalled by the host's NMI (it was at %s %#lx)", cpu, (where & 1) ? "user" : "kernel",
			where & ~1UL);
		return BH_ABORT;
	}
	if (vec == LDR_NMI_VECTOR && bh_cpu_claim_diag_nmi(cpu))
		return bh_stop_requested(cpu) ? BH_ABORT : 0;
	if (++m.forwarded <= 5 || m.forwarded % 10000 == 0)
		bh_logf("xnu: forwarded %lu interrupts (vector %lu)", m.forwarded, vec);
	return fki_exec_forward(cpu, vec);	/* Linux has its interrupt, also after the halt */
}

/* Keep the first terminal report until the owner starts a new run. */
static void xm_record_end(enum xm_terminal_reason reason)
{
	int expected = XM_NONE;

	__atomic_compare_exchange_n(&m.halted, &expected, reason, 0, __ATOMIC_SEQ_CST, __ATOMIC_SEQ_CST);
}

static long xm_machine(int cpu, unsigned long nr, unsigned long a1, unsigned long a2)
{
	switch (nr) {
	case BERINGIA_CALL_CONSOLE:
		if (a1 == (unsigned long)cpu)
			xm_console(cpu, a2, "xnu");
		return 0;
	case BERINGIA_CALL_PANIC:
		if (a1 == (unsigned long)cpu)
			xm_console(cpu, a2, "XNU PANIC on cpu ");
		xm_record_end(XM_PANIC);
		return BH_ABORT;
	case BERINGIA_CALL_HALT:
		xm_record_end(a1 == 0 ? XM_HALT : a1 == 1 ? XM_REBOOT : XM_UNKNOWN);
		bh_logf("xnu: halt (%lu): the run ended itself", a1);
		return BH_ABORT;
	case BERINGIA_CALL_MARK:
		bh_logf("xnu: mark %lu %#lx", a1, a2);
		return 0;
	case BERINGIA_CALL_SET_TIMER:
		if (++m.timers <= 5)
			bh_logf("xnu: set_timer %lu (deadline %#lx)", m.timers, a1);
		m.shared->cpu[cpu].timer_deadline = a1;
		bh_timer_set(cpu, a1, xm_timer_fire);
		return 0;
	case BERINGIA_CALL_IDLE:
		bh_idle(cpu, a1, &m.shared->cpu[cpu].pending);
		return bh_stop_requested(cpu) ? BH_ABORT : 0;
	case BERINGIA_CALL_IPI:
		if (a1 < CPUS)
			bh_kick((int)a1);
		return 0;
	case BERINGIA_CALL_CPU_START:
		return -22;	/* UP: CPU 0 runs; SMP is not taken up yet (BeringiaPlatform registers ncpus = 1) */
	case BERINGIA_CALL_YIELD:
		bh_yield();
		return bh_stop_requested(cpu) ? BH_ABORT : 0;
	case BERINGIA_CALL_WALLCLOCK: {
		fki_u64 t[2];
		void *dst = xm_phys(a1, sizeof(t));

		if (!dst)
			return -14;
		fki_realtime(&t[0], &t[1]);
		x_memcpy(dst, t, sizeof(t));
		return 0;
	}
	case BERINGIA_CALL_RANDOM: {
		void *p = xm_phys(a1, a2);

		if (!p || a2 > 4096)
			return -14;
		fki_random(p, a2);
		return 0;
	}
	default:
		return -BERINGIA_ENOSYS;
	}
}

/* The host-call handler: in Linux, on the CPU's thread, interrupts and preemption off (host.h). */
static long xnu_hostcall(int cpu, unsigned long nr, unsigned long a1, unsigned long a2)
{
	long ret = 0;

	if (nr == BERINGIA_CALL_FORWARD_IRQ)
		return xm_forward(cpu, a1, a2);
	if (cpu >= CPUS || __atomic_load_n(&m.halted, __ATOMIC_SEQ_CST))
		return BH_ABORT;	/* the run is over: every CPU that still calls in ends */
	/* the host is ending the run: every host call ends it on this CPU; a panic's message still reaches the log */
	if (bh_stop_requested(cpu) && nr != BERINGIA_CALL_PANIC)
		return BH_ABORT;
	if (nr < 64)
		return xm_machine(cpu, nr, a1, a2);
	/* Teardown cancels this service scope before bh_cpu_stop_all asks for recall. */
	if (linux64_services_stopping())
		return BH_ABORT;
	/* the host services (linux64 ABI 9): their file I/O may sleep */
	fki_exec_sleepable_enter();
	if (!linux64_services_call(nr, a1, a2, &ret)) {
		bh_logf("xnu: call %lu is not served", nr);
		ret = -BERINGIA_ENOSYS;
	}
	fki_exec_sleepable_leave();
	return linux64_services_stopping() ? BH_ABORT : ret;
}

#else /* CONFIG_X86_FKI_INTERVAL */
/* 2026-12-11. first is the loader slot, never a saved RAM alias. The
 * provider serializes admission and detach on that original slot. */
static struct fki_region *first_slot;
static u64_t submitted_grant;

static int xm_slot_attached(const struct fki_region *first)
{
	return first->handle || first->va || first->pa || first->size;
}

/* Parameter mutex held again, after the synchronous v2 call returned.
 * The provider serializes stop and final detach. A stop that lost that race
 * can still have changed XM_SUBMITTED to XM_DRAINING before we relocked.
 * Preserve every provider error, including cancellation and drain failure.
 * Zero also requires the original grant and a consumed slot. Detach
 * alone also occurs on failure and does not authorize the next allocation.
 */
static int xm_first_result(const struct fki_region *first, u64_t grant, unsigned int entry_kind, int rc)
{
	if (rc < 0)
		return rc;
	if (entry_kind != FKI_FIRST_DIRECT_V1 || rc > 0)
		return -EPROTO;
	if (submitted_grant != grant ||
	    !((m.run_state == XM_SUBMITTED && first_slot == first) ||
	      (m.run_state == XM_DRAINING && !first_slot)))
		return -ESTALE;
	/* Never inspect a live slot before v2 returns and stop is excluded. */
	return xm_slot_attached(first) ? -EPROTO : 0;
}

int xnu_machine_first_start(struct fki_region *first, const struct fki_first_start *start, unsigned int entry_kind)
{
	u64_t grant;
	int cpu, rc;

	if (m.run_state != XM_STOPPED || first_slot)
		return -EBUSY;
	if (entry_kind != FKI_FIRST_STAGE_ONLY && entry_kind != FKI_FIRST_DIRECT_V1)
		return -EINVAL;
	cpu = fki_exec_linux_cpu(linux_cpu);
	if (cpu < 0)
		return -ENODEV;
	if (!start || !first || !start->grant_id ||
	    start->grant_id != (unsigned long)first->handle)
		return -EINVAL;

	/* module_init explicitly takes this mutex. For a later state store,
	 * Linux param_attr_store holds it across the callback. Only immutable
	 * arguments and the grant slot are used outside it. A competing start
	 * cannot enter until the original caller has finished all cleanup. */
	grant = start->grant_id;
	first_slot = first;
	submitted_grant = grant;
	m.run_state = XM_SUBMITTED;
	kernel_param_unlock(THIS_MODULE);
	rc = fki_exec_first_start_v2(cpu, first, start, entry_kind);
	kernel_param_lock(THIS_MODULE);
	rc = xm_first_result(first, grant, entry_kind, rc);
	first_slot = NULL;
	m.run_state = XM_STOPPED;
	return rc;
}
#endif

#if !defined(CONFIG_X86_FKI_INTERVAL) && !defined(XNULINUX_HOSTED_V2)
int xnu_machine_start(const struct xnu_boot_entry *e)
{
	struct bh_world_start st;
	int err;

	st = (struct bh_world_start){
		/* CPU 0 enters vstart(boot_args) as pstart would: on low_eintstack, interrupts off */
		.cr3 = e->cr3, .rip = e->rip, .rsp = e->rsp & ~15ULL, .rdi = e->rdi, .rsi = 0,
	};

	if (m.run_state != XM_STOPPED)
		return -16;
	__atomic_store_n(&m.halted, XM_NONE, __ATOMIC_SEQ_CST);
	bh_logf("xnu: entering vstart at %#llx (stack %#llx, CR3 %#llx) on Linux CPU %d", st.rip, st.rsp, st.cr3,
		m.linux_cpu);
	err = bh_cpu_start(0, m.linux_cpu, &st, xnu_hostcall);
	if (!err) {
		kernel_param_lock(THIS_MODULE);
		m.run_state = XM_RUNNING;
		kernel_param_unlock(THIS_MODULE);
	}
	return err;
}

/* Before XNU's RAM goes back to Linux: every hosted CPU stopped and its thread joined (host.h). */
void xnu_machine_stop(void)
{
	/* sysfs parameter handlers run under this same lock. Finish an
	 * admitted shutdown write, then refuse new writes before joining.
	 * The runner and its timer still own m.shared until the join ends. */
	kernel_param_lock(THIS_MODULE);
	if (m.run_state != XM_STOPPED) {
		m.run_state = XM_DRAINING;
		kernel_param_unlock(THIS_MODULE);
		bh_cpu_stop_all();
		kernel_param_lock(THIS_MODULE);
		m.run_state = XM_STOPPED;
		bh_logf("xnu: stopped (%s)", __atomic_load_n(&m.halted, __ATOMIC_SEQ_CST) ? "XNU had ended the run" :
			"ended by the host");
	}
	m.shared = 0;
	m.mem = 0;
	m.nmem = 0;
	kernel_param_unlock(THIS_MODULE);
}

#endif

/*
 * An orderly end of the run (Beringia loader/main.c shutdown): `echo 1` asks XNU to shut down (launchd gets SIGTERM,
 * as from a power key), `echo escalate` runs the BSD shutdown in the kernel. Either way XNU reaches halt_all_cpus,
 * which ends the run (BERINGIA_CALL_HALT); unloading xnu.ko afterwards stops and frees.
 */
static int shutdown_value(const char *val, const char *word)
{
	unsigned long len = x_strlen(word);

	return val && !x_strncmp(val, word, len) &&
	       (!val[len] || !x_strcmp(val + len, "\n"));
}

#if !defined(CONFIG_X86_FKI_INTERVAL) && !defined(XNULINUX_HOSTED_V2)
static int shutdown_set(const char *val, const struct kernel_param *kp)
{
	unsigned int bit;

	if (m.run_state != XM_RUNNING || !m.shared)
		return -19;
	if (m.shared->kernel_abi < 4)	/* STOP and ESTOP came with Beringia ABI 4 */
		return -22;
	if (shutdown_value(val, "1"))
		bit = BERINGIA_PENDING_STOP;
	else if (shutdown_value(val, "2") || shutdown_value(val, "esc") || shutdown_value(val, "escalate"))
		bit = BERINGIA_PENDING_ESTOP;
	else
		return -22;
	bh_logf("xnu: shutdown requested (%s)", bit == BERINGIA_PENDING_ESTOP ? "escalate" : "stop");
	for (int i = 0; i < CPUS; i++) {
		__atomic_fetch_or(&m.shared->cpu[i].pending, bit, __ATOMIC_SEQ_CST);
		bh_kick(i);
	}
	return 0;
}

static const struct kernel_param_ops shutdown_ops = { .set = shutdown_set };
module_param_cb(shutdown, &shutdown_ops, NULL, 0200);
MODULE_PARM_DESC(shutdown, "1: orderly shutdown; escalate (esc, 2): the kernel's own shutdown path");

#else /* CONFIG_X86_FKI_INTERVAL */
static void grant_text(char *text)
{
	for (int i = 0; i < 16; i++)
		text[i] = "0123456789abcdef"[(submitted_grant >> (60 - 4 * i)) & 15];
	text[16] = 0;
}

/* State is loader ownership, never a claim that a guest instruction ran.
 * Stop acknowledges the request. A successful new loan is the allocator's
 * drain receipt. Retained busy or failed returns veto it in fki_contig_alloc. */
static int state_set(const char *val, const struct kernel_param *kp)
{
	char id[17];
	struct fki_region *slot;

	/* Never execute a module parameter supplied during argument parsing. */
	if (!val || (READ_ONCE(THIS_MODULE->state) != MODULE_STATE_LIVE &&
	    m.run_state != XM_SUBMITTED && m.run_state != XM_DRAINING))
		return -EBUSY;
	if (shutdown_value(val, "start")) {
		if (m.run_state != XM_STOPPED || first_slot)
			return -EBUSY;
		return xnu_loader_run();
	}
	if (x_strncmp(val, "stop ", 5))
		return -EINVAL;
	grant_text(id);
	if (!submitted_grant || !shutdown_value(val + 5, id))
		return -ESTALE;
	if (m.run_state == XM_STOPPED || m.run_state == XM_DRAINING)
		return 0;
	if (m.run_state != XM_SUBMITTED || !first_slot)
		return -ESTALE;
	m.run_state = XM_DRAINING;
	slot = first_slot;
	first_slot = NULL;
	/* The grant above is immutable until the submitter relocks. No new
	 * allocation can reuse this slot in between. Only the provider may
	 * inspect or clear its fields while v2 is running. Under staged_lock
	 * free checks the original slot and handle, and tolerates a late stop
	 * after final detach. This write only acknowledges the stop request. */
	fki_contig_free(slot);
	/* free waits non-killably for a live submission and detaches under
	 * staged_lock. Only now can we inspect this slot. The parameter
	 * mutex prevents reuse until the submitter finishes cleanup. */
	if (xm_slot_attached(slot)) {
		first_slot = slot;
		m.run_state = XM_SUBMITTED;
		return -EBUSY;
	}
	return 0;
}
#endif

static int state_get(char *buf, const struct kernel_param *kp)
{
#if defined(CONFIG_X86_FKI_INTERVAL) || defined(XNULINUX_HOSTED_V2)
	if (m.run_state == XM_SUBMITTED || m.run_state == XM_DRAINING) {
		const char *name = m.run_state == XM_SUBMITTED ? "submitted " : "draining ";
		unsigned long length = x_strlen(name);

		x_memcpy(buf, name, length);
		grant_text(buf + length);
		buf[length + 16] = '\n';
		buf[length + 17] = 0;
		return (int)(length + 17);
	}
#endif
	const char *s = m.run_state == XM_STOPPED ? "stopped\n" : __atomic_load_n(&m.halted, __ATOMIC_SEQ_CST) ? "halted\n" :
			"running\n";
	unsigned long n = x_strlen(s);

	x_memcpy(buf, s, n + 1);
	return (int)n;
}

#if defined(CONFIG_X86_FKI_INTERVAL) || defined(XNULINUX_HOSTED_V2)
static const struct kernel_param_ops state_ops = { .get = state_get, .set = state_set };
module_param_cb(state, &state_ops, NULL, 0600);
MODULE_PARM_DESC(state, "Loader state. Write start for synchronous submission, stop <16 hex grant digits> to revoke");
#else
static const struct kernel_param_ops state_ops = { .get = state_get };
module_param_cb(state, &state_ops, NULL, 0444);
MODULE_PARM_DESC(state, "running, halted once XNU ended the run itself, or stopped");
#endif

/* Consumers can distinguish a guest request from a panic or a host-side stop.
 * Read before unloading; the reason alone does not establish completed I/O. */
static int terminal_reason_get(char *buf, const struct kernel_param *kp)
{
	static const char *const names[] = {
		[XM_NONE] = "none\n", [XM_HALT] = "halt\n", [XM_REBOOT] = "reboot\n",
		[XM_PANIC] = "panic\n", [XM_UNKNOWN] = "unknown\n",
	};
	const char *s = names[__atomic_load_n(&m.halted, __ATOMIC_SEQ_CST)];
	unsigned long n = x_strlen(s);

	x_memcpy(buf, s, n + 1);
	return (int)n;
}

static const struct kernel_param_ops terminal_reason_ops = { .get = terminal_reason_get };
module_param_cb(terminal_reason, &terminal_reason_ops, NULL, 0444);
MODULE_PARM_DESC(terminal_reason, "First guest terminal report: none, halt, reboot, panic or unknown");
