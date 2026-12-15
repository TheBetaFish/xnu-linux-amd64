/* XNULINUX 2026-12-12, OpenAI Codex. Serial-only FKI build. No hosted display. */
/*
 * Copyright (c) 2026 xnulinux contributors. All rights reserved.
 *
 * @APPLE_OSREFERENCE_LICENSE_HEADER_START@
 * This file contains Original Code and/or Modifications of Original Code as defined in and that are subject to the Apple
 * Public Source License Version 2.0 (the 'License'). You may not use this file except in compliance with the License.
 * @APPLE_OSREFERENCE_LICENSE_HEADER_END@
 */
/*
 * LINUX64 (xnulinux): the host's devices for the hosted system's drivers (kexts/), as kernel functions they import.
 * Each is one call into the host (linux64/linux64_abi.h); off the host they do nothing.
 *
 *   XnuEthernet  linux64_net_send, linux64_net_recv    frames through the Linux netdev xnu0 (Linux routes and NATs)
 *   XnuInput     linux64_input_read                    evdev records from the host
 *   XnuEAN       linux64_store_rw                      the keystore file
 *   XnuDisk      linux64_disk_size, linux64_disk_rw,   the system disk
 *                linux64_disk_sync
 *   XnuDrm       linux64_hostcall                      messages to a Linux service (the GPU bridge, xnudrmd)
 *   XnuChan      linux64_chan_open, linux64_chan_close, a byte channel to a process of the host's, and the host's
 *                linux64_chan_read, linux64_chan_write, events for it (linux64_host_events_take)
 *                linux64_chan_state
 */
#include <sys/param.h>
#include <sys/systm.h>
#include <net/ethernet.h>
#include <kern/locks.h>
#include <kern/thread_call.h>
#include <os/atomic_private.h>
#include <linux64/linux64.h>

#if defined(__x86_64__)
#include <i386/xnufusion_bsp_pmap.h>
/*
 * XNULINUX (Monterey x86_64): the host's entry for XNU's calls (linux64.h). 0 when this kernel boots on hardware: every
 * function here is then a no-op, and XNU behaves as without this file. The host's loader sets it before XNU starts;
 * the x86 machine layer (held) only reads it. Defined here so the host-device layer links into every kernel.
 */
unsigned long linux64_hook;
#endif

#define L64_FRAME_MAX   (ETHER_MAX_LEN + 64)
#define L64_ENXIO       6       /* Linux's ENXIO: the host has no such device */
#define L64_ENODEV      19      /* Linux's ENODEV: the host has no such source */
#define L64_EINVAL      22      /* Linux's EINVAL */

/* One frame to the host: its length when sent, 0 when not. */
long linux64_net_send(const void *frame, unsigned long length);
long
linux64_net_send(const void *frame, unsigned long length)
{
	struct linux64_buf_req q = { .buf = (void *)(uintptr_t)frame, .len = length, .result = 0 };

#if defined(__x86_64__)
	/* The owned BSP uses the Linux interval. The legacy callback remains
	 * unset. Linux accepts one ETH_HLEN .. ETH_FRAME_LEN + 4 frame. */
	if (xnufusion_owned_bsp) {
		if (!frame || length < ETHER_HDR_LEN || length > ETHER_MAX_LEN) {
			return -L64_EINVAL;
		}
		(void)linux64_x86_call(LINUX64_CALL_NET_SEND, (unsigned long)&q, 0);
		return q.result;
	}
#endif
	if (linux64_hook == 0 || length < ETHER_HDR_LEN || length > L64_FRAME_MAX) {
		return 0;
	}
	linux64_call(LINUX64_CALL_NET_SEND, &q);
	return q.result > 0 ? (long)length : 0;
}

/* The next frame from the host into buffer: its length, 0 when none waits. */
long linux64_net_recv(void *buffer, unsigned long size);
long
linux64_net_recv(void *buffer, unsigned long size)
{
	struct linux64_buf_req q = { .buf = buffer, .len = size, .result = 0 };

#if defined(__x86_64__)
	if (xnufusion_owned_bsp) {
		if (size && !buffer) {
			return -L64_EINVAL;
		}
		(void)linux64_x86_call(LINUX64_CALL_NET_RECV, (unsigned long)&q, 0);
		return q.result;
	}
#endif
	if (linux64_hook == 0) {
		return 0;
	}
	linux64_call(LINUX64_CALL_NET_RECV, &q);
	return q.result > 0 ? q.result : 0;
}

/*
 * Whole struct linux64_input_event records into buffer: their bytes, 0 when none wait, or a negative errno (-ENODEV: the
 * host has no input source, and no event will come).
 */
long linux64_input_read(void *buffer, unsigned long size);
long
linux64_input_read(void *buffer, unsigned long size)
{
	struct linux64_buf_req q = { .buf = buffer, .len = size, .result = -L64_ENODEV };

	if (linux64_hook == 0) {
		return -L64_ENODEV;
	}
	linux64_call(LINUX64_CALL_INPUT_READ, &q);
	return q.result;
}

static long
linux64_rw(enum linux64_call call, int write, void *buffer, unsigned long length, unsigned long offset)
{
	struct linux64_rw_req q = { .write = (uint64_t)write, .off = offset, .len = length, .buf = buffer, .result = -L64_ENXIO };

	if (linux64_hook == 0) {
		return -L64_ENXIO;
	}
	linux64_call(call, &q);
	return q.result;
}

/* The keystore file: `length` bytes at `offset`; bytes moved, or a negative errno. */
long linux64_store_rw(int write, void *buffer, unsigned long length, unsigned long offset);
long
linux64_store_rw(int write, void *buffer, unsigned long length, unsigned long offset)
{
	return linux64_rw(LINUX64_CALL_KEYSTORE_RW, write, buffer, length, offset);
}

/* The system disk: its size in bytes (0: none), and `length` bytes at `offset` (bytes moved, or a negative errno). */
uint64_t linux64_disk_size(void);
uint64_t
linux64_disk_size(void)
{
	uint64_t size = 0;

	if (linux64_hook != 0) {
		linux64_call(LINUX64_CALL_DISK_SIZE, &size);
	}
	return size;
}

long linux64_disk_rw(int write, void *buffer, unsigned long length, unsigned long offset);
long
linux64_disk_rw(int write, void *buffer, unsigned long length, unsigned long offset)
{
	return linux64_rw(LINUX64_CALL_DISK_RW, write, buffer, length, offset);
}

/* What was written to the system disk to stable storage (the host fsyncs its file): 0, or a negative errno. */
long linux64_disk_sync(void);
long
linux64_disk_sync(void)
{
	int64_t result = -L64_ENXIO;

	if (linux64_hook != 0) {
		linux64_call(LINUX64_CALL_DISK_SYNC, &result);
	}
	return (long)result;
}

/*
 * A host call: len bytes at req to a Linux service, its reply into reply (at most max bytes). The reply's length, or a
 * negative errno. The CPU waits in the call.
 */
long linux64_hostcall(const void *req, unsigned long len, void *reply, unsigned long max);
long
linux64_hostcall(const void *req, unsigned long len, void *reply, unsigned long max)
{
	struct linux64_hostcall_req q = { .req = req, .len = len, .reply = reply, .max = max, .result = -L64_ENXIO };

#if defined(__x86_64__)
	if (xnufusion_owned_bsp) {
		if ((len && !req) || (max && !reply)) {
			return -L64_EINVAL;
		}
		(void)linux64_x86_call(LINUX64_CALL_HOSTCALL, (unsigned long)&q, 0);
		return q.result;
	}
#endif
	if (linux64_hook == 0) {
		return -L64_ENXIO;
	}
	linux64_call(LINUX64_CALL_HOSTCALL, &q);
	return q.result;
}

/*
 * Byte channels (linux64/linux64_abi.h): a stream of bytes each way to the process that has the channel's device open on
 * the host. No call here waits. What its user may be waiting for (bytes to read after there were none, room to write
 * after there was none, the device opening or closing) the host says with the channel's event, and the user's handler
 * then runs in a thread: it looks (linux64_chan_state) and wakes what waits.
 */
typedef void (*linux64_chan_handler_t)(void *arg);

unsigned int linux64_host_events;

static LCK_GRP_DECLARE(linux64_chan_grp, "linux64_chan");
static LCK_MTX_DECLARE(linux64_chan_mtx, &linux64_chan_grp);
static struct linux64_chan {
	thread_call_t call;                     /* made at the first open and kept: read with interrupts off (the events) */
	linux64_chan_handler_t handler;         /* NULL: not open here. With arg, under linux64_chan_mtx */
	void *arg;
} linux64_chans[LINUX64_CHANNELS];

static long
linux64_chan_op(struct linux64_chan_req *q)
{
	q->result = -L64_ENXIO;
	if (linux64_hook != 0) {
		linux64_call(LINUX64_CALL_CHAN, q);
	}
	return (long)q->result;
}

static void
linux64_chan_event(thread_call_param_t param0, __unused thread_call_param_t param1)
{
	struct linux64_chan *c = param0;
	linux64_chan_handler_t handler;
	void *arg;

	lck_mtx_lock(&linux64_chan_mtx);
	handler = c->handler;
	arg = c->arg;
	lck_mtx_unlock(&linux64_chan_mtx);
	if (handler != NULL) {
		handler(arg);
	}
}

/*
 * The host's events, where a CPU takes its interrupts (linux64_ipi_take), interrupts off: each channel's goes to its
 * thread call. One that is pending or running already runs once more, not once for every event. (Any CPU: the exchange.)
 */
void
linux64_host_events_take(void)
{
	unsigned int events = os_atomic_xchg(&linux64_host_events, 0, acquire);

	for (unsigned int chan = 0; chan < LINUX64_CHANNELS; chan++) {
		thread_call_t call = os_atomic_load(&linux64_chans[chan].call, acquire);

		if ((events & LINUX64_EVENT_CHAN(chan)) != 0 && call != NULL) {
			(void)thread_call_enter(call);
		}
	}
}

/*
 * Open this end of a channel: 0, or a negative errno (-EBUSY: it is open here, or it is the host's own). From then to
 * linux64_chan_close(), handler(arg) runs in a thread after each of the channel's events.
 */
int linux64_chan_open(unsigned int chan, linux64_chan_handler_t handler, void *arg);
int
linux64_chan_open(unsigned int chan, linux64_chan_handler_t handler, void *arg)
{
	struct linux64_chan_req q = { .chan = chan, .op = LINUX64_CHAN_OP_OPEN };
	struct linux64_chan *c;
	long result;

	if (chan >= LINUX64_CHANNELS || handler == NULL) {
		return -L64_EINVAL;
	}
	c = &linux64_chans[chan];
	lck_mtx_lock(&linux64_chan_mtx);
	if (c->call == NULL) {
		os_atomic_store(&c->call, thread_call_allocate_with_options(linux64_chan_event, c,
		    THREAD_CALL_PRIORITY_KERNEL, THREAD_CALL_OPTIONS_ONCE), release);
	}
	result = linux64_chan_op(&q);
	if (result == 0) {
		/* an event that comes before this is set waits for the lock in linux64_chan_event, and finds it */
		c->handler = handler;
		c->arg = arg;
	}
	lck_mtx_unlock(&linux64_chan_mtx);
	return (int)result;
}

/*
 * Close it. The handler does not run after this returns: not called with a lock held that the handler takes.
 */
void linux64_chan_close(unsigned int chan);
void
linux64_chan_close(unsigned int chan)
{
	struct linux64_chan_req q = { .chan = chan, .op = LINUX64_CHAN_OP_CLOSE };
	struct linux64_chan *c;
	bool open;

	if (chan >= LINUX64_CHANNELS) {
		return;
	}
	c = &linux64_chans[chan];
	lck_mtx_lock(&linux64_chan_mtx);
	open = c->handler != NULL;
	if (open) {
		(void)linux64_chan_op(&q);
		c->handler = NULL;
		c->arg = NULL;
	}
	lck_mtx_unlock(&linux64_chan_mtx);
	if (open) {
		(void)thread_call_cancel_wait(c->call);
	}
}

/* Bytes that wait into buffer: how many (0: none), or a negative errno. One reader of a channel at a time. */
long linux64_chan_read(unsigned int chan, void *buffer, unsigned long size);
long
linux64_chan_read(unsigned int chan, void *buffer, unsigned long size)
{
	struct linux64_chan_req q = { .chan = chan, .op = LINUX64_CHAN_OP_READ, .buf = buffer, .len = size };

	return linux64_chan_op(&q);
}

/*
 * Bytes to the host's process: how many were taken (0: no room now), or a negative errno (-EPIPE: its device is not
 * open, or the stream is over for this end). One writer of a channel at a time.
 */
long linux64_chan_write(unsigned int chan, const void *bytes, unsigned long length);
long
linux64_chan_write(unsigned int chan, const void *bytes, unsigned long length)
{
	struct linux64_chan_req q = { .chan = chan, .op = LINUX64_CHAN_OP_WRITE, .buf = (void *)(uintptr_t)bytes, .len = length };

	return linux64_chan_op(&q);
}

/*
 * LINUX64_CHAN_* bits (none for a channel that is not open here); into *in the bytes that wait to be read, into *out
 * the room to write.
 */
unsigned int linux64_chan_state(unsigned int chan, unsigned long *in, unsigned long *out);
unsigned int
linux64_chan_state(unsigned int chan, unsigned long *in, unsigned long *out)
{
	struct linux64_chan_req q = { .chan = chan, .op = LINUX64_CHAN_OP_STATE };
	long result = linux64_chan_op(&q);

	if (result < 0) {
		*in = *out = 0;
		return 0;
	}
	*in = (unsigned long)q.in;
	*out = (unsigned long)q.out;
	return (unsigned int)result;
}
