// SPDX-License-Identifier: APSL-2.0
/*
 * XNULINUX modification, 2026-12-11: honor the announced disk extent on reads.
 * xnu.ko: the ordinary host services behind XNU's linux64 calls (linux64_services.h). Taken out of
 * AFK-surf/xnulinux 583b9a1e08b3af0f697031c3c7078c930d71162a xnu-ko/xnu_main.c (quiet_line, console_input, xnu_chan,
 * xnu_chans_close, the service branches of xnu_hook_body and their part of xnu_init/xnu_cleanup), unchanged in what
 * they do. Talks to Linux only through FKI (fki.h).
 *
 * One change from AFK, in how a request is reached, not in what it does. AFK's host maps XNU's kernel window into
 * Linux's own page tables (xnu_main.c run_m2b, fki_window_set), so XNU's pointers are host pointers. On x86_64 XNU runs
 * in its own address space and Linux's page tables are not changed, so every address in a request is XNU physical
 * (linux64_abi.h) and is reached through XNU's RAM ranges (xnu_mem), the way Beringia 39980d4 host/mem.c bh_phys reaches
 * it. A request is copied in before it is used, and only its result fields are written back.
 */
#include "../fki-ko/fki.h"
#include "xrt.h"
#include "../xnu-patches/monterey/include/linux64_abi.h"
#include "linux64_services.h"

typedef unsigned long long u64_t;

_Static_assert(FKI_CHANNELS <= LINUX64_CHANNELS && FKI_EVENT_CHAN(1) == LINUX64_EVENT_CHAN(1) &&
	       FKI_CHAN_OPEN == LINUX64_CHAN_OPEN && FKI_CHAN_HUP == LINUX64_CHAN_HUP, "fki's channels are linux64_abi.h's");

/* Linux errnos as XNU's host calls carry them (negative) */
#define L_ENXIO 6
#define L_EBADF 9
#define L_EFAULT 14
#define L_EBUSY 16
#define L_ENODEV 19
#define L_EINVAL 22
#define L_ENOSPC 28
#define L_EROFS 30
#define L_EOVERFLOW 75

static int quiet_console = 1;
static struct fki_hostcall_scope hostcalls;

/* XNU's RAM, ascending (linux64_services_open) */
#define MEM_MAX 64
static struct linux64_mem mem[MEM_MAX];
static unsigned int nmem;

/*
 * XNU physical [pa, pa + len) as a host pointer, or 0 when any of it is outside XNU's RAM. It may run on from one
 * range into the next only where they continue each other in XNU's and in Linux's addresses alike (XNU coalesces
 * neighbouring EFI ranges).
 */
static void *xnu_mem(u64_t pa, u64_t len)
{
	u64_t end = pa + len;

	if (end < pa)
		return 0;
	for (unsigned int i = 0; i < nmem; i++) {
		if (pa < mem[i].pa || pa - mem[i].pa >= mem[i].size)
			continue;
		for (unsigned int j = i;; j++) {
			if (end <= mem[j].pa + mem[j].size)
				return (char *)mem[i].va + (pa - mem[i].pa);
			if (j + 1 == nmem || mem[j + 1].pa != mem[j].pa + mem[j].size ||
			    (char *)mem[j + 1].va != (char *)mem[j].va + mem[j].size)
				return 0;
		}
	}
	return 0;
}

/* A request at XNU physical a1 (0: none), copied into q. The host pointer to XNU's copy, or 0. */
static void *req_in(unsigned long a1, void *q, unsigned long size)
{
	void *x = a1 ? xnu_mem(a1, size) : 0;

	if (x)
		x_memcpy(q, x, size);
	return x;
}

/* A request's buffer: its host pointer, or 0 when it has no bytes or is outside XNU's RAM */
static void *req_buf(const void *buf, u64_t len)
{
	return len ? xnu_mem((u64_t)(unsigned long)buf, len) : 0;
}

#define RESULT_OUT(x, type, q) \
	x_memcpy((char *)(x) + __builtin_offsetof(type, result), &(q).result, sizeof((q).result))

static void logs(const char *s) { fki_log(s, x_strlen(s)); }
static void logkv(const char *k, u64_t v)
{
	char m[96];
	unsigned long n = 0, i;
	int d = 0;

	while (k[n] && n < sizeof(m) - 20) { m[n] = k[n]; n++; }
	m[n++] = ' ';
	m[n++] = '0';
	m[n++] = 'x';
	for (i = 0; i < 16; i++) {
		unsigned c = (unsigned)((v >> (60 - 4 * i)) & 15);
		if (c || d || i == 15) { m[n++] = "0123456789abcdef"[c]; d = 1; }
	}
	m[n] = 0;
	logs(m);
}

/* The known high-volume console and kprintf lines (AFK quiet_line) */
static int quiet_line(const char *l, unsigned n)
{
	static const char *const pfx[] = { "com.apple.xpc.launchd|", "kmutil: AppleImage4", "cryptexd: AppleImage4", "ACMTRM", "ACM:",
		"AppleCredentialManagerUserClient", "hfs: set hardlink bit", "Couldn't alloc class", "  dynamic: platformVersion" };
	for (unsigned i = 0; i < sizeof(pfx) / sizeof(pfx[0]); i++) {
		unsigned k = 0;
		while (pfx[i][k] && k < n && l[k] == pfx[i][k]) k++;
		if (!pfx[i][k]) return 1;
	}
	for (unsigned k = 0; k + 18 <= n; k++)	/* "... triggered unnest of range ..." */
		if (!x_strncmp(l + k, "triggered unnest", 16)) return 1;
	return 0;
}

/*
 * Channel 0 is the console's: what a host process writes to /dev/xnu-chan0 is typed into XNU's /dev/console
 * (LINUX64_CALL_CONSOLE_READ). The others are XNU's to open (LINUX64_CALL_CHAN); xnu_chans has a bit for each one it
 * has open. XNU opens and closes its channels one at a time (bsd/kern/linux64_host.c), so the bits change one at a time.
 */
#define CONSOLE_CHAN 0
static int console_open;
static volatile unsigned int xnu_chans;

static void *hd_file; static fki_u64 hd_size; static int hostdisk_rw;
static void *dk_file; static fki_u64 dk_size;
static void *ks_file;
static void *in_file; static fki_u64 in_off;

/*
 * The console's input: what the host's processes write to channel 0, one after another (`printf 'ls\n' >
 * /dev/xnu-chan0` opens, writes and closes). Each one's close is the end of a stream for this end, which stays open for
 * the whole run: when it has read all of it, it begins again in one step.
 */
static long console_input(void *buf, unsigned long len)
{
	unsigned long in, out;
	long n = fki_chan_read(CONSOLE_CHAN, buf, len);

	if (n == 0 && (fki_chan_state(CONSOLE_CHAN, &in, &out) & FKI_CHAN_HUP) && !in)
		fki_chan_reopen(CONSOLE_CHAN);
	return n;
}

/* XNU's end of a channel: LINUX64_CALL_CHAN (q: the copy; buf: its buffer). The result, or a negative errno. */
static long xnu_chan(struct linux64_chan_req *q, void *buf)
{
	unsigned int n = q->chan, bit;
	unsigned long in = 0, out = 0;
	long r;

	if (n >= FKI_CHANNELS)
		return -L_ENODEV;
	bit = 1U << n;
	if (q->op == LINUX64_CHAN_OP_OPEN) {
		if (xnu_chans & bit)
			return -L_EBUSY;
		xnu_chans |= bit;	/* before the end is open: an event of its first moments is XNU's already */
		r = fki_chan_open(n);
		if (r)
			xnu_chans &= ~bit;
		return r;
	}
	if (!(xnu_chans & bit))		/* not XNU's: the console's, or one it has not opened */
		return -L_EBADF;
	switch (q->op) {
	case LINUX64_CHAN_OP_CLOSE:
		fki_chan_close(n);
		xnu_chans &= ~bit;
		return 0;
	case LINUX64_CHAN_OP_READ:
	case LINUX64_CHAN_OP_WRITE:
		if (q->len && !buf)
			return -L_EFAULT;
		return q->op == LINUX64_CHAN_OP_READ ? fki_chan_read(n, buf, (unsigned long)q->len) :
						      fki_chan_write(n, buf, (unsigned long)q->len);
	case LINUX64_CHAN_OP_STATE:
		r = fki_chan_state(n, &in, &out);
		q->in = in;
		q->out = out;
		return r;
	}
	return -L_EINVAL;
}

static void xnu_chans_close(void)
{
	for (unsigned int n = 0; n < FKI_CHANNELS; n++)
		if (xnu_chans & (1U << n)) {
			fki_chan_close(n);
			xnu_chans &= ~(1U << n);
		}
}

unsigned int linux64_services_events(void)
{
	return fki_events() & xnu_chans;
}

/* XNU's console bytes (/dev/console): line-buffered into the host log as "darwin console: " lines */
static void console_write(const char *b, unsigned long len)
{
	static char line[1000];
	static unsigned n;
	static char m[1024];
	const char *p;
	unsigned j, k;

	/* XNULINUX 2026-12-12. Mirror raw prompts before log formatting. */
#ifndef CONFIG_X86_FKI_INTERVAL
	if (console_open && b && len)
		(void)fki_chan_write(CONSOLE_CHAN, b, len);
#endif
	for (unsigned long i = 0; b && i < len; i++) {
		char c = b[i];
		if (c == '\r')
			continue;
		if (c != '\n')
			line[n++] = c;
		if (c == '\n' || n == sizeof(line) - 1) {
			j = 0;
			for (p = "darwin console: "; *p; p++) m[j++] = *p;
			for (k = 0; k < n; k++) m[j++] = line[k];
			m[j] = 0;
			/* quiet_console: launchd's and AppleImage4's chatter (thousands of lines a second) stays out */
			if (!(quiet_console && quiet_line(line, n)))
				logs(m);
			n = 0;
		}
	}
	/* a prompt (a write that ends in "# ", "$ " or "> " without a newline): show it now */
	if (n >= 2 && line[n - 1] == ' ' && (line[n - 2] == '#' || line[n - 2] == '$' || line[n - 2] == '>')) {
		j = 0;
		for (p = "darwin console: "; *p; p++) m[j++] = *p;
		for (k = 0; k < n; k++) m[j++] = line[k];
		m[j] = 0;
		n = 0;
		logs(m);
	}
}

/* At most max - 1 bytes of a NUL-terminated string at XNU physical pa, into out (always terminated) */
static void str_in(u64_t pa, char *out, unsigned long max)
{
	unsigned long n = 0;

	for (const char *p; n < max - 1 && (p = xnu_mem(pa + n, 1)) && *p; n++)
		out[n] = *p;
	out[n] = 0;
}

/* XNU's kprintf: one line to the host log as "xnu] ..." */
static void kprintf_line(const char *f)
{
	char m[260];
	unsigned i = 0, j = 0;

	m[j++] = 'x'; m[j++] = 'n'; m[j++] = 'u'; m[j++] = ']'; m[j++] = ' ';
	while (f && f[i] && j < sizeof(m) - 1) { if (f[i] != '\n') m[j++] = f[i]; i++; }
	m[j] = 0;
	/* the per-entry startup trace is thousands of lines: not printed */
	if (!(f && !x_strncmp(f, "kernel_startup_initialize_upto[", 31)) && !(quiet_console && quiet_line(m + 5, j - 5)))
		logs(m);
}

static long rw_file(void *file, const struct linux64_rw_req *q, const fki_u64 *capacity)
{
	u64_t len = q->len;
	void *buf = req_buf(q->buf, len);

	if (!file)
		return -L_ENXIO;
	if (q->len && !buf)
		return -L_EFAULT;
	if (q->write && q->len && capacity &&
	    (q->off > *capacity || q->len > *capacity - q->off))
		return -L_ENOSPC;
	if (!q->write && capacity && len) {
		/* Keep FKI's signed file-offset check before shortening a read. */
		if (q->off > __INT64_MAX__ || len > __INT64_MAX__ - q->off)
			return -L_EOVERFLOW;
		if (q->off >= *capacity)
			return 0;
		if (len > *capacity - q->off)
			len = *capacity - q->off;
	}
	return fki_file_rw(file, (int)q->write, buf, (unsigned long)len, q->off);
}

/* Disk capacity is fixed at open. The keystore may grow. */
static void rw_call(unsigned long a1, void *file, int ro, const fki_u64 *capacity)
{
	struct linux64_rw_req q;
	void *x = req_in(a1, &q, sizeof(q));

	if (!x)
		return;
	if (q.write > 1)
		q.result = -L_EINVAL;
	else if (q.write && file && ro)
		q.result = -L_EROFS;
	else
		q.result = rw_file(file, &q, capacity);
	RESULT_OUT(x, struct linux64_rw_req, q);
}

/* An 8-byte result at XNU physical a1 */
static void u64_out(unsigned long a1, u64_t v)
{
	void *x = a1 ? xnu_mem(a1, 8) : 0;

	if (x)
		x_memcpy(x, &v, 8);
}

int linux64_services_call(unsigned long call, unsigned long a1, unsigned long a2, long *ret)
{
	*ret = 0;
	switch (call) {
	case LINUX64_CALL_CONSOLE_WRITE:	/* a1 = bytes, a2 = length */
		if (a2)
			console_write(xnu_mem(a1, a2), a2);
		return 1;
	case LINUX64_CALL_KPRINTF: {		/* a1 = a NUL-terminated line */
		char line[256];

		if (a1) {
			str_in(a1, line, sizeof(line));
			kprintf_line(line);
		}
		return 1;
	}
	case LINUX64_CALL_CONSOLE_READ:		/* console input: what the host wrote to channel 0, 0 when nothing waits */
	case LINUX64_CALL_NET_SEND:		/* XNU's Ethernet link: one frame each way */
	case LINUX64_CALL_NET_RECV:
	case LINUX64_CALL_INPUT_READ: {		/* input events: whole 8-byte records, into q.buf */
		struct linux64_buf_req q;
		void *x = req_in(a1, &q, sizeof(q)), *buf;
		long n;

		if (!x)
			return 1;
		buf = req_buf(q.buf, q.len);
		if (q.len && !buf)
			q.result = -L_EFAULT;
		else if (call == LINUX64_CALL_CONSOLE_READ)
			q.result = console_open ? console_input(buf, (unsigned long)q.len) : 0;
		else if (call == LINUX64_CALL_NET_SEND)
			q.result = fki_net_send(buf, (unsigned long)q.len);
		else if (call == LINUX64_CALL_NET_RECV)
			q.result = fki_net_recv(buf, (unsigned long)q.len);
		else if (!in_file)	/* no input source: no event will come, and XnuInput stops asking */
			q.result = -L_ENODEV;
		else if (q.len < 8)
			q.result = 0;
		else {
			n = fki_file_rw(in_file, 0, buf, (unsigned long)(q.len & ~7ULL), in_off);
			if (n > 0) { n &= ~7L; in_off += n; }
			q.result = n;
		}
		RESULT_OUT(x, struct linux64_buf_req, q);
		return 1;
	}
	case LINUX64_CALL_CHAN: {		/* one of XNU's byte channels: q.result = the op's result or -errno */
		struct linux64_chan_req q;
		void *x = req_in(a1, &q, sizeof(q));

		if (!x)
			return 1;
		q.result = xnu_chan(&q, req_buf(q.buf, q.len));
		/* in, out and result: the fields the host fills, together at the end */
		x_memcpy((char *)x + __builtin_offsetof(struct linux64_chan_req, in), &q.in,
			 sizeof(q) - __builtin_offsetof(struct linux64_chan_req, in));
		return 1;
	}
	case LINUX64_CALL_HOSTCALL: {		/* host call: q.result = the reply's length or -errno */
		struct linux64_hostcall_req q;
		void *x = req_in(a1, &q, sizeof(q)), *req, *reply;

		if (!x)
			return 1;
		req = req_buf(q.req, q.len);
		reply = req_buf(q.reply, q.max);
		q.result = (q.len && !req) || (q.max && !reply) ? -L_EFAULT :
			   fki_hostcall_scoped(&hostcalls, req, (unsigned long)q.len, reply, (unsigned long)q.max);
		RESULT_OUT(x, struct linux64_hostcall_req, q);
		return 1;
	}
	case LINUX64_CALL_WALLCLOCK: {		/* a1 -> u64[2] {seconds, nanoseconds} UTC */
		fki_u64 t[2];
		void *dst = a1 ? xnu_mem(a1, sizeof(t)) : 0;

		if (dst) {
			fki_realtime(&t[0], &t[1]);
			x_memcpy(dst, t, sizeof(t));
		}
		return 1;
	}
	case LINUX64_CALL_RANDOM: {		/* a1: a2 bytes from Linux's generator */
		void *b = a1 && a2 ? xnu_mem(a1, a2) : 0;

		if (b)
			fki_random(b, a2);
		return 1;
	}
	case LINUX64_CALL_DISK_SIZE:		/* the system disk's size in bytes into *a1, 0 when there is none */
		u64_out(a1, dk_file ? dk_size : 0);
		return 1;
	case LINUX64_CALL_DISK_RW:		/* system disk I/O: q.result = bytes moved or -errno */
		rw_call(a1, dk_file, 0, &dk_size);
		return 1;
	case LINUX64_CALL_DISK_SYNC: {		/* the system disk's file to stable storage: *a1 = 0 or -errno */
		void *dst = a1 ? xnu_mem(a1, sizeof(u64_t)) : 0;

		if (dst) {
			u64_t result = (u64_t)(dk_file ? fki_file_sync(dk_file) : -L_ENXIO);

			x_memcpy(dst, &result, sizeof(result));
		}
		return 1;
	}
	case LINUX64_CALL_KEYSTORE_RW:		/* the keystore file: q.result = bytes moved or -errno */
		rw_call(a1, ks_file, 0, 0);
		return 1;
	case LINUX64_CALL_RAMDISK_SIZE:		/* the host-file md disk's size into *a1, 0 when there is none */
		u64_out(a1, hd_file ? hd_size : 0);
		return 1;
	case LINUX64_CALL_RAMDISK_RW:		/* host-file md disk I/O: q.result = bytes moved or -errno */
		rw_call(a1, hd_file, !hostdisk_rw, &hd_size);
		return 1;
	}
	return 0;
}

int linux64_services_stopping(void)
{
	/* fki_hostcall_cancel_scope publishes this flag before waking callers. */
	return __atomic_load_n(&hostcalls.stopped, __ATOMIC_RELAXED);
}

void linux64_services_stop(void)
{
	fki_hostcall_cancel_scope(&hostcalls);
}

/* 2026-12-11. Close only after the caller has joined the CPU threads. */
static void forget_ram(void)
{
	nmem = 0;
	for (unsigned int i = 0; i < MEM_MAX; i++)
		mem[i] = (struct linux64_mem){ 0 };
}

void linux64_services_close(void)
{
	forget_ram();
	xnu_chans_close();
	if (console_open) {
		fki_chan_close(CONSOLE_CHAN);
		console_open = 0;
	}
	if (hd_file) { fki_file_close(hd_file); hd_file = 0; }
	if (dk_file) { fki_file_close(dk_file); dk_file = 0; }
	if (ks_file) { fki_file_close(ks_file); ks_file = 0; }
	if (in_file) { fki_file_close(in_file); in_file = 0; }
}

int linux64_services_open(const struct linux64_services_cfg *cfg)
{
	int err;

	if (!cfg || cfg->nmem > MEM_MAX)
		return -L_EINVAL;
	if (console_open || nmem)
		return -L_EBUSY;
#ifdef CONFIG_X86_FKI_INTERVAL
	/* No persistent direct map for the staged, generation-bound worker. */
	if (cfg->mem || cfg->nmem || cfg->disk || cfg->hostdisk ||
	    cfg->hostdisk_rw || cfg->keystore || cfg->input)
		return -L_EINVAL;
#else
	if (!cfg->nmem || !cfg->mem)
		return -L_EINVAL;
#endif
	for (unsigned int i = 0; i < cfg->nmem; i++) {
		const struct linux64_mem *r = &cfg->mem[i];

		if (!r->size || !r->va || r->pa + r->size < r->pa ||
		    (i && r->pa < cfg->mem[i - 1].pa + cfg->mem[i - 1].size))
			return -L_EINVAL;
	}
	for (unsigned int i = 0; i < cfg->nmem; i++)
		mem[i] = cfg->mem[i];
	nmem = cfg->nmem;
	quiet_console = cfg->quiet_console;
	hostdisk_rw = cfg->hostdisk_rw;
	err = fki_chan_open(CONSOLE_CHAN);	/* (only what is written after the load: an end that opens has nothing to read) */
	if (err) {
		logkv("xnu: cannot open the console's channel, err", (u64_t)(long)err);
		forget_ram();
		return err;
	}
	console_open = 1;
	hostcalls.stopped = 0;	/* No CPU has started and the previous callers have joined. */
	if (cfg->keystore) {
		err = fki_file_open_checked(cfg->keystore, 1, &ks_file, 0);
		if (err)
			logkv("xnu: cannot open the keystore file, errno", (u64_t)-err);
	}
	if (cfg->input) {
		fki_u64 sz;

		err = fki_file_open_checked(cfg->input, 0, &in_file, &sz);
		in_off = sz & ~7ULL;	/* only what is written after the load */
		if (err)
			logkv("xnu: cannot open the input file, errno", (u64_t)-err);
	}
	if (cfg->disk) {
		err = fki_file_open_checked(cfg->disk, 1, &dk_file, &dk_size);
		if (err) {
			logkv("xnu: cannot open the system disk, errno", (u64_t)-err);
			goto fail;
		}
		logkv("xnu: system disk bytes", dk_size);
	}
	if (cfg->hostdisk) {
		err = fki_file_open_checked(cfg->hostdisk, !!cfg->hostdisk_rw, &hd_file, &hd_size);
		if (err) {
			logkv("xnu: cannot open the host disk, errno", (u64_t)-err);
			goto fail;
		}
		/* Monterey mdevadd_host passes this 4 KiB page count as unsigned int. */
		if ((hd_size >> 12) > 0xffffffffULL) {
			logkv("xnu: host disk exceeds md0 page count, bytes", hd_size);
			err = -L_EOVERFLOW;
			goto fail;
		}
		logkv("xnu: host disk bytes", hd_size);
	}
	return 0;
fail:
	linux64_services_close();
	return err;
}
