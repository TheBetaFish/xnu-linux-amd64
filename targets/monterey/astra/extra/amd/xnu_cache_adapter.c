/* SPDX-License-Identifier: BSD-2-Clause */
/* Candidate adapter for the pinned XNU 8020.140.41 layout.
 * Data projection only; no CPU admission, MSR access or mitigation policy. */
#include <i386/cpuid.h>
#include "machine_plan.h"
_Static_assert(Lnone==0&&L1I==1&&L1D==2&&L2U==3&&L3U==4&&LCACHE_MAX==5,"cache ABI");
enum xnul_plan_status xnul_amd_cache_project(i386_cpu_info_t *,const struct xnul_cpu *,enum xnul_geometry_mode);
enum xnul_plan_status xnul_amd_cache_project(i386_cpu_info_t *info,const struct xnul_cpu *cpu,enum xnul_geometry_mode mode){
 struct xnul_machine_plan p;
 enum xnul_plan_status status=xnul_amd_plan(cpu,mode,&p);
 if(status!=XNUL_PLAN_OK)return status;
 if(p.family>255||p.model>255||p.stepping>255)return XNUL_PLAN_VENDOR;
 info->cpuid_family=(uint8_t)p.family;info->cpuid_model=(uint8_t)p.model;info->cpuid_stepping=(uint8_t)p.stepping;
 info->core_count=p.cores;info->thread_count=p.threads;
 info->cpuid_cores_per_package=p.cores;info->cpuid_logical_per_package=p.threads;
 for(unsigned i=0;i<LCACHE_MAX;i++){info->cache_size[i]=p.size[i];info->cache_sharing[i]=p.sharing[i];info->cache_partitions[i]=p.partitions[i];}
 info->cache_linesize=p.line;info->cpuid_cache_linesize=p.line;
 info->cpuid_cache_size=p.size[L2U]/1024;info->cpuid_cache_L2_associativity=p.l2_ways;
 return XNUL_PLAN_OK;
}
