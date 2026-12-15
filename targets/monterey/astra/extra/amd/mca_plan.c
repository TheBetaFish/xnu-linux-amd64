/* SPDX-License-Identifier: BSD-2-Clause */
#include "mca_plan.h"
/* Enumeration only. Never infer bank count or ownership from CPU family. */
enum xnul_mca_status
xnul_mca_probe(xnul_read_cpuid read,void *ctx,enum xnul_mca_context mode,struct xnul_mca_plan *out)
{
 if(!read||!out||(mode!=XNUL_MCA_STANDALONE&&mode!=XNUL_MCA_HOSTED))return XNUL_MCA_INVALID;
 struct xnul_mca_plan p={0};struct xnul_regs r;
 p.context=mode;p.host_owned=mode==XNUL_MCA_HOSTED;
 if(!read(ctx,0,0,&r))return XNUL_MCA_READ;
 p.max_basic=r.a;
 if(r.b==0x756e6547&&r.d==0x49656e69&&r.c==0x6c65746e)p.vendor=XNUL_INTEL;
 else if(r.b==0x68747541&&r.d==0x69746e65&&r.c==0x444d4163)p.vendor=XNUL_AMD;
 else return XNUL_MCA_UNKNOWN;
 if(p.max_basic<1||p.max_basic>=0x80000000u)return XNUL_MCA_INVALID;
 if(!read(ctx,1,0,&r))return XNUL_MCA_READ;
 uint32_t base=(r.a>>8)&15;
 p.family=base==15?base+((r.a>>20)&255):base;
 p.model=(r.a>>4)&15;
 if(base==15||(p.vendor==XNUL_INTEL&&base==6))p.model|=((r.a>>16)&15)<<4;
 p.stepping=r.a&15;p.mce=(r.d>>7)&1;p.mca=(r.d>>14)&1;
 if(!read(ctx,0x80000000,0,&r))return XNUL_MCA_READ;
 p.max_ext=r.a;
 if(p.max_ext<0x80000000u)return XNUL_MCA_INVALID;
 if(p.vendor==XNUL_AMD&&p.max_ext>=0x80000007u){
  if(!read(ctx,0x80000007,0,&r))return XNUL_MCA_READ;
  p.ext7_ebx=r.b;p.smca=(r.b>>3)&1;p.overflow_recovery=r.b&1;p.succor=(r.b>>1)&1;
 }
 if(p.smca&&!p.mca)return XNUL_MCA_INVALID;
 if(p.mca&&p.mce){
  if(p.vendor==XNUL_INTEL)p.layout=XNUL_MCA_INTEL;
  else if(p.smca)p.layout=XNUL_MCA_AMD_SCALABLE;
  else if(p.family==0x17||p.family==0x19)p.layout=XNUL_MCA_AMD_UNQUALIFIED;
  else p.layout=XNUL_MCA_AMD_LEGACY;
 } else if(p.mca||p.mce) return XNUL_MCA_INVALID;
 *out=p;return XNUL_MCA_OK;
}
