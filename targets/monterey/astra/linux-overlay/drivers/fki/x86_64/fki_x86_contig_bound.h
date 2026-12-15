/* SPDX-License-Identifier: GPL-2.0-only */
#ifndef FKI_X86_CONTIG_BOUND_H
#define FKI_X86_CONTIG_BOUND_H

#include <asm/xnufusion_mm.h>

struct fki_region;

/* Internal, same built-in FKI owner. Pass the original live first region,
 * on the dedicated kthread, after staging and plan admission. Only loan 0
 * is supplied by this API. The caller relinquishes all aliases on submission.
 * Hostcall replies never consume the grant. Only after joining the worker
 * may v2 or a matching free clear the slot. On failure, the caller frees
 * any remaining live slot. The caller retains the slot storage and
 * serializes reuse against the submitter and all stop callers. A retained
 * binding belongs only to the provider and blocks the next allocation.
 */
int fki_x86_bind_first_loan(struct fki_region *region, u64 generation,
			    const struct xnufusion_mm_span *spans, size_t nr_spans,
			    struct xnufusion_mm_binding **out);

/* One attempt; -EBUSY/-EAGAIN retains pending ownership, other errors are
 * persistent allocator failures. No timer or independent reclaimer runs.
 */
int fki_x86_contig_retry(void);

/* Sleepable cancellation by the synchronous submitter. This requests a
 * veto or recall only. The caller still flushes the exact worker item.
 */
void fki_x86_cancel_first(u64 generation);

/* Recall and join an active built-in first-start submission. */
void fki_x86_stop_first(void);

#endif
