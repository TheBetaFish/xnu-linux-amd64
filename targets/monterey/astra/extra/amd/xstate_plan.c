/* SPDX-License-Identifier: BSD-2-Clause */
#include "xstate_plan.h"
static void copy(uint32_t *p,const struct xnul_regs *r){p[0]=r->a;p[1]=r->b;p[2]=r->c;p[3]=r->d;}
enum xnul_xstate_status xnul_xstate_probe(xnul_read_cpuid read,void *ctx,unsigned hosted,struct xnul_xstate_plan *out)
{
 if(!read||!out||hosted>1)return XNUL_XSTATE_INVALID;
 struct xnul_xstate_plan p={0};struct xnul_regs r;
 p.host_owned=hosted;
 if(!read(ctx,0,0,&r))return XNUL_XSTATE_READ;
 uint32_t max=r.a;
 if(max<1||max>=0x80000000u)return XNUL_XSTATE_INVALID;
 if(!read(ctx,1,0,&r))return XNUL_XSTATE_READ;
 p.xsave=(r.c>>26)&1;p.osxsave=(r.c>>27)&1;p.avx=(r.c>>28)&1;
 if(!p.xsave){
  if(p.osxsave||p.avx)return XNUL_XSTATE_INVALID;
  *out=p;return XNUL_XSTATE_OK;
 }
 if(max<13)return XNUL_XSTATE_INVALID;
 if(!read(ctx,13,0,&r))return XNUL_XSTATE_READ;
 copy(p.leaf0,&r);
 if(!(r.a&1)||r.b<576||r.c<r.b)return XNUL_XSTATE_LAYOUT;
 p.has_ymm=(r.a>>2)&1;
 if(p.avx!=p.has_ymm||(p.has_ymm&&!(r.a&2)))return XNUL_XSTATE_LAYOUT;
 if(!read(ctx,13,1,&r))return XNUL_XSTATE_READ;
 copy(p.leaf1,&r);
 if(p.has_ymm){
  if(!read(ctx,13,2,&r))return XNUL_XSTATE_READ;
  copy(p.ymm,&r);
  /* XNU Monterey uses standard (not compacted) XSAVE for AVX. */
  if(r.a!=256||r.b!=576||(r.c&1)||p.leaf0[2]<832)return XNUL_XSTATE_LAYOUT;
  p.standard_avx_size=r.a+r.b;
 }
 *out=p;return XNUL_XSTATE_OK;
}
