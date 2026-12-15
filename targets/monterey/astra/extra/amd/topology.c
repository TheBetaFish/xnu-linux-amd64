/* SPDX-License-Identifier: BSD-2-Clause */
#include "topology.h"
enum xnul_discovery_status xnul_apic_topology_probe(xnul_read_cpuid read,void *ctx,struct xnul_apic_topology *out)
{
 struct xnul_regs r;
 struct xnul_apic_topology p={0};
 if(!read||!out)return XNUL_INCONSISTENT;
 if(!read(ctx,0,0,&r))return XNUL_INCOMPLETE;
 if(r.a<0xb)return XNUL_UNSUPPORTED;
 /* The contract covers exactly the two-level CPUID.B topology. */
 unsigned seen=0;
 for(unsigned i=0;i<3;i++){
  if(!read(ctx,0xb,i,&r))return XNUL_INCOMPLETE;
  unsigned type=(r.c>>8)&255,n=r.b&65535,shift=r.a&31;
  if(i==0)p.apic=r.d;
  if(r.d!=p.apic)return XNUL_INCONSISTENT;
  if(!type&&!n){
   if(seen!=3)return XNUL_INCOMPLETE;
   if(p.logical_per_package<p.threads_per_core||
      p.logical_per_package%p.threads_per_core||
      p.package_shift<p.smt_shift)return XNUL_INCONSISTENT;
   uint32_t mask=(1u<<p.package_shift)-1;
   p.thread_id=p.apic&((1u<<p.smt_shift)-1);
   p.core_id=(p.apic&mask)>>p.smt_shift;
   p.package_id=p.apic>>p.package_shift;
   *out=p;return XNUL_OK;
  }
  if(!n||n>(1u<<shift))return XNUL_INCONSISTENT;
  if(type==1&&seen==0){p.threads_per_core=n;p.smt_shift=shift;seen=1;}
  else if(type==2&&seen==1){p.logical_per_package=n;p.package_shift=shift;seen=3;}
  else return XNUL_UNSUPPORTED;
 }
 return XNUL_INCOMPLETE;
}
