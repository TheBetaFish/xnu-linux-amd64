/* SPDX-License-Identifier: GPL-2.0-only */
/*
 * Shared between fki's own files (not part of the interface in fki.h).
 *
 * One declaration set for both XNULINUX startup paths: the Hosted external
 * module (fki.ko on an existing Linux) and the XNU Fusion built-in provider
 * (drivers/fki, CONFIG_FKI=y). The ordinary services (fki_common.c,
 * fki_chan.c, fki_hostcall.c) are the same source in both; only the build
 * form differs (see FKI_EXPORT).
 *
 * The execution, clock and memory providers declared further below are
 * contracts, not implementations: they live in the separately qualified x86
 * provider files (fki_x86_*.c, fki_foreign.c). Nothing in the service files
 * implements, emulates or bypasses them.
 */
#ifndef XNULINUX_FKI_INTERNAL_H
#define XNULINUX_FKI_INTERNAL_H
#include <linux/export.h>
#include <linux/types.h>

/*
 * The semantic interface of fki.h is exported where it has a separately
 * loaded Linux consumer (xnu.ko, the Hosted path; upstream AFK exports it the
 * same way, plain EXPORT_SYMBOL on purpose). The built-in Fusion provider
 * keeps the existing rule of no export until the actual x86 lifecycle is
 * integrated and qualified there.
 */
#ifdef MODULE
#define FKI_EXPORT(sym) EXPORT_SYMBOL(sym)
#else
#define FKI_EXPORT(sym)
#endif

/* Private Fusion loader contract. Keep FKI_EXPORT and all other services
 * closed in a built-in provider. The four call sites name the entire delta.
 * Symbol visibility never opens the DIRECT admission gate. */
#ifdef XNULINUX_FUSION_LOADER_V2
#if defined(MODULE) || !defined(CONFIG_XNULINUX_FKI) || !defined(CONFIG_MODULES) || \
    !defined(CONFIG_X86_FKI_INTERVAL) || !defined(CONFIG_X86_FKI_INTERVAL_ENTRY) || \
    defined(CONFIG_X86_FKI_ENTRY_SELFTEST)
#error Fusion loader v2 requires the normal built-in interval provider
#endif
#define FKI_LOADER_EXPORT(sym) EXPORT_SYMBOL(sym)
#else
#define FKI_LOADER_EXPORT(sym) FKI_EXPORT(sym)
#endif

struct page;
struct fki_region;
struct fki_x86_clock_descriptor;

/* ---- ordinary services: lifecycle, owned by fki_common.c ---- */

/*
 * Every service is prepared closed (devices registered, nothing admitted),
 * started (admission open) by the single serialized lifecycle owner after the
 * architecture provider is ready, stopped before foreign execution is drained,
 * and released (exit) only after that drain. No restart before a complete
 * exit.
 */
int fki_chan_init(void);
void fki_chan_start(void);
void fki_chan_stop(void);
void fki_chan_exit(void);
int fki_hostcall_init(void);
void fki_hostcall_start(void);
void fki_hostcall_stop(void);
void fki_hostcall_exit(void);
#if defined(CONFIG_X86_FKI_INTERVAL) && !defined(MODULE)
struct fki_task_mm;
struct fki_hostcall_scope;
#ifdef CONFIG_X86_FKI_INTERVAL_ENTRY
int fki_bsp_rpc_ready(u64 generation);
int fki_bsp_rpc_retire(u64 generation);
int fki_bsp_rpc(struct fki_task_mm *task, u64 epoch, u64 generation, u64 sequence,
		const void *request, size_t length, void *reply, size_t capacity, long *result);
int fki_bsp_net(struct fki_task_mm *task, u64 epoch, u64 generation, u64 sequence,
		bool send, void *buffer, size_t length, long *result);
#endif
/* Built-in FKI only. Zero returns a wire result in Linux-owned staging. */
int fki_interval_rpc(struct fki_task_mm *task, u64 epoch, u64 map_generation, u64 sequence,
		     struct fki_hostcall_scope *scope, const void *request,
		     size_t length, void *reply, size_t capacity, long *wire_result);
#endif
int fki_cpu_map(int cpu);
/* Raise host events (fki.h: FKI_EVENT_*), from any Linux context. */
void fki_event_raise(unsigned int events);
/*
 * Run fn(arg) where Linux may run it (the caller's own Linux task stack),
 * from inside a foreign interval. 0, or the provider's refusal: then fn did
 * not run.
 */
int fki_linux_runs_ext(void (*fn)(void *), void *arg);

/* ---- architecture lifecycle provider (fki_x86_lifecycle.c) ---- */

/* The real architecture backend must maintain Linux task-stack and CPU
 * ownership across scheduling callbacks; no alternate-stack emulation.
 * fki_arch_start() is the provider's last step before the services are
 * published, with every public service still closed; anything a provider
 * runs at that point is its own, behind its own gates (FKI-ARCH-BOUNDARY.md).
 * The contract has no other startup entry. */
int fki_arch_init(void);
int fki_arch_start(void);
void fki_arch_close(void);
void fki_arch_exit(void);

/* ---- execution provider (fki_x86_exec.c) ---- */

/* Same prototype as fki_x86_exec.h; the services need nothing else of it. */
int fki_x86_exec_linux_runs(void (*fn)(void *), void *arg);

/* ---- clock provider (fki_x86_clock.c) ---- */

int fki_clock_host_raw_bind(u64 generation, struct fki_x86_clock_descriptor *out);
int fki_x86_clock_admit(void);
void fki_x86_clock_reset(void);

/* ---- memory providers (fki_x86_memory.c, fki_foreign.c) ---- */

int fki_x86_mem_open(unsigned long size, struct fki_region *r, u64 *generation);
int fki_x86_mem_retire(u64 generation);
int fki_x86_image_alloc(unsigned long size, struct fki_region *r);
int fki_x86_image_seal_bootstrap_nx(const struct fki_region *r);
void fki_x86_image_free(struct fki_region *r);
int fki_x86_image_admit_root_rx(void);
int fki_x86_image_finish_root_rx(void);
int fki_afk_bind_native(u8 *map, size_t span);
/* Fixed-image preparation only; caller must retain NX admission gates. */
int fki_x86_rclk_load_nx(void);
/* Logical XNU RAM: no real-PA lease support. physmap is a Linux VA. */
int fki_x86_logical_open(unsigned long reserve, unsigned long minimum,
			 unsigned long limit, unsigned long *physmap,
			 unsigned long *bytes, u64 *generation);
int fki_x86_mem_budget(unsigned long reserve, unsigned long minimum,
		       unsigned long limit, unsigned long *target);
int fki_x86_mem_open_budgeted(unsigned long reserve, unsigned long minimum,
			      unsigned long limit, struct fki_region *r,
			      u64 *generation, unsigned long *target);
/* Private quiescent hosted kernel data aperture: map PA is XNU logical, base 2MiB, NOT hardware PA. */
int fki_x86_pmap_open(u64 gen, unsigned long size, unsigned long *base);
int fki_x86_pmap_map(u64 gen, unsigned long off, unsigned long pa, unsigned long len);
int fki_x86_pmap_unmap(u64 gen, unsigned long off, unsigned long len);
int fki_x86_pmap_close(u64 gen);
/* Trusted Linux-context lifecycle caller grants runtime-owned data only.
 * Stop foreign access before retirement; no user grant or PA-only lookup. */
int fki_x86_lease_grant(u64 generation, unsigned long pa, unsigned long len, u64 *cookie);
int fki_x86_lease_revoke(u64 generation, u64 cookie);
int fki_x86_lease_pages(u64 generation, u64 cookie, unsigned long pa,
			unsigned long len, struct page **pages);
int fki_x86_lease_held(u64 generation, u64 cookie, unsigned long pa, unsigned long len);
/* /dev/xnu-hostcall's foreign-page ioctls (fki_foreign_wire.h). */
long fki_foreign_ioctl(unsigned int cmd, unsigned long arg);
#endif
