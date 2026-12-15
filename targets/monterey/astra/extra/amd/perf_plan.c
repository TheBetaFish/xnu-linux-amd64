/* SPDX-License-Identifier: BSD-2-Clause */
#include "perf_plan.h"
enum xnul_perf_status
xnul_perf_probe(xnul_read_cpuid read,void *ctx,enum xnul_perf_context context,struct xnul_perf_plan *out)
{
 if(!read||!out||(context!=XNUL_PERF_STANDALONE&&context!=XNUL_PERF_HOSTED))return XNUL_PERF_INVALID;
 struct xnul_perf_plan p={0};struct xnul_regs r;
 p.context=context;
 if(!read(ctx,0,0,&r))return XNUL_PERF_READ;
 p.max_basic=r.a;
 if(r.b==0x756e6547&&r.d==0x49656e69&&r.c==0x6c65746e)p.vendor=XNUL_INTEL;
 else if(r.b==0x68747541&&r.d==0x69746e65&&r.c==0x444d4163)p.vendor=XNUL_AMD;
 else return XNUL_PERF_VENDOR;
 if(!read(ctx,0x80000000,0,&r))return XNUL_PERF_READ;
 p.max_ext=r.a;
 if(p.max_basic>=0x80000000u||p.max_ext<0x80000000u)return XNUL_PERF_INVALID;
 if(p.vendor==XNUL_INTEL&&p.max_basic>=0xa){
  if(!read(ctx,0xa,0,&r))return XNUL_PERF_READ;
  p.raw_intel_a[0]=r.a;p.raw_intel_a[1]=r.b;p.raw_intel_a[2]=r.c;p.raw_intel_a[3]=r.d;
  p.intel_version=r.a&255;p.intel_count=(r.a>>8)&255;p.intel_width=(r.a>>16)&255;
  if(p.intel_version>=2){p.intel_fixed_count=r.d&31;p.intel_fixed_width=(r.d>>5)&255;}
  if((p.intel_count&&(!p.intel_width||p.intel_width>64))||
     (p.intel_fixed_count&&(!p.intel_fixed_width||p.intel_fixed_width>64))||
     (!p.intel_version&&p.intel_count))return XNUL_PERF_INVALID;
  if(p.intel_version>=2&&p.intel_count)p.backend=XNUL_PERF_INTEL_REVIEW;
 }
 if(p.vendor==XNUL_AMD){
  if(p.max_ext>=0x80000001u){
   if(!read(ctx,0x80000001,0,&r))return XNUL_PERF_READ;
   p.amd_core_extension=(r.c>>23)&1;p.amd_ibs=(r.c>>10)&1;
  }
  if(p.max_ext>=0x80000022u){
   if(!read(ctx,0x80000022,0,&r))return XNUL_PERF_READ;
   p.raw_amd_22[0]=r.a;p.raw_amd_22[1]=r.b;p.raw_amd_22[2]=r.c;p.raw_amd_22[3]=r.d;
   p.amd_v2=r.a&1;p.amd_lbr_v2=(r.a>>1)&1;p.amd_freeze=(r.a>>2)&1;
   if(p.amd_v2){p.amd_core_count=r.b&15;if(!p.amd_core_count)return XNUL_PERF_INVALID;}
   if(p.amd_lbr_v2){p.amd_lbr_depth=(r.b>>4)&63;if(!p.amd_lbr_depth)return XNUL_PERF_INVALID;}
  }
  if(p.amd_core_extension||p.amd_ibs||p.amd_v2||p.amd_lbr_v2)p.backend=XNUL_PERF_AMD_REVIEW;
 }
 if(context==XNUL_PERF_HOSTED)p.backend=XNUL_PERF_HOST_OWNED;
 *out=p;return XNUL_PERF_OK;
}
