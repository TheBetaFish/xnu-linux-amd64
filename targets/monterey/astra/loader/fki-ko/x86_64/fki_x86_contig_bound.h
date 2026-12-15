/* SPDX-License-Identifier: GPL-2.0-only */
#ifndef FKI_X86_CONTIG_BOUND_H
#define FKI_X86_CONTIG_BOUND_H

#include <asm/xnufusion_mm.h>

struct fki_region;

/* Internal, same built-in FKI owner. Pass the original live first region,
 * on the dedicated kthread, after staging and plan admission. Only loan 0
 * is supplied by this API. A staged VA survives CPU unuse and MM teardown
 * until the loader's normal fki_contig_free. If binding destruction returns
 * -EBUSY, its lifecycle owner retains it and retries after loader shutdown.
 */
int fki_x86_bind_first_loan(struct fki_region *region, u64 generation,
			    const struct xnufusion_mm_span *spans, size_t nr_spans,
			    struct xnufusion_mm_binding **out);

/* One attempt; -EBUSY/-EAGAIN retains pending ownership, other errors are
 * persistent allocator failures. No timer or independent reclaimer runs.
 */
int fki_x86_contig_retry(void);

#endif
