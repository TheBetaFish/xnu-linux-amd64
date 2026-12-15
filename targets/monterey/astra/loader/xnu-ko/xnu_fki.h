// SPDX-License-Identifier: APSL-2.0
/* XNULINUX modification, 2026-12-12. Loader-side declarations from the
 * x86_64 FKI 5 call and data contract. No provider code or Linux structs.
 * CPU, platform, service lifetime and synchronous entry use the existing
 * MIT x86 header. Firmware, entropy and logging use Linux directly.
 */
#pragma once

#if defined(CONFIG_XNULINUX_FKI) && defined(CONFIG_X86_FKI_INTERVAL)
#define FKI_VERSION 5
enum { FKI_PROT_READ = 1, FKI_PROT_WRITE = 2, FKI_PROT_EXEC = 4 };

struct fki_region {
	void *va;
	unsigned long long pa, size;
	void *handle;
};

_Static_assert(sizeof(struct fki_region) == 32 &&
	       __builtin_offsetof(struct fki_region, va) == 0 &&
	       __builtin_offsetof(struct fki_region, pa) == 8 &&
	       __builtin_offsetof(struct fki_region, size) == 16 &&
	       __builtin_offsetof(struct fki_region, handle) == 24,
	       "FKI 5 x86_64 loan slot");

int fki_version(void);
int fki_contig_alloc(unsigned long, struct fki_region *);
void fki_contig_free(struct fki_region *);
#else
#include "../fki-ko/fki.h"
#endif
