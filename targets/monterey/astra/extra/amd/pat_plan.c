/* SPDX-License-Identifier: BSD-2-Clause */
#include "pat_plan.h"
/* Preview the pinned legacy XNU pmap slot contract only.
 * No write callback, no effective MTRR/PAT result, no alias guarantee.
 * A guarded PCD-only mapping selects UC-minus, not necessarily effective UC. */
enum xnul_mem_status xnul_pat_plan(const struct xnul_mem_caps *c,uint64_t raw,struct xnul_pat_plan *out)
{
 if(!c||!out)return XNUL_MEM_INVALID;
 if(c->owner!=XNUL_MEM_STANDALONE||!c->pat||!c->mtrr||
    (c->vendor!=XNUL_AMD&&c->vendor!=XNUL_INTEL))return XNUL_MEM_UNSUPPORTED;
 struct xnul_pat_view p;
 if(xnul_pat_decode(raw,&p)!=XNUL_MEM_OK)return XNUL_MEM_INVALID;
 if(p.type[0]!=XNUL_WB||p.type[2]!=XNUL_UCM||p.type[3]!=XNUL_UC||
    (p.type[6]!=XNUL_UCM&&p.type[6]!=XNUL_WC))return XNUL_MEM_UNSUPPORTED;
 struct xnul_pat_plan z={.before=raw,.after=(raw&~(0xffULL<<48))|(1ULL<<48),
    .needs_change=p.type[6]!=XNUL_WC,.normal_index=0,.guarded_index=2,.wc_index=6};
 *out=z;return XNUL_MEM_OK;
}
