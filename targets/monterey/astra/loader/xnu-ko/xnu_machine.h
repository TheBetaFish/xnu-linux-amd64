// SPDX-License-Identifier: APSL-2.0
/* XNULINUX 2026-12-12. xnu.ko private machine backend, selected by the target Kconfig. */
#pragma once
#include "linux64_services.h"
#include "xnu_boot.h"

struct beringia_shared;
#if defined(CONFIG_X86_FKI_INTERVAL) || defined(XNULINUX_HOSTED_V2)
/* Private within xnu.ko, no FKI or wire ABI change. */
int xnu_loader_run(void);
struct fki_region;
struct fki_first_start;
int xnu_machine_first_start(struct fki_region *first, const struct fki_first_start *start, unsigned int entry_kind);

#else
/* Where the hosted machine state lives in the staged kernel (host addresses inside XNU's RAM). */
struct xnu_machine_image {
	struct beringia_shared *shared;		/* XNU's beringia_shared */
	unsigned long long *beringia_hook;	/* XNU's beringia_hook: the machine glue's host entry */
	unsigned long long *linux64_hook;	/* XNU's linux64_hook: the services' host entry */
	unsigned long long *kernel_pdpt;	/* the bootstrap kernel PDPT (PML4[511]), 512 entries */
};

/* Before XNU runs: the host's PDPT entries 510/511 in the bootstrap tables, the shared block, both hooks. 0 or -errno. */
int xnu_machine_prepare(const struct xnu_machine_image *x, const struct linux64_mem *mem, unsigned int nmem);
/* CPU 0 into vstart on its Linux CPU; the run goes on in its thread. 0 or -errno. */
int xnu_machine_start(const struct xnu_boot_entry *e);
/* Every hosted CPU stopped and its thread joined; before XNU's RAM goes back. Idempotent. */
void xnu_machine_stop(void);
#endif
