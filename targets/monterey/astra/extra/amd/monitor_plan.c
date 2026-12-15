/* SPDX-License-Identifier: BSD-2-Clause */
#include "monitor_plan.h"
enum xnul_monitor_status xnul_monitor_probe(xnul_read_cpuid read,void *ctx,unsigned hosted,struct xnul_monitor_plan *out)
{
 struct xnul_monitor_plan p={0};struct xnul_regs r;
 if(!read||!out||hosted>1)return XNUL_MONITOR_INVALID;
 p.host_owned=hosted;
 if(!read(ctx,0,0,&r))return XNUL_MONITOR_READ;
 uint32_t max=r.a;
 if(max<1||max>=0x80000000u)return XNUL_MONITOR_INVALID;
 if(!read(ctx,1,0,&r))return XNUL_MONITOR_READ;
 p.advertised=(r.c>>3)&1;
 if(p.advertised&&max>=5){
  if(!read(ctx,5,0,&r))return XNUL_MONITOR_READ;
  p.leaf_present=1;p.raw[0]=r.a;p.raw[1]=r.b;p.raw[2]=r.c;p.raw[3]=r.d;
  uint32_t a=r.a&0xffff,b=r.b&0xffff;
  if(a&&b&&a<=b&&!(a&(a-1))&&!(b&(b-1))){
   p.line_valid=1;p.min_line=a;p.max_line=b;
  }
 }
 *out=p;return XNUL_MONITOR_OK;
}
