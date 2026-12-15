/*
 * Copyright (c) 2026 xnulinux contributors. All rights reserved.
 *
 * @APPLE_OSREFERENCE_LICENSE_HEADER_START@
 * This file contains Original Code and/or Modifications of Original Code as defined in and that are subject to the Apple
 * Public Source License Version 2.0 (the 'License'). You may not use this file except in compliance with the License.
 * @APPLE_OSREFERENCE_LICENSE_HEADER_END@
 */
/*
 * XNULINUX (Monterey x86_64): XNU's host calls in the form the host takes them (linux64/linux64_abi.h, ABI 9). XNU runs
 * in its own address space and the host's page tables are not changed, so the host cannot follow XNU's pointers: every
 * address in a request is XNU physical, of an object that is physically contiguous. linux64_call2() (linux64.h) comes
 * here; the callers (bsd/kern/linux64_host.c, bsd/dev/memdev.c, iokit/Kernel/IOPlatformExpert.cpp, osfmk/console)
 * keep AFK's calls, numbers and structures unchanged.
 *
 * Each CPU has one staging area in the kernel's own data. The kernel is loaded contiguously, so its data is physically
 * contiguous and its physical address is its virtual address less VM_MIN_KERNEL_ADDRESS (ml_static_ptovirt's inverse,
 * osfmk/i386/machine_routines.c): no page tables are read or changed. A request is copied in with the data it carries,
 * its addresses are set to the area's, the call is made, and what the host filled (the result fields, the bytes read)
 * is copied back. Data longer than the area moves in parts, as one call would: a read or write's result is the bytes
 * moved; a short part or an error after progress returns the completed byte count, as in AFK. Interrupts stay off
 * from copy-in to copy-back, so a call made
 * from an interrupt cannot reuse the area underneath; the CPU waits in the call anyway.
 *
 * Calls that carry no address, and the machine layer's calls (held: CPUs, idle, IPIs, panic, assert, mappings), go to
 * the hook unchanged.
 */
#include <sys/param.h>
#include <sys/systm.h>
#include <sys/errno.h>
#include <string.h>
#include <mach/vm_param.h>
#include <kern/cpu_number.h>
#include <machine/machine_routines.h>
#include <linux64/linux64.h>

#if defined(__x86_64__)
#include <i386/xnufusion_bsp_pmap.h>
#include <net/ethernet.h>

#define L64_CPUS        64                      /* MAX_CPUS (osfmk/i386/mp.h): cpu_number() is below it */
#define L64_STAGE       (16 * 1024)             /* per CPU: one request and its data */
#define L64_REQ_ROOM    64                      /* the largest request (struct linux64_chan_req, 48 bytes), rounded */
#define L64_DATA        (L64_STAGE - L64_REQ_ROOM)
#define L64_E2BIG       7                       /* Linux's E2BIG: a message larger than the area */

/* Linux validates this exact section in the staged Mach-O. The BSP
 * lends slot zero only, including its 64-byte ABI 9 record prefix. */
static uint8_t linux64_stage[L64_CPUS][L64_STAGE]
    __attribute__((section("__DATA,__l64_stage"), aligned(PAGE_SIZE)));
_Static_assert(LINUX64_ABI_VERSION == 9 && sizeof(linux64_stage) == 64 * 16384 &&
    L64_REQ_ROOM == 64 && sizeof(struct linux64_buf_req) == 24 &&
    sizeof(struct linux64_hostcall_req) == 40, "Monterey service staging layout");

/* A kernel data address as XNU physical (the kernel's data is mapped at VM_MIN_KERNEL_ADDRESS + its physical address) */
static inline unsigned long
l64_pa(const void *p)
{
	return (unsigned long)((uintptr_t)p - VM_MIN_KERNEL_ADDRESS);
}

/* The raw call: the hook with these arguments, as linux64_call2 makes it off this path */
static unsigned long
l64_hook(enum linux64_call call, unsigned long a1, unsigned long a2)
{
	unsigned long (*hook)(unsigned long, unsigned long, unsigned long);

	if (xnufusion_owned_bsp) {
		uint64_t op = (uint64_t)call;
		const uint64_t expected = xnufusion_bsp_service_generation();
		uint64_t generation = expected;

		if (!expected || linux64_hook || ml_get_interrupts_enabled() ||
		    cpu_number() != 0 || a1 != l64_pa(linux64_stage[0]) || a2 ||
		    (call != LINUX64_CALL_HOSTCALL && call != LINUX64_CALL_NET_SEND &&
		    call != LINUX64_CALL_NET_RECV && call != LINUX64_CALL_CONSOLE_READ)) {
			__builtin_trap();
		}
		/* IF in the saved service frame is required by fki_interval_run.
		 * Restore the caller's mask before examining any returned bytes. */
		__asm__ volatile("sti\n\tint $0x80\n\tcli"
		    : "+a"(op), "+d"(generation) : "D"(a1), "S"(a2) : "memory", "cc");
		if (op || generation != expected) {
			__builtin_trap();
		}
		return op;
	}

	hook = (unsigned long (*)(unsigned long, unsigned long, unsigned long))linux64_hook;
	return hook((unsigned long)call, a1, a2);
}

/* One request in the area: q copied in, the call made, q copied back. The hook's answer */
static unsigned long
l64_req(enum linux64_call call, uint8_t *area, void *q, size_t size)
{
	unsigned long ret;

	memcpy(area, q, size);
	ret = l64_hook(call, l64_pa(area), 0);
	/* For 816, 817, 830 and 993 only the final signed result may change
	 * inside the record. Never take a new length from a reply. */
	if (xnufusion_owned_bsp && memcmp(q, area, size - sizeof(int64_t))) {
		__builtin_trap();
	}
	memcpy(q, area, size);
	return ret;
}

/* rw: the system disk, the keystore, the md disk. Preserve AFK partial-transfer semantics. */
static unsigned long
l64_rw(enum linux64_call call, uint8_t *area, struct linux64_rw_req *q)
{
	uint8_t *data = area + L64_REQ_ROOM;
	uint8_t *buf = q->buf;
	uint64_t done = 0;
	unsigned long ret = 0;

	if (q->len == 0) {      /* still the host's to answer (no file: -ENXIO; read-only: -EROFS) */
		struct linux64_rw_req p = *q;

		p.buf = NULL;
		ret = l64_req(call, area, &p, sizeof(p));
		q->result = p.result;
		return ret;
	}
	while (done < q->len) {
		uint64_t n = MIN(q->len - done, (uint64_t)L64_DATA);
		struct linux64_rw_req p = { .write = q->write, .off = q->off + done, .len = n, .buf = (void *)l64_pa(data),
			                    .result = q->result };

		if (q->write) {
			memcpy(data, buf + done, n);
		}
		ret = l64_req(call, area, &p, sizeof(p));
		if (p.result < 0 || (uint64_t)p.result > n) {
			/* AFK fki_file_rw_body: an error after progress returns the completed count. */
			q->result = done ? (int64_t)done : (p.result < 0 ? p.result : -EIO);
			return ret;
		}
		if (!q->write) {
			memcpy(buf + done, data, MIN((uint64_t)p.result, n));
		}
		done += MIN((uint64_t)p.result, n);
		if ((uint64_t)p.result < n) {   /* short: the end of the file */
			break;
		}
	}
	q->result = (int64_t)done;
	return ret;
}

/* buf: one frame, input records, console input. One part: a frame does not split, the others may come short */
static unsigned long
l64_buf(enum linux64_call call, uint8_t *area, struct linux64_buf_req *q)
{
	uint8_t *data = area + L64_REQ_ROOM;
	int out = call == LINUX64_CALL_NET_SEND;
	uint64_t n = MIN(q->len, (uint64_t)L64_DATA);
	struct linux64_buf_req p = { .buf = (void *)l64_pa(data), .len = n, .result = q->result };
	unsigned long ret;

	/* XNULINUX 2026-12-12. 993 supplies one byte, never a frame. */
	if (xnufusion_owned_bsp && ((call == LINUX64_CALL_CONSOLE_READ && q->len != 1) ||
	    (n && !q->buf) ||
	    (out && (q->len < ETHER_HDR_LEN || q->len > ETHER_MAX_LEN)))) {
		q->result = -EINVAL;
		return 0;
	}
	if (call == LINUX64_CALL_INPUT_READ) {
		p.len = n & ~(uint64_t)(sizeof(struct linux64_input_event) - 1);
	}
	if (out) {
		if (q->len > L64_DATA) {
			q->result = -L64_E2BIG;
			return 0;
		}
		memcpy(data, q->buf, n);
	}
	ret = l64_req(call, area, &p, sizeof(p));
	if (p.result > 0 && ((uint64_t)p.result > p.len ||
	    (xnufusion_owned_bsp && call != LINUX64_CALL_CONSOLE_READ && (p.result < ETHER_HDR_LEN ||
	    (out && (uint64_t)p.result != n))))) {
		p.result = -EIO;
	}
	if (!out && p.result > 0) {
		memcpy(q->buf, data, MIN((uint64_t)p.result, p.len));
	}
	q->result = p.result;
	return ret;
}

/* chan: open, close and state carry no bytes; a read or write moves what fits in one part (a stream may come short) */
static unsigned long
l64_chan(uint8_t *area, struct linux64_chan_req *q)
{
	uint8_t *data = area + L64_REQ_ROOM;
	struct linux64_chan_req p = *q;
	int bytes = q->op == LINUX64_CHAN_OP_READ || q->op == LINUX64_CHAN_OP_WRITE;
	unsigned long ret;

	if (bytes) {
		p.len = MIN(q->len, (uint64_t)L64_DATA);
		p.buf = (void *)l64_pa(data);
		if (q->op == LINUX64_CHAN_OP_WRITE) {
			memcpy(data, q->buf, p.len);
		}
	} else {
		p.buf = NULL;
	}
	ret = l64_req(LINUX64_CALL_CHAN, area, &p, sizeof(p));
	if (bytes && p.result > 0 && (uint64_t)p.result > p.len) {
		p.result = -EIO;
	}
	if (q->op == LINUX64_CHAN_OP_READ && p.result > 0) {
		memcpy(q->buf, data, MIN((uint64_t)p.result, p.len));
	}
	q->in = p.in;
	q->out = p.out;
	q->result = p.result;
	return ret;
}

/* hostcall: the message and room for its reply, together in one part */
static unsigned long
l64_hostcall(uint8_t *area, struct linux64_hostcall_req *q,
    const void *tail, uint32_t n)
{
	uint8_t *data = area + L64_REQ_ROOM;
	struct linux64_hostcall_req p = { .len = q->len, .max = q->max, .result = q->result };
	unsigned long ret;

	if (q->len > L64_DATA || n > L64_DATA - q->len || q->max > L64_DATA - q->len - n) {
		q->result = -L64_E2BIG;
		return 0;
	}
	if (xnufusion_owned_bsp && ((q->len && !q->req) || (q->max && !q->reply) || (n && !tail))) {
		q->result = -EINVAL;
		return 0;
	}
	if (q->len) {
		memcpy(data, q->req, q->len);
	}
	if (n) {
		memcpy(data + q->len, tail, n);
		p.len += n;
	}
	p.req = (const void *)l64_pa(data);
	p.reply = (void *)l64_pa(data + p.len);
	ret = l64_req(LINUX64_CALL_HOSTCALL, area, &p, sizeof(p));
	if (p.result > 0 && (uint64_t)p.result > q->max) {
		p.result = -EIO;
	}
	if (p.result > 0) {
		memcpy(q->reply, data + p.len, MIN((uint64_t)p.result, q->max));
	}
	q->result = p.result;
	return ret;
}

/* XNULINUX. Gather the disk header and already wired write bytes straight
 * into the current hostcall slot. No allocation or full chunk on the stack.
 * Only the private BSP path permits this operation. */
__attribute__((visibility("hidden"))) long
xnufusion_md_send(const void *header, uint32_t hlen, const void *payload,
    uint32_t count, uint64_t *ack)
{
	struct linux64_hostcall_req q = { .req = header, .len = hlen,
	    .reply = ack, .max = sizeof(*ack), .result = -EIO };
	if (!xnufusion_owned_bsp || linux64_hook || hlen != 56 || !header ||
	    !payload || !count || !ack) {
		return -EINVAL;
	}
	boolean_t saved = ml_set_interrupts_enabled(FALSE);
	if (cpu_number() == 0 && xnufusion_bsp_service_generation()) {
		(void)l64_hostcall(linux64_stage[0], &q, payload, count);
	}
	(void)ml_set_interrupts_enabled(saved);
	return q.result;
}

/* Bytes the host takes (console output) or fills (random), in parts */
static unsigned long
l64_bytes(enum linux64_call call, uint8_t *area, uint8_t *buf, unsigned long len)
{
	unsigned long ret = 0;

	for (unsigned long done = 0; done < len;) {
		unsigned long n = MIN(len - done, (unsigned long)L64_STAGE);

		if (call == LINUX64_CALL_CONSOLE_WRITE) {
			memcpy(area, buf + done, n);
		}
		ret = l64_hook(call, l64_pa(area), n);
		if (call == LINUX64_CALL_RANDOM) {
			memcpy(buf + done, area, n);
		}
		done += n;
	}
	return ret;
}

unsigned long
linux64_x86_call(enum linux64_call call, unsigned long a1, unsigned long a2)
{
	unsigned long ret = 0;
	boolean_t istate;
	uint8_t *area;

	if (xnufusion_owned_bsp && (!a1 || a2 || linux64_hook ||
	    (call != LINUX64_CALL_HOSTCALL && call != LINUX64_CALL_NET_SEND &&
	    call != LINUX64_CALL_NET_RECV && call != LINUX64_CALL_CONSOLE_READ))) {
		__builtin_trap();
	}

	switch (call) {
	case LINUX64_CALL_DISK_RW:
	case LINUX64_CALL_KEYSTORE_RW:
	case LINUX64_CALL_RAMDISK_RW:
	case LINUX64_CALL_NET_SEND:
	case LINUX64_CALL_NET_RECV:
	case LINUX64_CALL_INPUT_READ:
	case LINUX64_CALL_CONSOLE_READ:
	case LINUX64_CALL_CHAN:
	case LINUX64_CALL_HOSTCALL:
	case LINUX64_CALL_DISK_SIZE:
	case LINUX64_CALL_RAMDISK_SIZE:
	case LINUX64_CALL_DISK_SYNC:
	case LINUX64_CALL_WALLCLOCK:
	case LINUX64_CALL_KPRINTF:
		if (a1 == 0) {
			return 0;       /* no request: nothing for the host to answer (the host treats 0 the same) */
		}
		break;
	case LINUX64_CALL_CONSOLE_WRITE:
	case LINUX64_CALL_RANDOM:
		if (a1 == 0 || a2 == 0) {
			return 0;
		}
		break;
	default:
		return l64_hook(call, a1, a2);
	}

	istate = ml_set_interrupts_enabled(FALSE);
	if (xnufusion_owned_bsp && cpu_number() != 0) {
		__builtin_trap();
	}
	area = linux64_stage[cpu_number()];
	switch (call) {
	case LINUX64_CALL_DISK_RW:
	case LINUX64_CALL_KEYSTORE_RW:
	case LINUX64_CALL_RAMDISK_RW:
		ret = l64_rw(call, area, (struct linux64_rw_req *)a1);
		break;
	case LINUX64_CALL_NET_SEND:
	case LINUX64_CALL_NET_RECV:
	case LINUX64_CALL_INPUT_READ:
	case LINUX64_CALL_CONSOLE_READ:
		ret = l64_buf(call, area, (struct linux64_buf_req *)a1);
		break;
	case LINUX64_CALL_CHAN:
		ret = l64_chan(area, (struct linux64_chan_req *)a1);
		break;
	case LINUX64_CALL_HOSTCALL:
		ret = l64_hostcall(area, (struct linux64_hostcall_req *)a1, NULL, 0);
		break;
	case LINUX64_CALL_DISK_SIZE:            /* u64 out */
	case LINUX64_CALL_RAMDISK_SIZE:
	case LINUX64_CALL_DISK_SYNC:            /* i64 in and out (the caller's preset result) */
		ret = l64_req(call, area, (void *)a1, sizeof(uint64_t));
		break;
	case LINUX64_CALL_WALLCLOCK:            /* u64[2] out */
		ret = l64_req(call, area, (void *)a1, 2 * sizeof(uint64_t));
		break;
	case LINUX64_CALL_KPRINTF:              /* a NUL-terminated line, cut to the area */
		strlcpy((char *)area, (const char *)a1, L64_STAGE);
		ret = l64_hook(call, l64_pa(area), 0);
		break;
	case LINUX64_CALL_CONSOLE_WRITE:
	case LINUX64_CALL_RANDOM:
		ret = l64_bytes(call, area, (uint8_t *)a1, a2);
		break;
	default:
		break;
	}
	(void)ml_set_interrupts_enabled(istate);
	return ret;
}

#endif /* __x86_64__ */
