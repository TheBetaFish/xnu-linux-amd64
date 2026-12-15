/* SPDX-License-Identifier: BSD-2-Clause */
#include "tlb_plan.h"
enum xnul_discovery_status
xnul_amd_tlb_probe(xnul_read_cpuid read, void *ctx, struct xnul_tlb_plan *out)
{
    struct xnul_regs r;
    struct xnul_tlb_plan p = {0};
    if (!read || !out) return XNUL_INCONSISTENT;
    if (!read(ctx,0,0,&r)) return XNUL_INCOMPLETE;
    if (r.b!=0x68747541 || r.d!=0x69746e65 || r.c!=0x444d4163) return XNUL_UNSUPPORTED;
    if (!read(ctx,0x80000000,0,&r) || r.a<0x80000006) return XNUL_INCOMPLETE;
    for (unsigned level=0; level<2; ++level) {
        if (!read(ctx,0x80000005+level,0,&r)) return XNUL_INCOMPLETE;
        p.raw[2*level]=r.a; p.raw[2*level+1]=r.b;
        for (unsigned page=0; page<2; ++page) {
            uint32_t v=page?r.a:r.b;
            unsigned mask=level?0xfff:0xff;
            unsigned shift=level?12:8;
            for (unsigned kind=0; kind<2; ++kind) {
                unsigned half=(v>>(16*kind))&0xffff;
                unsigned count=half&mask, assoc=half>>shift;
                /* A zero count cannot establish capacity. No L2 fallback. */
                if (count && !assoc) return XNUL_INCONSISTENT;
                p.entries[kind][page][level]=count;
                if (count) p.valid|=1u<<(kind*4+page*2+level);
            }
        }
    }
    *out=p;
    return XNUL_OK;
}
