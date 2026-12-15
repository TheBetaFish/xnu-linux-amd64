/* SPDX-License-Identifier: BSD-2-Clause */
#include "membership.h"
enum xnul_discovery_status xnul_validate_membership(
 const struct xnul_observed_cpu *cpu,uint32_t count,struct xnul_membership *out)
{
 if(!cpu||!out||!count||count>XNUL_MEMBERS_MAX)return XNUL_INCONSISTENT;
 struct xnul_domain d[XNUL_MEMBERS_MAX];
 uint64_t known=0;
 for(uint32_t i=0;i<count;i++){
  if(cpu[i].logical_index>=64)return XNUL_INCONSISTENT;
  uint64_t bit=1ULL<<cpu[i].logical_index;
  if((known&bit)||!(cpu[i].observed_members&bit))return XNUL_INCONSISTENT;
  known|=bit;
  if(xnul_domain_plan(&cpu[i].topo,cpu[i].addressable_slots,&d[i])!=XNUL_OK)
   return XNUL_INCONSISTENT;
  for(uint32_t j=0;j<i;j++)if(cpu[j].topo.apic==cpu[i].topo.apic)return XNUL_INCONSISTENT;
 }
 /* Validate the whole snapshot before writing any output. */
 for(uint32_t i=0;i<count;i++){
  uint64_t mask=0;
  uint32_t package=0,core=0,group=0;
  for(uint32_t j=0;j<count;j++){
   if(d[i].package==d[j].package){
    if(cpu[i].topo.package_shift!=cpu[j].topo.package_shift||
       cpu[i].topo.smt_shift!=cpu[j].topo.smt_shift||
       cpu[i].topo.logical_per_package!=cpu[j].topo.logical_per_package||
       cpu[i].topo.threads_per_core!=cpu[j].topo.threads_per_core)
      return XNUL_INCONSISTENT;
    package++;
    if(d[i].core==d[j].core)core++;
   }
   if(d[i].cache==d[j].cache){
    if(d[i].package!=d[j].package||d[i].cache_shift!=d[j].cache_shift||
       cpu[i].addressable_slots!=cpu[j].addressable_slots)return XNUL_INCONSISTENT;
    group++;mask|=1ULL<<cpu[j].logical_index;
   }
  }
  if(package!=cpu[i].topo.logical_per_package||
     core!=cpu[i].topo.threads_per_core||
     !group||group>cpu[i].addressable_slots||
     (cpu[i].observed_members&~known)||mask!=cpu[i].observed_members)
   return XNUL_INCONSISTENT;
 }
 for(uint32_t i=0;i<count;i++){
  uint32_t active=0;
  for(uint32_t j=0;j<count;j++)if(d[i].cache==d[j].cache)active++;
  out[i]=(struct xnul_membership){cpu[i].observed_members,d[i].cache,active,cpu[i].addressable_slots};
 }
 return XNUL_OK;
}
