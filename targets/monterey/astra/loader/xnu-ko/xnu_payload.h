// SPDX-License-Identifier: APSL-2.0
/*
 * xnu.ko: the x86_64 Monterey kernel payload (MH_EXECUTE) as one file for Hosted and XNU Fusion: parsed, checked to be
 * the kernel this xnu.ko serves, staged byte-exact into a buffer its caller owns, and slid there the way Apple's booter
 * does with KASLR (macho_x86_slide). No executable mapping or entry here: those belong to the x86 execution provider.
 */
#pragma once
#include "macho.h"

/* The kernel this xnu.ko serves: Monterey 12.5's xnu with the P1 linux64 host devices and the hosted machine glue
 * (xnu-patches/monterey, hosted/). */
#define XNU_PAYLOAD_XNU		"[xnu-8020.140.41]"
#define XNU_PAYLOAD_OSRELEASE	"21.6.0"
/* sizeof(struct beringia_shared), include/beringia/abi.h: checked there (xnu_machine.c) */
#define XNU_PAYLOAD_SHARED_SIZE	(4 + 4 + 8 * 3 + 4 + 4 + 8 * 2 + 64 * 2064 + 32 + 4 + 4 + 8)

struct xnu_payload {
	struct xnu_image img;		/* file, vmlow/vmhigh (unslid), symtab, entry (x86_THREAD_STATE64 rip) */
	const struct sect64 *hib_text;	/* validated, immutable __HIB,__text in img.file */
	unsigned char uuid[16];		/* LC_UUID */
	u64_t linux64_hook;		/* unslid VA of linux64_hook (8 bytes, writable, file-backed): the host entry goes there */
	u64_t linux64_host_events;	/* unslid VA of linux64_host_events (the host's events for XNU's channels) */
	u64_t beringia_hook;		/* unslid VA of beringia_hook (8 bytes): the hosted machine glue's host entry */
	u64_t beringia_shared;		/* unslid VA of beringia_shared (struct beringia_shared, page aligned) */
	u64_t reloc_base;		/* ld64's local relocation base: the first writable segment's vmaddr */
	u32_t locreloff, nlocrel;	/* LC_DYSYMTAB local relocations (the provider applies them at its slide) */
	u64_t vstart;			/* unslid VA of vstart(boot_args_pa): the 64-bit entry pstart calls */
	u64_t low_intstack;		/* validated first byte of the BSP stack */
	u64_t low_eintstack;		/* unslid VA of the boot CPU's early stack top (pstart's rsp) */
	char version[160];		/* the kernel's version string (_version) */
};

/* 0, or -ENOEXEC: not an x86_64 MH_EXECUTE kernel this parser accepts. Only reads file (size bytes, caller-owned). */
int macho_x86_parse(struct xnu_image *img, const void *file, unsigned long size);
/* Iterate nonempty segments of the checked immutable file. Start at sizeof(struct mh64). */
const struct seg64 *xnu_payload_next_segment(const struct xnu_image *img, u64_t *offset);
/* Copy the segments' file bytes to dst (where vmlow will live), the rest zero. cap >= vmhigh - vmlow. */
int macho_x86_stage(struct xnu_image *img, void *dst, unsigned long cap);
/* The unslid value of an N_SECT symbol, 0 when there is none. */
u64_t macho_x86_sym(const struct xnu_image *img, const char *name);
/*
 * Parse, then check that the payload is the kernel this xnu.ko serves (version, release, the linux64 host devices'
 * symbols, local relocations). 0, -ENOEXEC (not a kernel), or -EPROTO (another kernel or ABI). Fills p.
 */
int xnu_payload_check(struct xnu_payload *p, const void *file, unsigned long size);
/* Optional direct-entry ABI in an already checked xnu_payload. */
int xnu_payload_direct_entry(const struct xnu_payload *p, u64_t *va);
/*
 * Slide the image macho_x86_stage put at dst (dst = vmlow) by slide, as Apple's booter does with KASLR and as
 * Beringia's loader does (loader/macho.c): the local relocations (64- and 32-bit, absolute, not extern) and the
 * segment and section addresses in the staged Mach-O header, which XNU reads back (getsegbynamefromheader).
 * XNULINUX 2026-12-11. DIRECT also retires staged LC_DYSYMTAB local relocation
 * fields after applying the fixups, including at slide 0. Returns 0 or a negative error; dst is unspecified after a failure. The payload must be the checked one.
 */
int macho_x86_slide(const struct xnu_payload *p, void *dst, unsigned long cap, u64_t slide);
