/* SPDX-License-Identifier: BSD-2-Clause */
#include "effective_type.h"
static int valid(unsigned t){return t==XNUL_UC||t==XNUL_WC||t==XNUL_WT||t==XNUL_WP||t==XNUL_WB;}
enum xnul_effective_status xnul_effective_type(const struct xnul_mem_caps *c,
 unsigned normal,enum xnul_mem_type m,enum xnul_mem_type p,enum xnul_mem_type *out)
{
 if(!c||!out||normal>1||!valid(m)||(!valid(p)&&p!=XNUL_UCM))return XNUL_EFFECTIVE_INVALID;
 if(c->owner!=XNUL_MEM_STANDALONE||!c->pat||!c->mtrr||!normal||
    (c->vendor!=XNUL_AMD&&c->vendor!=XNUL_INTEL))return XNUL_EFFECTIVE_HOLD;
 enum xnul_mem_type z;
 if(p==XNUL_WC)z=XNUL_WC;
 else if(p==XNUL_WB)z=m;
 else if(m==XNUL_UC)z=XNUL_UC;
 else if(p==m)z=m;
 else if(m==XNUL_WB&&(p==XNUL_WT||p==XNUL_WP))z=p;
 else if(m==XNUL_WC&&p==XNUL_UCM)z=XNUL_WC;
 else return XNUL_EFFECTIVE_HOLD;
 *out=z;return XNUL_EFFECTIVE_OK;
}
