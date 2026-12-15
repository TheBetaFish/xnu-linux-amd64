/*
 * Copyright (c) 2026 Beringia contributors. All rights reserved.
 *
 * @APPLE_OSREFERENCE_LICENSE_HEADER_START@
 *
 * This file contains Original Code and/or Modifications of Original Code
 * as defined in and that are subject to the Apple Public Source License
 * Version 2.0 (the 'License'). You may not use this file except in
 * compliance with the License. The rights granted to you under the License
 * may not be used to create, or enable the creation or redistribution of,
 * unlawful or unlicensed copies of an Apple operating system, or to
 * circumvent, violate, or enable the circumvention or violation of, any
 * terms of an Apple operating system software license agreement.
 *
 * Please obtain a copy of the License at
 * http://www.opensource.apple.com/apsl/ and read it before using this file.
 *
 * The Original Code and all software distributed under the License are
 * distributed on an 'AS IS' basis, WITHOUT WARRANTY OF ANY KIND, EITHER
 * EXPRESS OR IMPLIED, AND APPLE HEREBY DISCLAIMS ALL SUCH WARRANTIES,
 * INCLUDING WITHOUT LIMITATION, ANY WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE, QUIET ENJOYMENT OR NON-INFRINGEMENT.
 * Please see the License for the specific language governing rights and
 * limitations under the License.
 *
 * @APPLE_OSREFERENCE_LICENSE_HEADER_END@
 */
/*
 * BERINGIA: host calls and the hosted console (see beringia_hosted.h and the Beringia ABI, beringia/abi.h).
 */
#include <beringia_hosted.h>
#include <string.h>
#include <kern/thread.h>
#include <kern/queue.h>
#include <kern/misc_protos.h>
#include <kern/task.h>
#include <i386/thread.h>
#include <i386/mp.h>
#include <i386/pmap.h>
#include <i386/pmap_internal.h>
#include <i386/machine_routines.h>
#include <kern/thread_call.h>
#include <sys/reboot.h>
#include <pexpert/pexpert.h>
#include <i386/proc_reg.h>
#include <i386/tsc.h>
#include <i386/mp_desc.h>
#include <i386/trap.h>

/* XNULINUX: 8020 has no task_best_name(); the process name as osfmk/kern/exception.c takes it. */
extern char *proc_name_address(void *p);
static const char *
beringia_task_name(task_t task)
{
	void *bsd = task != TASK_NULL ? get_bsdtask_info(task) : NULL;

	return bsd ? proc_name_address(bsd) : "?";
}
/* BSD-private, declared here as osfmk/kern/task.c and bsd_kern.c do: bsd/sys/proc_internal.h cannot be included
 * from osfmk, its sys/types.h conflicts with the kernel's. */
extern void *XNU_PTRAUTH_SIGNED_PTR("initproc") initproc;
extern void psignal(void *p, int sig);
#ifndef BSD_KERNEL_PRIVATE
/* The Monterey reboot declaration is BSD-private; this Mach unit uses the same internal signature. */
extern int reboot_kernel(int, char *);
#endif
#define BERINGIA_SIGTERM        15      /* bsd/sys/signal.h's SIGTERM (that header cannot be included from osfmk) */

/* Set by the loader before vstart runs; 0 means not hosted. */
uint64_t beringia_hook = 0;
/* Filled by the loader (boot facts) and the host (per-CPU pending words). */
struct beringia_shared beringia_shared __attribute__((aligned(4096)));

static unsigned int beringia_console_pos[BERINGIA_MAX_CPUS];

/*
 * BERINGIA: host-call round trips as this kernel sees them (boot-arg beringia_hcstats=1; off by default). Each call's
 * TSC cycles from before the call into the host to after its return go into a per-CPU histogram of its kind, in
 * quarter octaves (each bucket is 19% wider than the one before), and every 30 s a thread call prints one line per
 * kind for the interval: calls, mean, median, p90 and p99 in nanoseconds. The round trip is the world switch out and
 * back plus the host's handling; beringia_xnu.ko's hc_timing gives the handling alone, so the difference is the
 * switch (tools/perf/hcstats.py puts the two side by side). The counters are per CPU and unlocked; the report reads
 * and clears them while other CPUs count, so an interval can gain or lose a call.
 */
#define BERINGIA_HCS_CPUS       16
#define BERINGIA_HCS_BUCKETS    100     /* 4 per octave: up to 2^25 cycles, about 10 ms; longer calls share the last */
enum { HCS_TIMER, HCS_IPI, HCS_IRQ, HCS_IDLE, HCS_CONSOLE, HCS_GPU, HCS_CHAN, HCS_YIELD, HCS_OTHER, HCS_KINDS };
static const char *const beringia_hcs_names[HCS_KINDS] = {
	"timer", "ipi", "irq", "idle", "console", "gpu_kick", "chan", "yield", "other",
};
static uint32_t beringia_hcs_hist[BERINGIA_HCS_CPUS][HCS_KINDS][BERINGIA_HCS_BUCKETS];
static uint64_t beringia_hcs_sum[BERINGIA_HCS_CPUS][HCS_KINDS];
static int beringia_hcs_on;
int beringia_lazy_timer;
static thread_call_t beringia_hcs_call;
static unsigned int beringia_hcs_interval;

static unsigned int
beringia_hcs_kind(unsigned long nr)
{
	switch (nr) {
	case BERINGIA_CALL_SET_TIMER: return HCS_TIMER;
	case BERINGIA_CALL_IPI: return HCS_IPI;
	case BERINGIA_CALL_FORWARD_IRQ: return HCS_IRQ;
	case BERINGIA_CALL_IDLE: return HCS_IDLE;
	case BERINGIA_CALL_CONSOLE: return HCS_CONSOLE;
	case BERINGIA_CALL_GPU_KICK: return HCS_GPU;
	case BERINGIA_CALL_CHAN_WRITE: case BERINGIA_CALL_CHAN_READ: return HCS_CHAN;
	case BERINGIA_CALL_YIELD: return HCS_YIELD;
	default: return HCS_OTHER;
	}
}

static unsigned int
beringia_hcs_bucket(uint64_t c)
{
	unsigned int e, b;

	if (c < 8) {
		return (unsigned int)c;         /* below 8 cycles: exact (never happens for a real round trip) */
	}
	e = 63 - __builtin_clzll(c);            /* 2^e <= c < 2^(e+1), e >= 3 */
	b = 4 * e + (unsigned int)((c >> (e - 2)) & 3);
	return b < BERINGIA_HCS_BUCKETS ? b : BERINGIA_HCS_BUCKETS - 1;
}

/* The smallest cycle count in bucket b. */
static uint64_t
beringia_hcs_floor(unsigned int b)
{
	return b < 8 ? b : (uint64_t)(4 + (b & 3)) << (b / 4 - 2);
}

static inline long
beringia_call_raw(unsigned long nr, unsigned long a1, unsigned long a2)
{
	long r;

	/* SysV call: the host preserves rbx, rbp, r12-r15, the FPU state and the interrupt flag */
	__asm__ volatile ("call *%[hook]"
            : "=a"(r), "+D"(nr), "+S"(a1), "+d"(a2)
            : [hook] "r"(beringia_hook)
            : "rcx", "r8", "r9", "r10", "r11", "memory", "cc");
	return r;
}

long
beringia_call(unsigned long nr, unsigned long a1, unsigned long a2)
{
	uint64_t t0, dt;
	unsigned int cpu, k;
	long r;

	/* let the loader see which header this kernel was built with before it uses beringia_shared fields */
	if (beringia_shared.kernel_abi != BERINGIA_ABI_VERSION) {
		beringia_shared.kernel_abi = BERINGIA_ABI_VERSION;
	}
	if (!beringia_hcs_on) {
		return beringia_call_raw(nr, a1, a2);
	}
	t0 = rdtsc64();
	r = beringia_call_raw(nr, a1, a2);
	dt = rdtsc64() - t0;
	cpu = beringia_cpu();
	if (cpu < BERINGIA_HCS_CPUS) {
		k = beringia_hcs_kind(nr);
		beringia_hcs_hist[cpu][k][beringia_hcs_bucket(dt)]++;
		beringia_hcs_sum[cpu][k] += dt;
	}
	return r;
}

/*
 * A hosted CPU's every NMI, from idt64_nmi's hosted path: on the CPU's NMI stack (IST2), with the kernel's GS and page
 * tables and interrupts off, and nothing else of XNU's to rely on: the CPU may be before its first thread, or in an
 * entry or exit trampoline. The NMI is the host's (its recall, or a diagnostic one) or Linux's own, never XNU's (the
 * hosted LAPIC is a RAM page) and never a kick (the host marks work pending with an ordinary interrupt). So it is only
 * forwarded, which tells the host where the CPU was (bit 0 of where: user mode). The pending timer and IPI work is
 * left to the next interrupt: inside the NMI it would run on a CPU that may hold, with interrupts off, the locks it
 * takes (the timer queue's, timer_call.c; this CPU's call queue, mp.c).
 */
void
beringia_nmi(uint64_t where)
{
	_Static_assert(FSTK_SZ == 2048, "idt64.s: HOSTED_NMI_STACK is FSTK_SZ");
	(void)beringia_call(BERINGIA_CALL_FORWARD_IRQ, T_NMI, where);
}

static uint64_t
beringia_hcs_ns(uint64_t cycles)
{
	return tscFreq ? cycles * 1000 / (tscFreq / 1000000) : 0;
}

/* Every 30 s: one line per kind that was called, for the interval, then the counters start again. */
static void
beringia_hcs_report(__unused thread_call_param_t p0, __unused thread_call_param_t p1)
{
	static uint32_t hist[BERINGIA_HCS_BUCKETS];
	unsigned int k, cpu, b, ix = ++beringia_hcs_interval;
	uint64_t deadline;

	for (k = 0; k < HCS_KINDS; k++) {
		uint64_t n = 0, sum = 0, seen = 0, p50 = 0, p90 = 0, p99 = 0;

		bzero(hist, sizeof(hist));
		for (cpu = 0; cpu < BERINGIA_HCS_CPUS; cpu++) {
			for (b = 0; b < BERINGIA_HCS_BUCKETS; b++) {
				uint32_t c = beringia_hcs_hist[cpu][k][b];

				if (c) {
					hist[b] += c;
					beringia_hcs_hist[cpu][k][b] = 0;
				}
			}
			sum += beringia_hcs_sum[cpu][k];
			beringia_hcs_sum[cpu][k] = 0;
		}
		for (b = 0; b < BERINGIA_HCS_BUCKETS; b++) {
			n += hist[b];
		}
		if (!n) {
			continue;
		}
		for (b = 0; b < BERINGIA_HCS_BUCKETS; b++) {
			seen += hist[b];
			if (!p50 && seen * 2 >= n) {
				p50 = beringia_hcs_floor(b);
			}
			if (!p90 && seen * 10 >= n * 9) {
				p90 = beringia_hcs_floor(b);
			}
			if (!p99 && seen * 100 >= n * 99) {
				p99 = beringia_hcs_floor(b);
			}
		}
		printf("BERINGIA hc %u %s: %llu calls, mean %llu ns, p50 %llu, p90 %llu, p99 %llu (bucket floors)\n", ix,
		    beringia_hcs_names[k], n, beringia_hcs_ns(sum / n), beringia_hcs_ns(p50), beringia_hcs_ns(p90),
		    beringia_hcs_ns(p99));
	}
	clock_interval_to_deadline(30, NSEC_PER_SEC, &deadline);
	thread_call_enter_delayed(beringia_hcs_call, deadline);
}

void
beringia_hcstats_init(void)
{
	int v = 0;

	if (!PE_parse_boot_argn("beringia_lazytimer", &v, sizeof(v)) || v) {
		beringia_lazy_timer = 1;
		printf("BERINGIA: lazy timer: a deadline at or after the one the host has armed is not sent\n");
	}
	v = 0;
	if (!PE_parse_boot_argn("beringia_hcstats", &v, sizeof(v)) || !v) {
		return;
	}
	beringia_hcs_call = thread_call_allocate(&beringia_hcs_report, NULL);
	if (beringia_hcs_call) {
		uint64_t deadline;

		beringia_hcs_on = 1;
		clock_interval_to_deadline(30, NSEC_PER_SEC, &deadline);
		thread_call_enter_delayed(beringia_hcs_call, deadline);
		printf("BERINGIA: host-call round trips measured, a report every 30 s\n");
	}
}

static void
beringia_console_flush(unsigned int cpu)
{
	if (beringia_console_pos[cpu]) {
		beringia_call(BERINGIA_CALL_CONSOLE, cpu, beringia_console_pos[cpu]);
		beringia_console_pos[cpu] = 0;
	}
}

/* One character of console output; a line goes to the host when it ends (or fills the buffer). */
void
beringia_console_putc(char c)
{
	unsigned int cpu = beringia_cpu() % BERINGIA_MAX_CPUS;
	struct beringia_cpu_shared *s = &beringia_shared.cpu[cpu];

	if (c == '\r') {
		return;
	}
	if (c == '\n') {
		beringia_console_flush(cpu);
		return;
	}
	s->console[beringia_console_pos[cpu]++] = c;
	if (beringia_console_pos[cpu] >= sizeof(s->console) - 1) {
		beringia_console_flush(cpu);
	}
}

void
beringia_console_write(const char *str, unsigned long len)
{
	while (len--) {
		beringia_console_putc(*str++);
	}
}

/* A panic: its message to the host, which ends the run. */
void
beringia_panic(const char *msg)
{
	unsigned int cpu = beringia_cpu() % BERINGIA_MAX_CPUS;
	struct beringia_cpu_shared *s = &beringia_shared.cpu[cpu];
	unsigned long n = 0;

	beringia_console_flush(cpu);
	while (msg && msg[n] && n < sizeof(s->console) - 1) {
		s->console[n] = msg[n];
		n++;
	}
	beringia_call(BERINGIA_CALL_PANIC, cpu, n);
	for (;;) {
		__asm__ volatile ("cli; hlt");
	}
}

/* The run ended well (the BSD shutdown path reached halt_all_cpus): tell the host and wait for it to unload. */
void
beringia_halt(unsigned int reason)
{
	beringia_console_flush(beringia_cpu() % BERINGIA_MAX_CPUS);
	beringia_call(BERINGIA_CALL_HALT, reason, 0);
	for (;;) {
		__asm__ volatile ("cli; hlt");
	}
}

/*
 * An orderly shutdown, requested by the host (beringia_xnu.ko shutdown=1, then shutdown=escalate if it takes too
 * long). STOP reaches launchd as SIGTERM, which shuts the system down the way a power key does: logd flushes, the
 * disks are unmounted, and launchd calls reboot(2), which brings the kernel to halt_all_cpus. psignal is the kernel's
 * own path: kill(2) may not signal init. ESTOP runs the same BSD shutdown in the kernel (reboot_kernel), without
 * launchd, for when it does not answer: it signals every process (logd flushes), syncs and unmounts on its own.
 */
static thread_call_t beringia_shutdown_call;
static unsigned int beringia_shutdown_wanted;   /* 1: STOP, 2: ESTOP */

static void
beringia_shutdown_request(thread_call_param_t param0, thread_call_param_t param1)
{
	unsigned int how = (unsigned int)(uintptr_t)param1;

	(void)param0;
	if (how < 2 && initproc) {
		psignal(initproc, BERINGIA_SIGTERM);    /* launchd shuts the system down, as for a power key */
		return;
	}
	reboot_kernel(RB_HALT, NULL);
}

void
beringia_shutdown_init(void)
{
	beringia_shutdown_call = thread_call_allocate(&beringia_shutdown_request, NULL);
}

/* Interrupt context (interrupts off): defer to a thread call, which may signal and sleep. */
void
beringia_shutdown_signal(unsigned int pending)
{
	unsigned int how = (pending & BERINGIA_PENDING_ESTOP) ? 2 : 1;

	if (!beringia_shutdown_call || how <= beringia_shutdown_wanted) {
		return;
	}
	beringia_shutdown_wanted = how;
	thread_call_enter1(beringia_shutdown_call, (thread_call_param_t)(uintptr_t)how);
}

/*
 * Host-to-kext events (ABI 5, ADR 0008): the host ORs a BERINGIA_DEVICE_* bit into beringia_shared.device_events, sets
 * BERINGIA_PENDING_DEVICE in CPU 0's pending word and kicks it, and interrupt() calls the dispatch below. Until stage 1
 * kexts could only poll their host services (BeringiaInput, BeringiaNet); a remote Metal ring must not, or an idle
 * device would make host calls.
 *
 * A slot is claimed with a compare-and-swap (so two kexts cannot both take a bit), its refcon stored, then its handler
 * published with release order; the dispatch loads the handler with acquire order before the refcon, so it never calls
 * a handler with another one's refcon. An event for a bit with no handler is dropped and counted: its kext polls, or is
 * not loaded.
 */
#define BERINGIA_DEVICE_BITS    64
#define BERINGIA_DEVICE_CLAIMED ((beringia_device_event_handler_t)(uintptr_t)1)

static struct {
	beringia_device_event_handler_t handler;
	void *refcon;
} beringia_device_handlers[BERINGIA_DEVICE_BITS];
unsigned long long beringia_device_events_dropped;

int
beringia_device_event_register(unsigned int bit, beringia_device_event_handler_t handler, void *refcon)
{
	beringia_device_event_handler_t expected = NULL;

	if (!beringia_hosted() || bit >= BERINGIA_DEVICE_BITS || handler == BERINGIA_DEVICE_CLAIMED) {
		return KERN_INVALID_ARGUMENT;
	}
	if (handler == NULL) {
		__atomic_store_n(&beringia_device_handlers[bit].handler, NULL, __ATOMIC_RELEASE);
		return KERN_SUCCESS;
	}
	if (!__atomic_compare_exchange_n(&beringia_device_handlers[bit].handler, &expected, BERINGIA_DEVICE_CLAIMED,
	    false, __ATOMIC_ACQ_REL, __ATOMIC_ACQUIRE)) {
		return KERN_NO_SPACE;
	}
	beringia_device_handlers[bit].refcon = refcon;
	__atomic_store_n(&beringia_device_handlers[bit].handler, handler, __ATOMIC_RELEASE);
	return KERN_SUCCESS;
}

/* Interrupt context, interrupts off. The word is taken whole: bits the host sets meanwhile raise PENDING_DEVICE again. */
void
beringia_device_events_dispatch(void)
{
	unsigned long long events = __atomic_exchange_n(&beringia_shared.device_events, 0ULL, __ATOMIC_SEQ_CST);

	while (events) {
		unsigned int bit = (unsigned int)__builtin_ctzll(events);
		beringia_device_event_handler_t handler;

		events &= events - 1;
		handler = __atomic_load_n(&beringia_device_handlers[bit].handler, __ATOMIC_ACQUIRE);
		if (handler != NULL && handler != BERINGIA_DEVICE_CLAIMED) {
			handler(beringia_device_handlers[bit].refcon, bit);
		} else {
			beringia_device_events_dropped++;
		}
	}
}

/*
 * Random bytes from the host CSPRNG, for the hosted build before the corecrypto kext registers (g_crypto_funcs is
 * NULL then). The host call reads a physical address, so bounce through a buffer in the kernel image, whose physical
 * address is (VA - KERNEL_BASE).
 */
static uint8_t beringia_rng_bounce[256] __attribute__((aligned(64)));
static uint64_t beringia_clock_bounce[2] __attribute__((aligned(16)));

void
beringia_random(void *out, unsigned long len)
{
	uint8_t *o = out;

	while (len) {
		unsigned long n = len > sizeof(beringia_rng_bounce) ? sizeof(beringia_rng_bounce) : len;
		uint64_t pa = (uint64_t)(uintptr_t)beringia_rng_bounce - 0xffffff8000000000ULL;

		beringia_call(BERINGIA_CALL_RANDOM, pa, n);
		memcpy(o, beringia_rng_bounce, n);
		o += n;
		len -= n;
	}
}

void
beringia_wallclock(uint64_t *sec, uint64_t *nsec)
{
	uint64_t pa = (uint64_t)(uintptr_t)beringia_clock_bounce - 0xffffff8000000000ULL;

	beringia_call(BERINGIA_CALL_WALLCLOCK, pa, 0);
	*sec = beringia_clock_bounce[0];
	*nsec = beringia_clock_bounce[1];
}

/*
 * Bring-up: the host sets BERINGIA_PENDING_DUMP (beringia_xnu.ko parameter "dump") and this prints every thread: id,
 * name, state, priority, block hint, wait event and continuation, and a frame-pointer backtrace from its saved kernel
 * state. Called from interrupt() with interrupts off; it reads the global thread list without its lock, which is
 * good enough for a debugging aid on a stopped (single-CPU) system. Addresses are slid: subtract the kernel slide
 * before looking them up in the unstripped kernel.
 */
extern queue_head_t threads;
extern int vsnprintf(char *, size_t, const char *, va_list);
extern int threads_count;

static void
beringia_dump_line(const char *fmt, ...)
{
	char buf[512];
	va_list ap;
	int n;

	va_start(ap, fmt);
	n = vsnprintf(buf, sizeof(buf), fmt, ap);
	va_end(ap);
	if (n < 0) {
		return;
	}
	if (n >= (int)sizeof(buf)) {
		n = sizeof(buf) - 1;
	}
	beringia_console_write(buf, (unsigned long)n);
	beringia_console_putc('\n');
}

/* Does the host's dump filter (beringia_shared.dump_filter) select this process for user-space backtraces? */
static bool
beringia_dump_user_wanted(const char *procname)
{
	char f[sizeof(beringia_shared.dump_filter)];
	size_t fl, pl, i;

	memcpy(f, (const char *)beringia_shared.dump_filter, sizeof(f));
	f[sizeof(f) - 1] = 0;
	fl = strlen(f);
	if (!fl || !strcmp(f, "1")) {
		return false;
	}
	if (!strcmp(f, "*")) {
		return true;
	}
	pl = procname ? strlen(procname) : 0;
	for (i = 0; i + fl <= pl; i++) {
		if (!memcmp(procname + i, f, fl)) {
			return true;
		}
	}
	return false;
}

/*
 * One aligned user word through the task's page tables: pmap_find_pa's walk without its pmap lock, which the
 * interrupted thread may hold (one CPU, interrupt context; pmap_find_phys_nofault only serves the current pmap).
 * No faults: a page that is not resident ends the walk.
 */
static bool
beringia_dump_user_word(pmap_t pmap, uint64_t va, uint64_t *out)
{
	pd_entry_t *pdep, pde;
	pt_entry_t *ptp, pte;
	uint64_t pa;

	if (!pmap || (va & 7) || va >= VM_MAX_USER_PAGE_ADDRESS) {
		return false;
	}
	pdep = pmap_pde(pmap, va);
	if (pdep == PD_ENTRY_NULL || !((pde = *pdep) & INTEL_PTE_VALID)) {
		return false;
	}
	if (pde & PTE_PS) {
		pa = pte_to_pa(pde) + (va & I386_LPGMASK);
	} else {
		ptp = pmap_pte(pmap, va);
		if (ptp == PT_ENTRY_NULL || !((pte = *ptp) & INTEL_PTE_VALID)) {
			return false;
		}
		pa = pte_to_pa(pte) + (va & PAGE_MASK);
	}
	*out = ml_phys_read_double_64(pa);
	return true;
}

/*
 * The user-space side of a thread that is in the kernel (a system call, a fault): its saved user registers and a
 * frame-pointer walk of its user stack. Addresses are as mapped in that process: the main executable is at the
 * "image" address, the dyld shared cache is slid by "cache_slide" (Beringia's docs/debugging.md).
 */
static void
beringia_dump_user(thread_t th, task_t task, bool first_of_task)
{
	char bt[400];
	int len, depth = 0;

	if (first_of_task) {
		beringia_dump_line("BERINGIA dump:   task image 0x%llx cache_slide 0x%x",
		    (unsigned long long)task->mach_header_vm_address, (unsigned int)task->task_shared_region_slide);
	}
	if (!th->machine.iss || !thread_is_64bit_addr(th)) {
		return;
	}
	x86_saved_state64_t *uss = USER_REGS64(th);
	pmap_t pmap = get_task_pmap(task);
	uint64_t rbp = uss->rbp, prev = 0;

	len = snprintf(bt, sizeof(bt), "  user rip %#llx rsp %#llx bt", (unsigned long long)uss->isf.rip,
	    (unsigned long long)uss->isf.rsp);
	while (depth++ < 24 && rbp > prev && len < (int)sizeof(bt) - 20) {
		uint64_t next, ret;

		if (!beringia_dump_user_word(pmap, rbp, &next) || !beringia_dump_user_word(pmap, rbp + 8, &ret)) {
			break;
		}
		len += snprintf(bt + len, sizeof(bt) - len, " %#llx", (unsigned long long)ret);
		prev = rbp;
		rbp = next;
	}
	beringia_dump_line("BERINGIA dump: %s", bt);
}

/* A number at *p (decimal, or hexadecimal with 0x), advancing *p past it. */
static uint64_t
beringia_dump_number(const char **p)
{
	const char *s = *p;
	uint64_t v = 0;
	int base = 10;

	if (s[0] == '0' && (s[1] == 'x' || s[1] == 'X')) {
		base = 16;
		s += 2;
	}
	for (;; s++) {
		int d;

		if (*s >= '0' && *s <= '9') {
			d = *s - '0';
		} else if (base == 16 && *s >= 'a' && *s <= 'f') {
			d = *s - 'a' + 10;
		} else if (base == 16 && *s >= 'A' && *s <= 'F') {
			d = *s - 'A' + 10;
		} else {
			break;
		}
		v = v * base + d;
	}
	*p = s;
	return v;
}

/*
 * dump_filter "peek:PID:ADDR:LEN": print LEN (up to 4096) bytes of that process's memory at ADDR, 32 per line
 * ("BERINGIA peek: ADDR HEX"), e.g. the code around a return address of a protected binary, which is only decrypted
 * in memory. Unmapped pages print as "-".
 */
static void
beringia_dump_peek(const char *spec)
{
	const char *p = spec;
	uint64_t pid, addr, len, off;
	thread_t th;
	task_t task = TASK_NULL;

	pid = beringia_dump_number(&p);
	if (*p++ != ':') {
		goto bad;
	}
	addr = beringia_dump_number(&p) & ~7ULL;
	if (*p++ != ':') {
		goto bad;
	}
	len = beringia_dump_number(&p);
	if (*p || !len || len > 4096) {
		goto bad;
	}
	queue_iterate(&threads, th, thread_t, threads) {
		task_t t = get_threadtask(th);

		if (t != kernel_task && (uint64_t)task_pid(t) == pid) {
			task = t;
			break;
		}
	}
	if (task == TASK_NULL) {
		beringia_dump_line("BERINGIA peek: no process %llu", (unsigned long long)pid);
		return;
	}
	beringia_dump_line("BERINGIA peek: pid %llu '%s' %#llx +%#llx", (unsigned long long)pid, beringia_task_name(task),
	    (unsigned long long)addr, (unsigned long long)len);
	for (off = 0; off < len; off += 32) {
		char line[160];
		int l = snprintf(line, sizeof(line), "BERINGIA peek: %#llx", (unsigned long long)(addr + off));

		for (int w = 0; w < 4; w++) {
			uint64_t v;

			if (beringia_dump_user_word(get_task_pmap(task), addr + off + 8 * w, &v)) {
				l += snprintf(line + l, sizeof(line) - l, " %016llx", (unsigned long long)v);
			} else {
				l += snprintf(line + l, sizeof(line) - l, " -");
			}
		}
		beringia_dump_line("%s", line);
	}
	beringia_dump_line("BERINGIA peek: end");
	return;
bad:
	beringia_dump_line("BERINGIA peek: want peek:PID:ADDR:LEN (LEN 1..4096), not '%s'", spec);
}

void
beringia_dump_threads(void)
{
	thread_t th;
	task_t last_task = TASK_NULL;
	int n = 0;

	/*
	 * The walk takes no lock (interrupt context): only safe while no other CPU can create, terminate or move a
	 * thread, i.e. with one CPU.
	 */
	if (real_ncpus > 1) {
		beringia_dump_line("BERINGIA dump: refused: %u CPUs (the thread walk is lock-free, one CPU only)", real_ncpus);
		return;
	}
	{
		char f[sizeof(beringia_shared.dump_filter)];

		memcpy(f, (const char *)beringia_shared.dump_filter, sizeof(f));
		f[sizeof(f) - 1] = 0;
		if (!strncmp(f, "peek:", 5)) {
			beringia_dump_peek(f + 5);
			return;
		}
	}
	beringia_dump_line("BERINGIA dump: %d threads (current %p)", threads_count, current_thread());
	queue_iterate(&threads, th, thread_t, threads) {
		char name[MAXTHREADNAMESIZE] = "";
		char bt[256];
		int len = 0, depth = 0;

		if (++n > 512) {
			beringia_dump_line("BERINGIA dump: ... (list too long or corrupt)");
			break;
		}
		thread_get_thread_name(th, name);
		task_t task = get_threadtask(th);
		const char *procname = beringia_task_name(task);
		beringia_dump_line("BERINGIA dump: pid %d proc '%s' thread %p tid %llu '%s' state %#x pri %d hint %d event %#llx cont %p",
		    task_pid(task), procname, th, (unsigned long long)th->thread_id, name, th->state, th->sched_pri, (int)th->block_hint,
		    (unsigned long long)th->wait_event, th->continuation);
		if (task != kernel_task && beringia_dump_user_wanted(procname)) {
			beringia_dump_user(th, task, task != last_task);
			last_task = task;
		}
		if (th == current_thread() || th->kernel_stack == 0) {
			continue;
		}
		struct x86_kernel_state *iks = STACK_IKS(th->kernel_stack);
		uint64_t lo = th->kernel_stack, hi = th->kernel_stack + kernel_stack_size;
		uint64_t rbp = iks->k_rbp;

		len = snprintf(bt, sizeof(bt), "  rip %#llx bt", (unsigned long long)iks->k_rip);
		while (depth++ < 12 && rbp >= lo && rbp + 16 <= hi && (rbp & 7) == 0 && len < (int)sizeof(bt) - 20) {
			uint64_t ret = ((uint64_t *)rbp)[1];

			len += snprintf(bt + len, sizeof(bt) - len, " %#llx", (unsigned long long)ret);
			rbp = ((uint64_t *)rbp)[0];
		}
		beringia_dump_line("BERINGIA dump: %s", bt);
	}
	beringia_dump_line("BERINGIA dump: end");
}
