// SPDX-License-Identifier: GPL-2.0-only
/*
 * Host calls: a message channel from the foreign kernel to a Linux user process (a host service such as the DRM bridge,
 * gpu/xnu-drm/xnudrmd). The foreign kernel calls fki_hostcall() with a request; the service reads it from
 * /dev/xnu-hostcall, does the work with ordinary system calls and writes the reply back. fki only moves bytes: the
 * message format belongs to the two ends.
 *
 * One call at a time. The calling foreign CPU is blocked in the call and deaf to the other foreign CPUs' interrupts, so
 * a call with no service to answer it fails at once (-ENODEV), not after HC_TIMEOUT: the other CPUs would time out
 * waiting on that one (an XNU panic). The service also asks fki to translate its own mappings into physical addresses
 * (XNU_HOSTCALL_XLATE), so the foreign kernel can map the same pages. Pages nothing else holds in place (shared memory,
 * not a driver's buffer) it pins first (XNU_HOSTCALL_PIN), until XNU_HOSTCALL_UNPIN or its close; a device mapping
 * (VM_IO, VM_PFNMAP) has no pages to pin and is refused with -EOPNOTSUPP.
 *
 * The other way round, the service maps pages of the foreign kernel that a request names by physical address
 * (XNU_HOSTCALL_FOREIGN): it gets a file whose mmap() is those pages, in order, as pages a driver can pin (a GPU that
 * imports the mapping). On x86 each range must carry the active generation and a trusted runtime data lease;
 * existing fd/VMA references must drain before reuse.
 * XNU_HOSTCALL_FOREIGN_HELD says whether the host still holds any of such pages; the foreign kernel reuses them after.
 *
 * XNULINUX x86_64: the memory ioctls (XLATE, PIN/UNPIN, FOREIGN, FOREIGN_HELD) stay refused with -EOPNOTSUPP until the
 * memory provider and its consumer lifetime are qualified (hc_memory_ready); the request/reply protocol does not depend
 * on them. Lifecycle, shared by the Hosted module and the Fusion built-in provider: fki_hostcall_init() registers the
 * device closed; fki_hostcall_start() admits opens and calls; fki_hostcall_stop() cancels the call in flight
 * (-ESHUTDOWN) and refuses new ones; fki_hostcall_exit() frees the slot after the last service file is released.
 */
#include "fki.h"
#include "fki_internal.h"
#if defined(CONFIG_X86_FKI_INTERVAL) && !defined(MODULE)
#include <asm/fki_task_mm.h>
#endif
#include "fki_foreign_wire.h"
#include <linux/anon_inodes.h>
#include <linux/fs.h>
#include <linux/io.h>
#include <linux/miscdevice.h>
#include <linux/mm.h>
#include <linux/module.h>
#include <linux/mutex.h>
#include <linux/sched.h>
#include <linux/slab.h>
#include <linux/uaccess.h>
#include <linux/version.h>
#include <linux/vmalloc.h>
#include <linux/wait.h>

#define HC_MAX ((8UL << 20) + 4096)	/* largest request or reply: the DRM bridge's 8 MiB of payload and its header */
#define HC_TIMEOUT (120 * HZ)		/* a service that does not answer: the call fails */

struct xnu_hostcall_xlate {
	__u64 va, len;			/* a range of the caller's address space, 4 KiB aligned */
	__u64 out;			/* user pointer: one __u64 physical address per 4 KiB page */
	__u64 max;			/* entries at out */
};
#define XNU_HOSTCALL_XLATE _IOWR('X', 1, struct xnu_hostcall_xlate)
struct xnu_hostcall_range {
	__u64 va, len;			/* 4 KiB aligned; UNPIN: the va of a PIN (len unused) */
};
#define XNU_HOSTCALL_PIN _IOW('X', 2, struct xnu_hostcall_range)
#define XNU_HOSTCALL_UNPIN _IOW('X', 3, struct xnu_hostcall_range)
#define HC_PIN_MAX ((1UL << 30) >> PAGE_SHIFT)
struct hc_pin { struct list_head link; unsigned long va, n; struct page **pages; };
struct hc_file {
	struct mutex lock;
	struct list_head pins;
#if defined(CONFIG_XNULINUX_FKI) && defined(CONFIG_X86_FKI_INTERVAL_ENTRY) && !defined(MODULE)
	u64 bsp_grant;	/* zero until a BSP request uses this open file */
#endif
};

static DECLARE_WAIT_QUEUE_HEAD(hc_req_wait);
static DECLARE_WAIT_QUEUE_HEAD(hc_done_wait);
static DEFINE_SPINLOCK(hc_lock);
static void *hc_buf;			/* request, then reply */
static unsigned long hc_len;
static u64 hc_seq;			/* the call in flight (0: none) */
static int hc_state;			/* 0 idle, 1 request waiting, 2 read by the service, 3 replied */
static long hc_result;
static int hc_open;			/* the service's opens of /dev/xnu-hostcall (0: no service, calls fail at once) */
static bool hc_ready;			/* admitted by the service owner: start .. stop */
static int hc_cancel;			/* the call in flight ends with this errno (sticky for that call; under hc_lock) */
static struct fki_hostcall_scope *hc_active_scope;	/* protected by hc_lock */
static DECLARE_WAIT_QUEUE_HEAD(hc_drain_wait);	/* the last service file released */
static int hc_copying;			/* file operation for hc_seq, protected by hc_lock */
#if defined(CONFIG_XNULINUX_FKI) && defined(CONFIG_X86_FKI_INTERVAL_ENTRY) && !defined(MODULE)
static struct fki_hostcall_scope *hc_bsp_scope;	/* protected by hc_lock */
/* One synchronous BSP worker. The allocator never reuses a grant number.
 * The transport sequence names one RPC, not the daemon's disk lifetime.
 * Account open files separately from those still eligible for service.
 */
static u64 hc_bsp_request, hc_bsp_grant, hc_bsp_ended;
static int hc_bound, hc_retired;

static bool hc_file_retired(struct file *file)
{
	struct hc_file *hf = file->private_data;
	u64 grant = READ_ONCE(hf->bsp_grant);

	return grant && grant != READ_ONCE(hc_bsp_grant);
}

/* Under hc_lock before dropping it for a potentially delayed user copy.
 * An aborted copy might already have exposed bytes to this process. */
static void hc_bind_file(struct file *file)
{
	struct hc_file *hf = file->private_data;

	if (hc_bsp_scope && hc_active_scope == hc_bsp_scope && !hf->bsp_grant) {
		/* Bind only after the interval has accepted and published
		 * this request. A refused submission cannot change owners. */
		WRITE_ONCE(hc_bsp_grant, hc_bsp_request);
		WRITE_ONCE(hf->bsp_grant, hc_bsp_grant);
		hc_bound++;
	}
}

/* XNULINUX 2026-12-12. One service owns md0, its volatile overlay
 * and display for the BSP grant. The first read binds the open file
 * before copying. Losing that file must not substitute a new service.
 * These checks run under hc_lock. Other scopes keep multi-open RPC. */
static bool hc_wrong_reader(struct file *f)
{
	struct hc_file *hf = f->private_data;

	return hc_bsp_scope && hc_active_scope == hc_bsp_scope &&
		hc_bsp_grant && hf->bsp_grant != hc_bsp_grant;
}

static bool hc_reader_lost(struct fki_hostcall_scope *scope)
{
	return scope && scope == hc_bsp_scope && hc_bsp_grant && !hc_bound;
}

static bool hc_has_reader(void)
{
	return hc_open != hc_retired;
}
#else
static inline bool hc_file_retired(struct file *file) { return false; }
static inline void hc_bind_file(struct file *file) {}
static inline bool hc_wrong_reader(struct file *f) { return false; }
static inline bool hc_reader_lost(struct fki_hostcall_scope *scope) { return false; }
static inline bool hc_has_reader(void) { return hc_open != 0; }
#endif

struct hc_call {
	const void *req;
	unsigned long len;
	void *reply;
	unsigned long max;
	struct fki_hostcall_scope *scope;
	long result;
};
static DEFINE_MUTEX(hc_mutex);		/* one call at a time through the single slot (several CPUs may call) */

/* Caller holds hc_lock. A completed reply has already won the race; the first reason given is kept. */
static void hc_cancel_locked(int err)
{
	if (hc_state && hc_state != 3 && !hc_cancel)
		hc_cancel = err;
}

void fki_hostcall_cancel_scope(struct fki_hostcall_scope *scope)
{
	if (!scope)
		return;
	spin_lock(&hc_lock);
	WRITE_ONCE(scope->stopped, 1);
	if (hc_active_scope == scope)
		hc_cancel_locked(-ESHUTDOWN);
	spin_unlock(&hc_lock);
	wake_up_all(&hc_done_wait);
}
FKI_EXPORT(fki_hostcall_cancel_scope);

/* A caller waiting for another owner's slot must be able to leave on stop. */
static int hc_task_lock_slot(struct fki_hostcall_scope *scope)
{
	if (!scope) {
		mutex_lock(&hc_mutex);
		return 0;
	}
	for (;;) {
		if (READ_ONCE(scope->stopped) || !READ_ONCE(hc_ready))
			return -ESHUTDOWN;
		if (mutex_trylock(&hc_mutex))
			return 0;
		wait_event(hc_done_wait, READ_ONCE(scope->stopped) ||
			   !READ_ONCE(hc_ready) || !mutex_is_locked(&hc_mutex));
	}
}

static void hc_task_unlock_slot(void)
{
	mutex_unlock(&hc_mutex);
	wake_up_all(&hc_done_wait);
}

/* hc_mutex owns the slot and its Linux buffer until the caller consumes the reply. */
static long hc_task_reserve_locked(struct fki_hostcall_scope *scope, unsigned long len)
{
	long r;

	spin_lock(&hc_lock);
	/* hc_mutex serializes producers. An operation still attached to
	 * a live sequence must never share its slot with a second call.
	 */
	r = !hc_ready || (scope && scope->stopped) || hc_reader_lost(scope) ? -ESHUTDOWN :
		!hc_has_reader() ? -ENODEV : hc_copying ? -EBUSY : 0;
	spin_unlock(&hc_lock);
	if (r)
		return r;
	if (len > HC_MAX)
		return -EMSGSIZE;
	if (!hc_buf)
		hc_buf = kvmalloc(HC_MAX, GFP_KERNEL);
	return hc_buf ? 0 : -ENOMEM;
}

/* Sleepable Linux task only. The validated request is already in hc_buf.
 * Stop, close or timeout detaches the file operation under hc_lock. */
static long hc_task_exchange_locked(struct fki_hostcall_scope *scope, unsigned long len)
{
	static u64 seq;
	long r;

	spin_lock(&hc_lock);
	r = !hc_ready || (scope && scope->stopped) || hc_reader_lost(scope) ? -ESHUTDOWN :
		!hc_has_reader() ? -ENODEV : seq == U64_MAX ? -EOVERFLOW : 0;
	if (r) {
		spin_unlock(&hc_lock);
		return r;
	}
	hc_cancel = 0;
	hc_len = len;
	hc_seq = ++seq;
	hc_active_scope = scope;
	hc_state = 1;
	spin_unlock(&hc_lock);
	wake_up_interruptible(&hc_req_wait);
	wait_event_timeout(hc_done_wait, READ_ONCE(hc_state) == 3 || READ_ONCE(hc_cancel), HC_TIMEOUT);
	spin_lock(&hc_lock);
	hc_cancel_locked(-ETIMEDOUT);
	/* Every service access to hc_buf holds hc_lock and checks hc_seq.
	 * A faulting user copy now owns only its private bytes. Invalidate
	 * this sequence before a new producer can touch the shared slot.
	 */
	hc_copying = 0;
	if (hc_cancel || hc_state != 3)
		r = hc_cancel ? hc_cancel : -EIO;
	else
		r = hc_result < 0 ? hc_result : (long)hc_len;
	hc_state = 0;
	hc_seq = 0;
	hc_active_scope = NULL;
	hc_cancel = 0;
	spin_unlock(&hc_lock);
	return r;
}

#if defined(CONFIG_X86_FKI_INTERVAL) && !defined(MODULE)
/*
 * Complete the byte-message part of linux64 ABI 9 call 830. All buffers are
 * Linux staging owned by the synchronous caller. Only a restored owner may
 * claim this request. Guest addresses are never accepted by this interface.
 * The private arch return path must admit the generation and exit sequence.
 */
int fki_interval_rpc(struct fki_task_mm *task, u64 epoch, u64 map_generation, u64 sequence,
		     struct fki_hostcall_scope *scope, const void *request,
		     size_t length, void *reply, size_t capacity, long *wire_result)
{
	bool locked = false;
	long result;
	int service_rc, rc;

	if (!scope || !wire_result)
		return -EINVAL;
	service_rc = fki_interval_check_service(task, epoch, map_generation, sequence);
	if (service_rc)
		return service_rc;
	rc = fki_interval_begin_hostcall(&task->interval, epoch, sequence);
	if (rc)
		return rc;

	if ((length && !request) || (capacity && !reply)) {
		result = -EFAULT;
	} else if (length > HC_MAX) {
		result = -EMSGSIZE;
	} else {
		result = hc_task_lock_slot(scope);
		if (!result) {
			locked = true;
			result = hc_task_reserve_locked(scope, length);
			if (!result) {
				if (length)
					memcpy(hc_buf, request, length);
				/* Slot contention and buffer allocation may sleep. */
				service_rc = fki_interval_check_service(task, epoch,
									map_generation, sequence);
				if (!service_rc)
					result = hc_task_exchange_locked(scope, length);
				if (result >= 0 && (size_t)result > capacity)
					result = -EMSGSIZE;
			}
		}
	}

	/* A canceled transport cannot grant a continuation. The scope owner
	 * keeps it alive through this call and cancels it when draining I/O. */
	if (!service_rc)
		service_rc = fki_interval_check_service(task, epoch, map_generation, sequence);
	if (service_rc || result == -ESHUTDOWN || READ_ONCE(scope->stopped))
		fki_interval_revoke(&task->interval, epoch);
	rc = fki_interval_complete_hostcall(&task->interval, epoch, sequence);
	if (service_rc && (!rc || rc == -ECANCELED))
		rc = service_rc;
	if (!rc) {
		/* hc_mutex keeps the reply stable until this task has copied it. */
		if (result > 0)
			memcpy(reply, hc_buf, (size_t)result);
		*wire_result = result;
	}
	if (locked)
		hc_task_unlock_slot();
	return rc;
}
#endif

#if defined(CONFIG_XNULINUX_FKI) && defined(CONFIG_X86_FKI_INTERVAL_ENTRY) && !defined(MODULE)
/* There is one synchronous first worker. The scope is live from before
 * admission through slot release, including while waiting for hc_mutex.
 * hc_lock serializes removal with cancellation (also MM notifier revoke).
 * Neither this registration nor the transport contains a guest address. */
static struct fki_interval *hc_bsp_owner;
static u64 hc_bsp_epoch;

void fki_interval_rpc_stop(struct fki_interval *handle, u64 epoch)
{
	bool stopped = false;

	spin_lock(&hc_lock);
	if (hc_bsp_scope && hc_bsp_owner == handle && hc_bsp_epoch == epoch) {
		WRITE_ONCE(hc_bsp_scope->stopped, 1);
		if (hc_active_scope == hc_bsp_scope)
			hc_cancel_locked(-ESHUTDOWN);
		stopped = true;
	}
	spin_unlock(&hc_lock);
	if (stopped)
		wake_up_all(&hc_done_wait);
}

int fki_bsp_rpc(struct fki_task_mm *task, u64 epoch, u64 generation, u64 sequence,
		const void *request, size_t length, void *reply, size_t capacity, long *result)
{
	struct fki_hostcall_scope scope = {};
	int rc;

	if (!task || !epoch || !generation || !sequence)
		return -EINVAL;
	spin_lock(&hc_lock);
	if (hc_bsp_scope) {
		spin_unlock(&hc_lock);
		return -EBUSY;
	}
	if (generation <= hc_bsp_ended || (hc_bsp_grant && hc_bsp_grant != generation)) {
		spin_unlock(&hc_lock);
		return -ESTALE;
	}
	hc_bsp_request = generation;
	hc_bsp_owner = &task->interval;
	hc_bsp_epoch = epoch;
	hc_bsp_scope = &scope;
	spin_unlock(&hc_lock);
	rc = fki_interval_rpc(task, epoch, generation, sequence, &scope, request, length,
			      reply, capacity, result);
	spin_lock(&hc_lock);
	hc_bsp_scope = NULL;
	hc_bsp_owner = NULL;
	hc_bsp_epoch = 0;
	if (scope.stopped && !rc)
		rc = -ECANCELED;
	spin_unlock(&hc_lock);
	return rc;
}

/* The sole BSP worker calls this after its last synchronous RPC, even
 * on a failed run. Never wait for a userspace file or close global
 * services here. An old file still participates in final VFS drain. */
int fki_bsp_rpc_retire(u64 generation)
{
	int rc = 0;

	spin_lock(&hc_lock);
	if (!generation || generation <= hc_bsp_ended ||
	    (hc_bsp_grant && hc_bsp_grant != generation)) {
		rc = -ESTALE;
		goto out;
	}
	if (hc_bsp_scope || hc_bsp_owner || hc_bsp_epoch || (!hc_bsp_grant && hc_bound)) {
		rc = -EBUSY;
		goto out;
	}
	/* An early exit can have no RPC at all. Retire that generation
	 * too, without waiting for or touching an unrelated reader. */
	if (!hc_bsp_grant) {
		hc_bsp_ended = generation;
		goto out;
	}
	hc_bsp_ended = generation;
	hc_retired += hc_bound;
	hc_bound = 0;
	WRITE_ONCE(hc_bsp_grant, 0);
	if (!hc_has_reader())
		hc_cancel_locked(-ENODEV);
	spin_unlock(&hc_lock);
	wake_up_interruptible_all(&hc_req_wait);
	wake_up_all(&hc_done_wait);
	return 0;
out:
	spin_unlock(&hc_lock);
	return rc;
}

/* Admission snapshot only. Binding still occurs on the first accepted
 * read. The ordinary scope and reader-loss checks remain authoritative. */
int fki_bsp_rpc_ready(u64 generation)
{
	int rc = 0;

	spin_lock(&hc_lock);
	if (!hc_ready || !hc_has_reader())
		rc = -ENODEV;
	else if (hc_open - hc_retired != 1 || hc_bsp_grant || hc_bound ||
		 hc_bsp_scope || hc_bsp_owner || hc_bsp_epoch || hc_state || hc_active_scope)
		rc = -EBUSY;
	else if (!generation || generation <= hc_bsp_ended)
		rc = -ESTALE;
	spin_unlock(&hc_lock);
	return rc;
}
#endif

static void hc_call_body(void *p)
{
	struct hc_call *c = p;
	struct fki_hostcall_scope *scope = c->scope;
	long r;

	local_irq_enable();
	preempt_enable();
	r = hc_task_lock_slot(scope);
	if (r)
		goto out;
	r = hc_task_reserve_locked(scope, c->len);
	if (!r) {
		preempt_disable(); local_irq_disable();
		if (c->len)
			memcpy(hc_buf, c->req, c->len);
		local_irq_enable(); preempt_enable();
		r = hc_task_exchange_locked(scope, c->len);
	}
	/* Publish a complete reply only. An oversized reply returns an errno
	 * to the ABI 9 caller and leaves the caller's output buffer untouched. */
	if (r >= 0 && (unsigned long)r > c->max)
		r = -EMSGSIZE;
	if (r > 0) {
		preempt_disable(); local_irq_disable();
		memcpy(c->reply, hc_buf, (size_t)r);
		local_irq_enable(); preempt_enable();
	}
	hc_task_unlock_slot();
out:
	preempt_disable();
	local_irq_disable();
	c->result = r;
}

/*
 * From inside fki_enter(): send len bytes at req to the service and wait for its reply (at most max bytes into reply).
 * Returns the reply's length, -EMSGSIZE when it does not fit, -ETIMEDOUT when no service answered in time, -ENODEV
 * when there is no service or it closed with the call unanswered, -ESHUTDOWN when fki is not started or is stopping,
 * or the execution provider's refusal to run Linux.
 */
long fki_hostcall_scoped(struct fki_hostcall_scope *scope, const void *req, unsigned long len,
			 void *reply, unsigned long max)
{
	struct hc_call c = { .req = req, .len = len, .reply = reply, .max = max,
			     .scope = scope, .result = -EIO };
	int rc = fki_linux_runs_ext(hc_call_body, &c);

	return rc ? rc : c.result;
}
FKI_EXPORT(fki_hostcall_scoped);

long fki_hostcall(const void *req, unsigned long len, void *reply, unsigned long max)
{
	return fki_hostcall_scoped(NULL, req, len, reply, max);
}
FKI_EXPORT(fki_hostcall);

/*
 * No uaccess under hc_lock, no slot pointer across uaccess. In particular
 * a blocked read or write must not pin a canceled loader or BSP interval.
 * The VFS keeps the file live. Only the current sequence can touch hc_buf.
 * A canceled read may have exposed some request bytes to the daemon.
 */
static int hc_copy_payload(u64 seq, char __user *out, const char __user *in, size_t len)
{
	size_t pos, chunk;
	void *page;
	int err = 0;

	if (!len)
		return 0;
	page = kmalloc(min_t(size_t, len, PAGE_SIZE), GFP_KERNEL_ACCOUNT);
	if (!page)
		return -ENOMEM;
	for (pos = 0; pos < len; pos += chunk) {
		chunk = min_t(size_t, len - pos, PAGE_SIZE);
		if (in && copy_from_user(page, in + pos, chunk)) {
			err = -EFAULT;
			break;
		}
		spin_lock(&hc_lock);
		if (seq != hc_seq || !hc_copying || hc_state != 2)
			err = -ESTALE;
		else if (hc_cancel)
			err = hc_cancel;
		else if (in)
			memcpy((char *)hc_buf + pos, page, chunk);
		else
			memcpy(page, (char *)hc_buf + pos, chunk);
		spin_unlock(&hc_lock);
		if (err)
			break;
		if (out && copy_to_user(out + pos, page, chunk)) {
			err = -EFAULT;
			break;
		}
	}
	kfree(page);
	return err;
}

/* The service: read() the next request, prefixed with its 8-byte sequence number. */
static ssize_t hc_read(struct file *f, char __user *buf, size_t n, loff_t *off)
{
	unsigned long len;
	u64 seq;
	int err = 0;

	for (;;) {
		spin_lock(&hc_lock);
		if (!hc_ready || hc_file_retired(f)) {
			spin_unlock(&hc_lock);
			return -ESHUTDOWN;
		}
		if (hc_state == 1 && !hc_cancel)
			break;
		spin_unlock(&hc_lock);
		if (f->f_flags & O_NONBLOCK)
			return -EAGAIN;
		err = wait_event_interruptible(hc_req_wait,
				!READ_ONCE(hc_ready) || hc_file_retired(f) ||
				(READ_ONCE(hc_state) == 1 && !READ_ONCE(hc_cancel)));
		if (err)
			return err;
	}
	/* Leave a request queued for its owner. */
	if (hc_wrong_reader(f)) {
		spin_unlock(&hc_lock);
		return -EBUSY;
	}
	if (n < 8 + hc_len) {
		spin_unlock(&hc_lock);
		return -EMSGSIZE;	/* the next read can retry with room */
	}
	hc_state = 2;
	seq = hc_seq;
	len = hc_len;
	hc_bind_file(f);
	hc_copying = 1;
	spin_unlock(&hc_lock);
	err = copy_to_user(buf, &seq, 8) ? -EFAULT : hc_copy_payload(seq, buf + 8, NULL, len);
	spin_lock(&hc_lock);
	if (seq != hc_seq) {
		err = -ESTALE;		/* leave a new owner's copy alone */
	} else {
		hc_copying = 0;
		if (hc_cancel)
			err = hc_cancel;
		else if (err)
			hc_state = 1;	/* retry the same undelivered request */
	}
	spin_unlock(&hc_lock);
	wake_up(&hc_done_wait);
	if (err)
		wake_up_interruptible(&hc_req_wait);
	return err ? err : 8 + len;
}

/* The service: write() the reply, prefixed with the request's sequence number. */
static ssize_t hc_write(struct file *f, const char __user *buf, size_t n, loff_t *off)
{
	u64 seq;
	int err = 0;

	if (n < 8 || n - 8 > HC_MAX)
		return -EINVAL;
	if (copy_from_user(&seq, buf, 8))
		return -EFAULT;
	spin_lock(&hc_lock);
	if (!hc_ready || hc_file_retired(f)) {
		spin_unlock(&hc_lock);
		return -ESHUTDOWN;
	}
	if (hc_cancel || hc_state != 2 || seq != hc_seq || hc_copying || hc_wrong_reader(f)) {
		spin_unlock(&hc_lock);
		return -ESTALE;		/* the call timed out meanwhile */
	}
	hc_bind_file(f);
	hc_copying = 1;
	spin_unlock(&hc_lock);
	err = hc_copy_payload(seq, NULL, buf + 8, n - 8);
	spin_lock(&hc_lock);
	if (seq != hc_seq) {
		err = -ESTALE;		/* leave a new owner's copy alone */
	} else {
		hc_copying = 0;
		if (hc_cancel)
			err = hc_cancel;
	}
	if (!err) {
		hc_len = n - 8;
		hc_result = 0;
		hc_state = 3;
	}
	spin_unlock(&hc_lock);
	wake_up(&hc_done_wait);
	return err ? err : n;
}

/*
 * The page frame behind va in a device mapping (VM_IO, VM_PFNMAP), with mmap_lock held. The kernel's call for it changed
 * within the kernels of one Ubuntu release (24.04: 6.8, then 6.11, 6.14, 6.17 and 7.0 as HWE kernels): follow_pfn() up
 * to 6.11, follow_pfnmap_start() from 6.12 (6.14 has no follow_pfn() any more).
 */
static int hc_device_pfn(struct vm_area_struct *vma, unsigned long va, unsigned long *pfn)
{
#if LINUX_VERSION_CODE >= KERNEL_VERSION(6, 12, 0)
	struct follow_pfnmap_args args = { .vma = vma, .address = va };
	int err = follow_pfnmap_start(&args);

	if (err)
		return err;
	*pfn = args.pfn;
	follow_pfnmap_end(&args);
	return 0;
#else
	return follow_pfn(vma, va, pfn);
#endif
}

static long hc_xlate_one(struct mm_struct *mm, unsigned long va, u64 *pa)
{
	struct vm_area_struct *vma = vma_lookup(mm, va);
	struct page *pg;

	if (!vma)
		return -EFAULT;
	if (vma->vm_flags & (VM_IO | VM_PFNMAP)) {
		unsigned long pfn;
		int err = hc_device_pfn(vma, va, &pfn);

		if (err)
			return err;
		*pa = (u64)pfn << PAGE_SHIFT;
		return 0;
	}
	if (get_user_pages_remote(mm, va, 1, FOLL_WRITE, &pg, NULL) != 1)
		return -EFAULT;
	*pa = page_to_phys(pg);
	put_page(pg);		/* the mapping's owner (a GEM object) keeps the page */
	return 0;
}

static long hc_xlate(struct xnu_hostcall_xlate __user *ua)
{
	struct xnu_hostcall_xlate a;
	struct mm_struct *mm = current->mm;
	unsigned long i, k, n;
	u64 pa[64];
	long err = 0;

	if (copy_from_user(&a, ua, sizeof(a)))
		return -EFAULT;
	if (((a.va | a.len) & (PAGE_SIZE - 1)) || a.va + a.len < a.va)
		return -EINVAL;
	n = a.len >> PAGE_SHIFT;
	if (n > a.max)
		return -E2BIG;
	/*
	 * The answers leave with mmap_lock released: writing one may fault (an output array not in memory yet), the fault
	 * takes mmap_lock again, and behind another thread that waits to write-lock it (an mmap()) that never returns.
	 */
	for (i = 0; i < n && !err; i += k) {
		mmap_read_lock(mm);
		for (k = 0; k < ARRAY_SIZE(pa) && i + k < n && !err; k++)
			err = hc_xlate_one(mm, a.va + ((i + k) << PAGE_SHIFT), &pa[k]);
		mmap_read_unlock(mm);
		if (!err && copy_to_user((u64 __user *)a.out + i, pa, k * sizeof(*pa)))
			err = -EFAULT;
	}
	return err;
}

static void hc_pin_free(struct hc_pin *p)
{
	unpin_user_pages_dirty_lock(p->pages, p->n, true);	/* the foreign kernel wrote them through its own mappings */
	kvfree(p->pages);
	kfree(p);
}

/* 1 when any part of the range is a device mapping or not mapped at all (the pin then fails by itself) */
static int hc_range_is_device(unsigned long va, unsigned long len)
{
	struct mm_struct *mm = current->mm;
	struct vm_area_struct *vma;
	unsigned long at = va;
	int dev = 0;

	mmap_read_lock(mm);
	while (at < va + len) {
		vma = vma_lookup(mm, at);
		if (!vma)
			break;
		if (vma->vm_flags & (VM_IO | VM_PFNMAP)) {
			dev = 1;
			break;
		}
		at = vma->vm_end;
	}
	mmap_read_unlock(mm);
	return dev;
}

static long hc_pin(struct hc_file *hf, unsigned int cmd, struct xnu_hostcall_range __user *ua)
{
	struct xnu_hostcall_range a;
	struct hc_pin *p, *found = NULL;
	long got;

	if (copy_from_user(&a, ua, sizeof(a)))
		return -EFAULT;
	if (cmd == XNU_HOSTCALL_UNPIN) {
		mutex_lock(&hf->lock);
		list_for_each_entry(p, &hf->pins, link)
			if (p->va == a.va) {
				found = p;
				list_del(&p->link);
				break;
			}
		mutex_unlock(&hf->lock);
		if (!found)
			return -ENOENT;
		hc_pin_free(found);
		return 0;
	}
	if (((a.va | a.len) & (PAGE_SIZE - 1)) || !a.len || (a.len >> PAGE_SHIFT) > HC_PIN_MAX)
		return -EINVAL;
	if (a.va + a.len < a.va)
		return -EINVAL;
	if (hc_range_is_device(a.va, a.len))
		return -EOPNOTSUPP;
	p = kzalloc(sizeof(*p), GFP_KERNEL);
	if (!p)
		return -ENOMEM;
	p->va = a.va;
	p->n = a.len >> PAGE_SHIFT;
	p->pages = kvmalloc_array(p->n, sizeof(*p->pages), GFP_KERNEL);
	if (!p->pages) {
		kfree(p);
		return -ENOMEM;
	}
	got = pin_user_pages_fast(p->va, p->n, FOLL_WRITE | FOLL_LONGTERM, p->pages);
	if (got != p->n) {
		if (got > 0)
			unpin_user_pages(p->pages, got);
		kvfree(p->pages);
		kfree(p);
		return got < 0 ? got : -EFAULT;
	}
	mutex_lock(&hf->lock);
	list_add(&p->link, &hf->pins);
	mutex_unlock(&hf->lock);
	return 0;
}

/* Staged service integration only: physical identity publication remains
 * held until the actual AFK resource/consumer lifetime is qualified. */
static const bool hc_memory_ready = false;
/*
 * ABI note: the upstream foreign-page requests are XNU_HOSTCALL_FOREIGN(_HELD), _IOW('X', 4/5) of a 16-byte
 * struct xnu_hostcall_foreign (xnudrmd's). The x86 memory provider's FKI_FOREIGN_EXPORT/HELD (fki_foreign_wire.h)
 * share 'X' 4/5 with a 24-byte struct, so their numbers differ: while the hold is in force every request is
 * -EOPNOTSUPP, and when the memory provider is qualified the upstream numbers answer -ENOTTY unless that review
 * maps them. That choice belongs to the memory review, not to this file.
 */
static long hc_ioctl(struct file *f, unsigned int cmd, unsigned long arg)
{
	if (!READ_ONCE(hc_ready))
		return -ESHUTDOWN;
	if (!hc_memory_ready)
		return -EOPNOTSUPP;
	if (cmd == FKI_FOREIGN_EXPORT || cmd == FKI_FOREIGN_HELD)
		return fki_foreign_ioctl(cmd, arg);
	if (cmd == XNU_HOSTCALL_XLATE)
		return hc_xlate((struct xnu_hostcall_xlate __user *)arg);
	if (cmd == XNU_HOSTCALL_PIN || cmd == XNU_HOSTCALL_UNPIN)
		return hc_pin(f->private_data, cmd, (struct xnu_hostcall_range __user *)arg);
	return -ENOTTY;
}

static int hc_dev_open(struct inode *i, struct file *f)
{
	struct hc_file *hf = kzalloc(sizeof(*hf), GFP_KERNEL);

	if (!hf)
		return -ENOMEM;
	mutex_init(&hf->lock);
	INIT_LIST_HEAD(&hf->pins);
	spin_lock(&hc_lock);
	if (!hc_ready) {
		spin_unlock(&hc_lock);
		kfree(hf);
		return -ESHUTDOWN;
	}
	f->private_data = hf;
	hc_open++;
	spin_unlock(&hc_lock);
	return stream_open(i, f);
}

static int hc_dev_release(struct inode *i, struct file *f)
{
	struct hc_file *hf = f->private_data;
	struct hc_pin *p, *next;

	list_for_each_entry_safe(p, next, &hf->pins, link)
		hc_pin_free(p);
	spin_lock(&hc_lock);
#if defined(CONFIG_XNULINUX_FKI) && defined(CONFIG_X86_FKI_INTERVAL_ENTRY) && !defined(MODULE)
	if (hc_file_retired(f))
		hc_retired--;
	else if (hf->bsp_grant) {
		hc_bound--;
		if (hc_reader_lost(hc_active_scope))
			hc_cancel_locked(-ESHUTDOWN);
	}
#endif
	hc_open--;
	if (!hc_has_reader())
		hc_cancel_locked(-ENODEV);
	spin_unlock(&hc_lock);
	kfree(hf);
	wake_up_all(&hc_drain_wait);
	wake_up(&hc_done_wait);		/* a call waiting on this service fails now */
	return 0;
}

static const struct file_operations hc_fops = {
	.owner = THIS_MODULE,
	.open = hc_dev_open,
	.release = hc_dev_release,
	.read = hc_read,
	.write = hc_write,
	.unlocked_ioctl = hc_ioctl,
};

static struct miscdevice hc_dev = {
	.minor = MISC_DYNAMIC_MINOR,
	.name = "xnu-hostcall",
	.fops = &hc_fops,
	.mode = 0600,
};

/* Registers the device closed: no open or call is admitted before fki_hostcall_start(). */
int fki_hostcall_init(void)
{
	return misc_register(&hc_dev);
}

/* External serialized lifecycle owner; no restart before a complete exit. */
void fki_hostcall_start(void)
{
	spin_lock(&hc_lock);
	hc_ready = true;
	spin_unlock(&hc_lock);
}

/* Cancels the call in flight (-ESHUTDOWN) and refuses new calls, reads, writes and opens; idempotent. */
void fki_hostcall_stop(void)
{
	spin_lock(&hc_lock);
	hc_ready = false;
	hc_cancel_locked(-ESHUTDOWN);
	spin_unlock(&hc_lock);
	wake_up_interruptible(&hc_req_wait);
	wake_up_all(&hc_done_wait);
}

/*
 * Stop first, then the owner drains foreign execution and prevents new foreign entries; only then this final release.
 * The slot is freed after the last service file is released, under the call mutex (no call can hold it any more).
 */
void fki_hostcall_exit(void)
{
	fki_hostcall_stop();
	misc_deregister(&hc_dev);
	wait_event(hc_drain_wait, !READ_ONCE(hc_open));
	mutex_lock(&hc_mutex);
	kvfree(hc_buf);
	hc_buf = NULL;
	mutex_unlock(&hc_mutex);
}
