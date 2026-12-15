/* SPDX-License-Identifier: BSD-2-Clause */
#include "tsc_feature.h"
enum xnul_discovery_status
xnul_amd_tsc_feature(xnul_read_cpuid read,void *ctx,struct xnul_tsc_feature *out)
{
 struct xnul_regs r;
 struct xnul_tsc_feature p={0};
 if(!read||!out)return XNUL_INCONSISTENT;
 if(!read(ctx,0,0,&r))return XNUL_INCOMPLETE;
 if(r.b!=0x68747541||r.d!=0x69746e65||r.c!=0x444d4163)return XNUL_UNSUPPORTED;
 if(!read(ctx,0x80000000,0,&r)||r.a<0x80000001)return XNUL_INCOMPLETE;
 uint32_t max=r.a;
 if(!read(ctx,0x80000001,0,&r))return XNUL_INCOMPLETE;
 p.raw_ext=((uint64_t)r.c<<32)|r.d;
 /* XNU reserves low bit 8 for invariant TSC; AMD extended leaf 1
  * may also set that bit for CMPXCHG8B. Use only power leaf 7 here. */
 p.projected=p.raw_ext&~(1ULL<<8);
 if(max>=0x80000007){
  if(!read(ctx,0x80000007,0,&r))return XNUL_INCOMPLETE;
  p.power_valid=1;p.power_edx=r.d;p.invariant=(r.d>>8)&1;
  p.projected|=(uint64_t)p.invariant<<8;
 }
 *out=p;return XNUL_OK;
}
