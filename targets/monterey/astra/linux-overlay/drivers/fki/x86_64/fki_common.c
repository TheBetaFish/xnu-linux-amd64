// SPDX-License-Identifier: GPL-2.0-only
/*
 * Foreign kernel interface (architecture-independent core).
 * See fki.h.
 *
 * Exports are plain EXPORT_SYMBOL on purpose: this file defines a narrow,
 * stable, semantic interface of its own, and nothing behind it is
 * re-exported. XNULINUX: one source for the Hosted module and the Fusion
 * built-in provider; FKI_EXPORT (fki_internal.h) exports only from the module.
 *
 * The ordinary services (log, blobs, random, CPU map, helper threads, host
 * events, the xnu0 link, host files, byte channels, host calls) are prepared,
 * published, quiesced and released here, by one serialized lifecycle owner.
 * The execution, clock and memory providers are separate (fki_internal.h).
 */
#include "fki.h"
#include "fki_internal.h"
#include "fki_io_bounds.h"
#ifdef CONFIG_X86_FKI_INTERVAL
#include "fki_x86_exec_api.h"
#ifndef MODULE
#include "fki_x86_contig_bound.h"
#include <linux/reboot.h>
#endif
#endif
#include <linux/cpumask.h>
#include <linux/cpu.h>
#include <linux/mutex.h>
#include <linux/wait.h>
#include <linux/delay.h>
#include <linux/err.h>
#include <linux/etherdevice.h>
#include <linux/firmware.h>
#include <linux/fs.h>
#include <linux/hrtimer.h>
#include <linux/irqflags.h>
#include <linux/kthread.h>
#include <linux/math64.h>
#include <linux/mm.h>
#include <linux/module.h>
#include <linux/netdevice.h>
#include <linux/preempt.h>
#include <linux/printk.h>
#include <linux/random.h>
#include <linux/sched.h>
#include <linux/sched/signal.h>
#include <linux/sched/task.h>
#include <linux/spinlock.h>
#include <linux/skbuff.h>
#include <linux/slab.h>
#include <linux/smp.h>
#include <linux/timekeeping.h>

int fki_version(void)
{
	return FKI_VERSION;
}
FKI_LOADER_EXPORT(fki_version);

void fki_log(const char *s, unsigned long len)
{
	pr_info("fki: %.*s\n", (int)len, s);
}
FKI_EXPORT(fki_log);

/* what an operator must see even with the console quiet (an XNU panic, a CPU gone silent): KERN_ALERT */
void fki_log_alert(const char *s, unsigned long len)
{
	pr_alert("fki: %.*s\n", (int)len, s);
}
FKI_EXPORT(fki_log_alert);

int fki_blob_get(const char *name, const void **data, unsigned long *size, void **handle)
{
	const struct firmware *fw;
	int err = request_firmware(&fw, name, NULL);

	if (err)
		return err;
	*data = fw->data;
	*size = fw->size;
	*handle = (void *)fw;
	return 0;
}
FKI_EXPORT(fki_blob_get);

void fki_blob_put(void *handle)
{
	release_firmware(handle);
}
FKI_EXPORT(fki_blob_put);

void fki_random(void *buf, unsigned long len)
{
	get_random_bytes(buf, len);
}
FKI_EXPORT(fki_random);

int fki_random_wait(void)
{
	return wait_for_random_bytes();
}
FKI_EXPORT(fki_random_wait);

static int cpu_list[NR_CPUS];
static int cpu_list_n;
module_param_array(cpu_list, int, &cpu_list_n, 0444);

int fki_cpu_map(int cpu)
{
	if (!cpu_list_n)
		return cpu;
	return cpu >= 0 && cpu < cpu_list_n ? cpu_list[cpu] : -1;
}

int fki_bind_cpu(int cpu)
{
	cpu = fki_cpu_map(cpu);
	if (cpu < 0 || cpu >= nr_cpu_ids || !cpu_online(cpu))
		return -EINVAL;
	return set_cpus_allowed_ptr(current, cpumask_of(cpu));
}
FKI_EXPORT(fki_bind_cpu);

int fki_num_cpus(void)
{
	return cpu_list_n ? cpu_list_n : num_online_cpus();
}
FKI_EXPORT(fki_num_cpus);

/* AFK owner retains each unique task handle until join. The provider
 * counts outstanding handles, not merely running tasks. */
static DEFINE_MUTEX(fki_worker_gate);
static bool fki_workers_open;
static unsigned int fki_workers;
static unsigned int fki_service_users;
static bool fki_stopping = true;

#ifdef CONFIG_X86_FKI_INTERVAL
/* Built-in symbols are present even when their initcall failed. Publication
 * opens this gate only after all service objects have been initialized.
 * A reference prevents final release while the consumer unwinds on stop.
 */
int fki_exec_services_get(void)
{
	int err = 0;

	mutex_lock(&fki_worker_gate);
	if (!fki_workers_open)
		err = -ESHUTDOWN;
	else if (fki_service_users == UINT_MAX)
		err = -EOVERFLOW;
	else if (!try_module_get(THIS_MODULE))
		err = -ESHUTDOWN;
	else
		fki_service_users++;
	mutex_unlock(&fki_worker_gate);
	return err;
}
FKI_EXPORT(fki_exec_services_get);

void fki_exec_services_put(void)
{
#ifndef MODULE
	bool last;
#endif

	mutex_lock(&fki_worker_gate);
	if (WARN_ON_ONCE(!fki_service_users)) {
		mutex_unlock(&fki_worker_gate);
		return;
	}
	fki_service_users--;
#ifndef MODULE
	last = !fki_service_users;
#endif
	mutex_unlock(&fki_worker_gate);
#ifndef MODULE
	/* The last loader service can own the pin that made retirement
	 * busy. Retry once, outside the gate. Later allocations also check
	 * the retained grant before they can admit another machine.
	 */
	if (last) {
		int err = fki_x86_contig_retry();

		if (err)
			pr_err_ratelimited("fki: RAM retirement pending (%d)\n", err);
	}
#endif
	module_put(THIS_MODULE);
}
FKI_EXPORT(fki_exec_services_put);
#endif

void *fki_thread_start(int (*fn)(void *), void *arg, int cpu, const char *name)
{
	struct task_struct *t = NULL;

	mutex_lock(&fki_worker_gate);
	if (!fki_workers_open)
		goto out;
	cpu = fki_cpu_map(cpu);
	if (cpu < 0 || cpu >= nr_cpu_ids || !cpu_online(cpu))
		goto out;
	if (!try_module_get(THIS_MODULE))
		goto out;
	t = kthread_create(fn, arg, "%s", name);
	if (IS_ERR(t)) {
		t = NULL;
		module_put(THIS_MODULE);
		goto out;
	}
	kthread_bind(t, cpu);
	get_task_struct(t);
	fki_workers++;
	wake_up_process(t);
out:
	mutex_unlock(&fki_worker_gate);
	return t;
}
FKI_EXPORT(fki_thread_start);

void fki_thread_stop(void *thread)
{
	if (!thread)
		return;
	/* Unique valid handle, external owner stops foreign execution cooperatively.
	 * Never hold the admission mutex while waiting on a worker. */
	kthread_stop(thread);
	put_task_struct(thread);
	mutex_lock(&fki_worker_gate);
	fki_workers--;
	mutex_unlock(&fki_worker_gate);
	module_put(THIS_MODULE);
}
FKI_EXPORT(fki_thread_stop);

int fki_thread_should_stop(void)
{
	return kthread_should_stop();
}
FKI_EXPORT(fki_thread_should_stop);

/* AFK-surf/xnulinux 1d2af51 (#186): a killed loader task ends the run instead of failing its I/O with -EINTR. */
int fki_fatal_signal_pending(void)
{
	return fatal_signal_pending(current);
}
FKI_EXPORT(fki_fatal_signal_pending);

void fki_thread_wait(const volatile unsigned long *flag)
{
	for (;;) {
		set_current_state(TASK_INTERRUPTIBLE);
		if (READ_ONCE(*flag) || kthread_should_stop())
			break;
		schedule();
	}
	__set_current_state(TASK_RUNNING);
}
FKI_EXPORT(fki_thread_wait);

void fki_thread_wake(void *thread)
{
	if (thread)
		wake_up_process(thread);
}
FKI_EXPORT(fki_thread_wake);

void fki_msleep(unsigned int ms)
{
	unsigned long t = msecs_to_jiffies(ms) + 1;

	while (t)
		t = schedule_timeout_idle(t);
}
FKI_EXPORT(fki_msleep);

/* ---- running Linux from inside fki_enter() ---- */

/* x86: the synchronous callback owns the same Linux task stack.
 * The execution provider saves/restores xstate around the callback;
 * ARM64 FPSIMD-forget semantics do not apply to this x86 source. */
static int fki_linux_runs(void (*fn)(void *), void *arg)
{
	return fki_x86_exec_linux_runs(fn, arg);
}

int fki_linux_runs_ext(void (*fn)(void *), void *arg)
{
	return fki_linux_runs(fn, arg);
}

struct fki_idle_args {
#ifdef CONFIG_X86_64
	fki_u64 counter_deadline, max_ns;
#else
	fki_u64 ns;
#endif
	const volatile unsigned int *wake;
};

static DEFINE_RAW_SPINLOCK(fki_idle_lock);
static struct task_struct *fki_idle_task[NR_CPUS];	/* the task sleeping in fki_idle_until on each CPU, for wakeups */
static atomic_t fki_event_bits;				/* host events raised and not taken yet (fki_events) */

/* Publication is serialized with wake-side reference acquisition. The
 * sleeping task owns its lifetime until it clears the slot. */
static void fki_idle_set(int cpu, struct task_struct *task)
{
	unsigned long flags;

	raw_spin_lock_irqsave(&fki_idle_lock, flags);
	fki_idle_task[cpu] = task;
	raw_spin_unlock_irqrestore(&fki_idle_lock, flags);
}

static bool fki_idle_wake(int cpu)
{
	struct task_struct *task;
	unsigned long flags;

	raw_spin_lock_irqsave(&fki_idle_lock, flags);
	task = fki_idle_task[cpu];
	if (task)
		get_task_struct(task);
	raw_spin_unlock_irqrestore(&fki_idle_lock, flags);
	if (!task)
		return false;
	wake_up_process(task);
	put_task_struct(task);
	return true;
}

static void fki_idle_body(void *p)
{
	struct fki_idle_args *a = p;
#ifdef CONFIG_X86_64
	u64 now, ns;
	ktime_t t;
#else
	ktime_t t = ns_to_ktime(a->ns);
#endif
	int cpu = smp_processor_id();

	/* Backend owns a migration pin across the complete foreign interval.
	 * Never publish a sleeper on a CPU from which it can migrate. */
#ifdef CONFIG_SMP
	if (WARN_ON_ONCE(!current->migration_disabled))
		return;
#endif
	local_irq_enable();
	preempt_enable();
#ifdef CONFIG_X86_64
	/* This candidate is paired with the explicitly selected HOST_RAW_NS
  * provider. Read it only after the existing Linux world transition;
  * a foreign task must not invoke Linux timekeeping directly. The
  * FKI deadline is an absolute host counter value, not Mach elapsed ns. */
	if (WARN_ON_ONCE(fki_counter_frequency() != 1000000000ULL))
		goto out;
	now = fki_counter();
	if (a->counter_deadline <= now || !a->max_ns) {
		cond_resched();
		goto out;
	}
	ns = min(a->counter_deadline - now, a->max_ns);
	t = ns_to_ktime(min_t(u64, ns, KTIME_MAX));
#endif
	set_current_state(TASK_IDLE);
	fki_idle_set(cpu, current);
	smp_mb();	/* pairs with fki_kick_cpu: it sees this task, or this sees the word (or the host event) it set first */
	if (!READ_ONCE(fki_stopping) && (!a->wake || !READ_ONCE(*a->wake)) && !(cpu == fki_cpu_map(0) &&
	    (atomic_read(&fki_event_bits) || fki_net_pending())))
		schedule_hrtimeout_range(&t, 50000, HRTIMER_MODE_REL);
	__set_current_state(TASK_RUNNING);
	fki_idle_set(cpu, NULL);
#ifdef CONFIG_X86_64
out:
#endif
	preempt_disable();
	local_irq_disable();
}

static void fki_yield_body(void *p)
{
	local_irq_enable();
	preempt_enable();
	cond_resched();
	preempt_disable();
	local_irq_disable();
}

void fki_idle_until(fki_u64 counter_deadline, fki_u64 max_ns, const volatile unsigned int *wake)
{
	struct fki_idle_args a;
#ifdef CONFIG_X86_64
	a.counter_deadline = counter_deadline;
	a.max_ns = max_ns;
#else
	u64 now = fki_counter(), freq = fki_counter_frequency(), ns;

	if (counter_deadline <= now) {
		WARN_ON_ONCE(fki_linux_runs(fki_yield_body, NULL));
		return;
	}
	ns = div64_u64((counter_deadline - now) * 1000000ULL, freq) * 1000ULL;
	a.ns = min(ns, max_ns);
#endif
	a.wake = wake;
	WARN_ON_ONCE(fki_linux_runs(fki_idle_body, &a));
}
FKI_EXPORT(fki_idle_until);

void fki_yield(void)
{
	WARN_ON_ONCE(fki_linux_runs(fki_yield_body, NULL));
}
FKI_EXPORT(fki_yield);

/*
 * Make the foreign kernel on a CPU look at what another CPU left for it: wake it if it sleeps in fki_idle_until,
 * otherwise interrupt that CPU (its user code runs with interrupts on; its kernel looks where it enables its own).
 * Callable with interrupts off.
 */
static atomic_t fki_kick_claimed[NR_CPUS];
static DEFINE_PER_CPU(call_single_data_t, fki_kick_csd);
static DEFINE_RAW_SPINLOCK(fki_event_gate);
static DECLARE_WAIT_QUEUE_HEAD(fki_kick_wait);
static bool fki_kicks_open;
static void fki_kick_fn(void *unused)
{
	atomic_set_release(&fki_kick_claimed[smp_processor_id()], 0);
	wake_up_all(&fki_kick_wait);
}

/* Caller holds event gate with IRQs disabled, never NMI. */
static void fki_kick_locked(int cpu)
{
	cpu = fki_cpu_map(cpu);
	if (cpu < 0 || cpu >= nr_cpu_ids || !cpu_online(cpu))
		return;
	smp_mb();
	if (fki_idle_wake(cpu))
		return;
	/* irq_work_queue_on is not exported; an IPI already on its way (claimed) is just as good */
	if (cpu != smp_processor_id() && atomic_cmpxchg_acquire(&fki_kick_claimed[cpu], 0, 1) == 0 &&
	    smp_call_function_single_async(cpu, per_cpu_ptr(&fki_kick_csd, cpu)))
		atomic_set_release(&fki_kick_claimed[cpu], 0);
}
void fki_kick_cpu(int cpu)
{
	unsigned long flags;

	raw_spin_lock_irqsave(&fki_event_gate, flags);
	if (fki_kicks_open)
		fki_kick_locked(cpu);
	raw_spin_unlock_irqrestore(&fki_event_gate, flags);
}
FKI_EXPORT(fki_kick_cpu);
void fki_event_raise(unsigned int events)
{
	unsigned long flags;

	raw_spin_lock_irqsave(&fki_event_gate, flags);
	if (fki_kicks_open) {
		atomic_or(events, &fki_event_bits);
		fki_kick_locked(0);
	}
	raw_spin_unlock_irqrestore(&fki_event_gate, flags);
}
static void fki_kick_admission(bool open)
{
	unsigned long flags;

	raw_spin_lock_irqsave(&fki_event_gate, flags);
	fki_kicks_open = open;
	raw_spin_unlock_irqrestore(&fki_event_gate, flags);
}
static bool fki_kicks_empty(void)
{
	int cpu;

	for_each_possible_cpu(cpu)
		if (atomic_read_acquire(&fki_kick_claimed[cpu]))
			return false;
	return true;
}
static void fki_kick_barrier(void *unused) {}
static void fki_kick_drain(void)
{
	/* No timeout can authorize reclaiming a live callback. */
	wait_event(fki_kick_wait, fki_kicks_empty());
	cpus_read_lock();
	on_each_cpu(fki_kick_barrier, NULL, 1);
	cpus_read_unlock();
}

unsigned int fki_events(void)
{
	return atomic_read(&fki_event_bits) ? atomic_xchg(&fki_event_bits, 0) : 0;
}
FKI_EXPORT(fki_events);

void fki_realtime(fki_u64 *sec, fki_u64 *nsec)
{
	struct timespec64 ts;

	ktime_get_real_ts64(&ts);
	*sec = ts.tv_sec;
	*nsec = ts.tv_nsec;
}
FKI_EXPORT(fki_realtime);

/*
 * A virtual Ethernet link to the foreign kernel: the Linux netdev "xnu0". What Linux transmits on xnu0 is queued for
 * the foreign kernel (fki_net_recv); what the foreign kernel sends (fki_net_send) arrives on xnu0 as received frames.
 */
#define FKI_NET_QLEN 1024
static struct net_device *fki_netdev;
static bool fki_net_accept; /* protected by queue lock */
static struct sk_buff_head fki_net_rxq;	/* Linux -> foreign */

static netdev_tx_t fki_net_xmit(struct sk_buff *skb, struct net_device *dev)
{
	int first = fki_cpu_map(0);	/* the foreign kernel's first CPU: Linux's CPU 0, or the first of cpu_list */

	unsigned long flags;
	/* Serialize admission, bound and insertion with the consumer and stop. */
	spin_lock_irqsave(&fki_net_rxq.lock, flags);
	if (!fki_net_accept || fki_net_rxq.qlen >= FKI_NET_QLEN) {
		dev->stats.tx_dropped++;
		spin_unlock_irqrestore(&fki_net_rxq.lock, flags);
		dev_kfree_skb_any(skb);
		return NETDEV_TX_OK;
	}
	dev->stats.tx_packets++;
	dev->stats.tx_bytes += skb->len;
	__skb_queue_tail(&fki_net_rxq, skb);
	spin_unlock_irqrestore(&fki_net_rxq.lock, flags);
	/* Publish the queue before testing the idle slot. */
	smp_mb();
	if (first >= 0 && first < nr_cpu_ids)
		fki_idle_wake(first);	/* the foreign kernel's first CPU is idle: let it see the frame now */
	return NETDEV_TX_OK;
}

/* The serialized lifecycle owner closes admission before draining entries.
 * unregister_netdev remains after execution drain, so existing foreign
 * send callbacks cannot access a freed netdev. */
static void fki_net_admission(bool open)
{
	unsigned long flags;

	spin_lock_irqsave(&fki_net_rxq.lock, flags);
	fki_net_accept = open;
	spin_unlock_irqrestore(&fki_net_rxq.lock, flags);
}

static int fki_net_up(struct net_device *dev) { netif_start_queue(dev); return 0; }
static int fki_net_down(struct net_device *dev) { netif_stop_queue(dev); return 0; }

static const struct net_device_ops fki_net_ops = {
	.ndo_open = fki_net_up,
	.ndo_stop = fki_net_down,
	.ndo_start_xmit = fki_net_xmit,
	.ndo_set_mac_address = eth_mac_addr,
	.ndo_validate_addr = eth_validate_addr,
};

struct fki_net_io { const void *in; void *out; unsigned long len; long result; };

static void fki_net_send_body(void *p)
{
	struct fki_net_io *io = p;
	struct sk_buff *skb;
	int rx;

	io->result = -ENODEV;
	if (!fki_netdev || io->len < ETH_HLEN || io->len > ETH_FRAME_LEN + 4)
		return;
	skb = netdev_alloc_skb(fki_netdev, io->len + NET_IP_ALIGN);
	if (!skb) {
		fki_netdev->stats.rx_dropped++;
		io->result = -ENOMEM;
		return;
	}
	skb_reserve(skb, NET_IP_ALIGN);
	skb_put_data(skb, io->in, io->len);
	skb->protocol = eth_type_trans(skb, fki_netdev);
	fki_netdev->stats.rx_packets++;
	fki_netdev->stats.rx_bytes += io->len;
	/* Legacy callback enters with IRQs masked. A landed worker already
	 * owns a sleepable Linux context. Preserve its interrupt state. */
	if (irqs_disabled()) {
		local_irq_enable();
		rx = netif_rx(skb);
		local_irq_disable();
	} else {
		rx = netif_rx(skb);
	}
	io->result = rx == NET_RX_SUCCESS ? (long)io->len : -ENOBUFS;
}

long fki_net_send(const void *frame, unsigned long len)
{
	struct fki_net_io io = { .in = frame, .len = len };
	int rc = fki_linux_runs(fki_net_send_body, &io);

	return rc ? rc : io.result;
}
FKI_EXPORT(fki_net_send);

static void fki_net_recv_body(void *p)
{
	struct fki_net_io *io = p;
	struct sk_buff *skb = skb_dequeue(&fki_net_rxq);

	io->result = 0;
	if (!skb)
		return;
	if (skb->len > io->len) {
		io->result = -EMSGSIZE;
	} else if (skb_copy_bits(skb, 0, io->out, skb->len) == 0) {
		io->result = skb->len;
	} else {
		io->result = -EIO;
	}
	dev_consume_skb_any(skb);
}

long fki_net_recv(void *buf, unsigned long len)
{
	struct fki_net_io io = { .out = buf, .len = len };
	int rc = fki_linux_runs(fki_net_recv_body, &io);

	return rc ? rc : io.result;
}
FKI_EXPORT(fki_net_recv);

#if defined(CONFIG_XNULINUX_FKI) && defined(CONFIG_X86_FKI_INTERVAL_ENTRY) && !defined(MODULE)
#include <asm/fki_task_mm.h>

/* Share the existing shutdown gate. The copy may wait for the gate,
 * then take interval_lock. Never hold either during a blocking service.
 * Quiesce releases the gate before waking or joining the worker. */
bool fki_bsp_copy_begin(void)
{
	mutex_lock(&fki_worker_gate);
	if (!fki_workers_open || fki_stopping || !fki_service_users) {
		mutex_unlock(&fki_worker_gate);
		return false;
	}
	return true;
}

void fki_bsp_copy_end(void)
{
	mutex_unlock(&fki_worker_gate);
}

/* Only Linux-owned bytes enter the existing AFK Ethernet queues.
 * Revocation cannot undo an accepted frame. It can veto copyout and
 * resume, and the worker cannot unpin the grant until the body returns. */
int fki_bsp_net(struct fki_task_mm *task, u64 epoch, u64 generation, u64 sequence,
		bool send, void *buffer, size_t length, long *result)
{
	struct fki_net_io io = { .in = buffer, .out = buffer, .len = length };
	int rc, done;

	if (!buffer || !result || !in_task() || !preemptible() ||
	    length > FKI_ABI9_SLOT_SIZE - 64)
		return -EINVAL;
	rc = fki_interval_check_service(task, epoch, generation, sequence);
	if (!rc)
		rc = fki_interval_begin_hostcall(&task->interval, epoch, sequence);
	if (rc)
		return rc;
	rc = fki_interval_check_service(task, epoch, generation, sequence);
	if (!rc) {
		if (send)
			fki_net_send_body(&io);
		else
			fki_net_recv_body(&io);
		rc = fki_interval_check_service(task, epoch, generation, sequence);
	}
	if (rc)
		fki_interval_revoke(&task->interval, epoch);
	done = fki_interval_complete_hostcall(&task->interval, epoch, sequence);
	if (!rc && !done)
		*result = io.result;
	return rc ? rc : done;
}
#endif

long fki_net_pending(void)
{
	return skb_queue_len_lockless(&fki_net_rxq);
}
FKI_EXPORT(fki_net_pending);

/* ---- host file backing store ---- */

/* Callers establish Linux context and own the buffers and handle for the
 * whole operation. Reject visibly unsleepable contexts before touching VFS. */
static bool fki_file_task_context(void)
{
	return in_task() && !in_atomic() && !irqs_disabled();
}

int fki_file_open_checked(const char *path, int writable, void **out, fki_u64 *size)
{
	struct file *f;

	if (size)
		*size = 0;
	if (!out)
		return -EINVAL;
	*out = NULL;
	if (!path || (writable != 0 && writable != 1))
		return -EINVAL;
	if (!fki_file_task_context())
		return -EPERM;
	f = filp_open(path, (writable ? O_RDWR : O_RDONLY) | O_LARGEFILE, 0);
	if (IS_ERR(f))
		return PTR_ERR(f);
	if (size)	/* the mapping's host: a block device's own size (a device node's inode says 0) */
		*size = i_size_read(f->f_mapping->host);
	*out = f;
	return 0;
}
FKI_EXPORT(fki_file_open_checked);

void *fki_file_open(const char *path, int writable, fki_u64 *size)
{
	fki_u64 bytes;
	void *file;

	if (fki_file_open_checked(path, !!writable, &file, size ? &bytes : NULL))
		return NULL;
	if (size)
		*size = bytes;
	return file;
}
FKI_EXPORT(fki_file_open);

static long fki_file_task_rw(void *file, fki_u64 offset, void *buffer, unsigned long length, int write)
{
	struct file *f = file;
	loff_t pos = offset;

	if (!fki_file_task_context())
		return -EPERM;
	if (write != 0 && write != 1)
		return -EINVAL;
	if (!f || !(f->f_mode & (write ? FMODE_WRITE : FMODE_READ)))
		return -EBADF;
	if (!buffer && length)
		return -EFAULT;
	if (!fki_io_range_ok(offset, length))
		return -EOVERFLOW;
	if (write)
		return kernel_write(f, buffer, length, &pos);
	return kernel_read(f, buffer, length, &pos);
}

static int fki_file_task_sync(void *file)
{
	if (!fki_file_task_context())
		return -EPERM;
	if (!file)
		return -EBADF;
	return vfs_fsync(file, 0);
}

#define FKI_FILE_CHUNK (256UL << 10)

static long fki_file_rw_body(void *file, int write, void *buf, unsigned long len, fki_u64 off);
struct fki_file_args { void *file; int write; void *buf; unsigned long len; fki_u64 off; long ret; };
static void fki_file_rw_thunk(void *p)
{
	struct fki_file_args *a = p;
	a->ret = fki_file_rw_body(a->file, a->write, a->buf, a->len, a->off);
}

long fki_file_rw(void *file, int write, void *buf, unsigned long len, fki_u64 off)
{
	struct fki_file_args a = { file, write, buf, len, off, -EIO };
	int rc;

	if (!file || (write && !(((struct file *)file)->f_mode & FMODE_WRITE)))
		return -EBADF;		/* (a file opened to read: kernel_write() says so with a WARN) */
	if (!fki_io_range_ok(off, len))
		return -EOVERFLOW;
	rc = fki_linux_runs(fki_file_rw_thunk, &a);
	return rc ? rc : a.ret;
}
FKI_EXPORT(fki_file_rw);

static long fki_file_rw_body(void *file, int write, void *buf, unsigned long len, fki_u64 off)
{
	unsigned long done = 0;
	long ret = 0;
	void *bounce;

	local_irq_enable();
	preempt_enable();
	bounce = kvmalloc(min(len, FKI_FILE_CHUNK), GFP_KERNEL);
	if (!bounce)
		ret = -ENOMEM;
	while (bounce && done < len) {
		unsigned long n = min(len - done, FKI_FILE_CHUNK);
		ssize_t r;

		if (write) {
			preempt_disable(); local_irq_disable();
			memcpy(bounce, (char *)buf + done, n);
			local_irq_enable(); preempt_enable();
		}
		r = fki_file_task_rw(file, off + done, bounce, n, write);
		if (!write && r > 0) {
			preempt_disable(); local_irq_disable();
			memcpy((char *)buf + done, bounce, r);
			local_irq_enable(); preempt_enable();
		}
		if (r < 0) {
			ret = r;
			break;
		}
		done += r;
		if ((unsigned long)r < n)
			break;
	}
	kvfree(bounce);
	preempt_disable();
	local_irq_disable();
	return ret < 0 && !done ? ret : (long)done;
}

/* The arguments are on the foreign stack: read before Linux runs and written after, with IRQs and preemption off. */
static void fki_file_sync_thunk(void *p)
{
	struct fki_file_args *a = p;
	struct file *f = a->file;
	long ret;

	local_irq_enable();
	preempt_enable();
	ret = fki_file_task_sync(f);
	preempt_disable();
	local_irq_disable();
	a->ret = ret;
}

long fki_file_sync(void *file)
{
	struct fki_file_args a = { .file = file, .ret = -EIO };
	int rc;

	if (!file)
		return -EBADF;
	rc = fki_linux_runs(fki_file_sync_thunk, &a);
	return rc ? rc : a.ret;
}
FKI_EXPORT(fki_file_sync);

long fki_file_pwrite(void *file, const void *buf, unsigned long len, fki_u64 off)
{
	return fki_file_task_rw(file, off, (void *)buf, len, 1);
}
FKI_EXPORT(fki_file_pwrite);

void fki_file_close(void *file)
{
	if (file)
		filp_close(file, NULL);
}
FKI_EXPORT(fki_file_close);

/* ---- module init / exit ---- */

/* The external lifecycle owner serializes prepare/publish/quiesce/release.
 * No services are admitted until strict architecture admission succeeds. */
static int fki_services_prepare(void)
{
	struct net_device *dev;
	int err, cpu;

	for_each_possible_cpu(cpu)
		INIT_CSD(per_cpu_ptr(&fki_kick_csd, cpu), fki_kick_fn, NULL);
	skb_queue_head_init(&fki_net_rxq);
	err = fki_chan_init();
	if (err) {
		pr_err("fki: no byte channels (%d)\n", err);
		return err;
	}
	err = fki_hostcall_init();
	if (err) {
		pr_err("fki: no /dev/xnu-hostcall (%d)\n", err);
		goto chan;
	}
	dev = alloc_etherdev(0);
	if (!dev) {
		err = -ENOMEM;
		goto host;
	}
	strscpy(dev->name, "xnu0", IFNAMSIZ);
	dev->netdev_ops = &fki_net_ops;
	eth_hw_addr_random(dev);
	dev->min_mtu = 68;
	dev->max_mtu = ETH_DATA_LEN;
	err = register_netdev(dev);
	if (err) {
		free_netdev(dev);
		goto host;
	}
	fki_netdev = dev;
	return 0;
host:
	pr_err("fki: no xnu0 link (%d)\n", err);
	fki_hostcall_exit();
chan:
	fki_chan_exit();
	skb_queue_purge(&fki_net_rxq);
	return err;
}

static void fki_services_publish(void)
{
	fki_kick_admission(true);
	WRITE_ONCE(fki_stopping, false);
	fki_chan_start();
	fki_hostcall_start();
	fki_net_admission(true);
	mutex_lock(&fki_worker_gate);
	fki_workers_open = true;
	mutex_unlock(&fki_worker_gate);
}

static void fki_services_quiesce(void)
{
	int cpu;

	mutex_lock(&fki_worker_gate);
	fki_workers_open = false;
	WRITE_ONCE(fki_stopping, true);
	mutex_unlock(&fki_worker_gate);
	fki_net_admission(false);
	fki_hostcall_stop();
	fki_chan_stop();
	/* Publish stop before looking for an idle sleeper. Kicks remain
	 * available for the external owner's cooperative CPU stop protocol. */
	smp_mb();
	for_each_possible_cpu(cpu)
		fki_idle_wake(cpu);

	/* Stop and wake the services before joining CPUs that may be using them.
	 * Their storage and kick support survive until fki_services_release(). */
	fki_arch_close();
}

static int fki_services_release(void)
{
	mutex_lock(&fki_worker_gate);
	if (fki_workers_open || fki_workers || fki_service_users) {
		mutex_unlock(&fki_worker_gate);
		return -EBUSY;
	}
	mutex_unlock(&fki_worker_gate);
#if defined(CONFIG_X86_FKI_INTERVAL) && !defined(MODULE)
	/* A detached worker can still own its clock or CPU slot after an
	 * incomplete drain. Preserve provider state for the exact retry.
	 */
	{
		int err = fki_x86_contig_retry();

		if (err)
			return err;
	}
#endif
	/* The owner has joined helpers and requested exit of the main CPU.
	 * Do not invoke this from an active foreign interval. */
	fki_arch_exit();
	fki_kick_admission(false);
	fki_kick_drain();
	if (fki_netdev) {
		unregister_netdev(fki_netdev);
		free_netdev(fki_netdev);
		fki_netdev = NULL;
	}
	fki_hostcall_exit();
	fki_chan_exit();
	skb_queue_purge(&fki_net_rxq);
	atomic_set(&fki_event_bits, 0);
	return 0;
}

#if defined(CONFIG_X86_FKI_INTERVAL) && !defined(MODULE)
/* Built-in module_exit does not run at shutdown. The blocking notifier
 * runs before device_shutdown and CPU teardown. Close admission, cancel
 * service waiters and join the bound submission while recall is available.
 * Leave open files and grant storage with their owners until final put.
 */
static DEFINE_MUTEX(fki_shutdown_lock);
static bool fki_shutdown_started;	/* one built-in lifetime, under fki_shutdown_lock */

static int fki_shutdown(struct notifier_block *nb, unsigned long action, void *data)
{
	mutex_lock(&fki_shutdown_lock);
	if (!fki_shutdown_started) {
		fki_shutdown_started = true;
		fki_services_quiesce();
		fki_kick_admission(false);
		fki_kick_drain();
	}
	mutex_unlock(&fki_shutdown_lock);
	return NOTIFY_DONE;
}

static struct notifier_block fki_reboot = {
	.notifier_call = fki_shutdown,
};
#endif

/*
 * The same order on both startup paths: architecture provider, services
 * prepared closed, provider started, services published. The Hosted module
 * runs it from insmod, the Fusion built-in provider as a device initcall.
 * Whatever a provider must do before publication, it does inside
 * fki_arch_start(): the service layer has no provider-specific step between
 * start and publication (FKI-ARCH-BOUNDARY.md).
 */
static int __init fki_init(void)
{
	int err = fki_arch_init();

	if (err)
		return err;
	err = fki_services_prepare();
	if (err) {
		/* Architecture initialization may own prepared threads even
		 * before services are published. Close before final release. */
		fki_arch_close();
		fki_arch_exit();
		return err;
	}
	err = fki_arch_start();
	if (err)
		goto quiesce;
#if defined(CONFIG_X86_FKI_INTERVAL) && !defined(MODULE)
	/* The blocking notifier runs under the reboot chain's read lock.
	 * Never take its write lock while holding fki_shutdown_lock. The
	 * architecture is started but admission stays closed until publish.
	 */
	err = register_reboot_notifier(&fki_reboot);
	if (err)
		goto quiesce;
	mutex_lock(&fki_shutdown_lock);
	if (fki_shutdown_started)
		err = -ESHUTDOWN;
	else
		fki_services_publish();
	mutex_unlock(&fki_shutdown_lock);
	if (err) {
		/* Shutdown won and already quiesced us. Drain callbacks
		 * outside the private lock before releasing closed services.
		 */
		WARN_ON(unregister_reboot_notifier(&fki_reboot));
		WARN_ON(fki_services_release());
		return err;
	}
#else
	fki_services_publish();
#endif
	return 0;
quiesce:
	fki_services_quiesce();
	WARN_ON(fki_services_release());
	return err;
}

static void __exit fki_exit(void)
{
	/* Module workers hold module references until their owner joins them,
	 * so none is left here. Built-in shutdown remains an external
	 * serialized owner contract. */
	fki_services_quiesce();
	WARN_ON(fki_services_release());
}

module_init(fki_init);
module_exit(fki_exit);

MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("Foreign kernel interface v" __stringify(FKI_VERSION));
