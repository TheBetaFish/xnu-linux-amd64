/* SPDX-License-Identifier: BSD-2-Clause */
#include "machine_plan.h"
enum xnul_plan_status xnul_amd_plan(const struct xnul_cpu *c,enum xnul_geometry_mode mode,struct xnul_machine_plan *out){
 if(c->vendor!=XNUL_AMD||(c->family!=0x17&&c->family!=0x19))return XNUL_PLAN_VENDOR;
 if(!((c->geometry_complete&&c->geometry_origin==1&&c->topoext)||
      (mode==XNUL_EXPLICIT_TCG_FIXTURE&&c->geometry_origin==2&&!c->geometry_complete&&!c->topoext)))return XNUL_PLAN_GEOMETRY;
 if(!c->cores||!c->logical||!c->threads_per_core||c->logical%c->threads_per_core||c->logical/c->threads_per_core!=c->cores)return XNUL_PLAN_TOPOLOGY;
 if(c->cache_count>16)return XNUL_PLAN_GEOMETRY;
 struct xnul_machine_plan p={0};p.family=c->family;p.model=c->model;p.stepping=c->stepping;p.cores=c->cores;p.threads=c->logical;p.origin=c->geometry_origin;
 for(uint32_t i=0;i<c->cache_count;i++){
  const struct xnul_cache *x=&c->cache[i];
  unsigned slot=x->level==1?(x->type==2?1:x->type==1?2:0):x->type==3?(x->level==2?3:x->level==3?4:0):0;
  if(!slot||p.size[slot]||!x->bytes||x->bytes>UINT32_MAX||!x->line||!x->ways||!x->sets||!x->partitions||!x->sharing||x->sharing<c->threads_per_core||x->sharing%c->threads_per_core)return XNUL_PLAN_GEOMETRY;
  uint64_t factor=(uint64_t)x->line*x->ways;
  if(factor>UINT64_MAX/x->partitions)return XNUL_PLAN_GEOMETRY;
  factor*=x->partitions;
  if(x->sets>UINT64_MAX/factor||factor*x->sets!=x->bytes)return XNUL_PLAN_GEOMETRY;
  if(p.line&&p.line!=x->line)return XNUL_PLAN_GEOMETRY;
  p.line=x->line;p.size[slot]=(uint32_t)x->bytes;p.sharing[slot]=x->sharing;p.partitions[slot]=x->partitions;
  if(slot==3)p.l2_ways=x->ways;
 }
 if(!p.size[1]||!p.size[2]||!p.size[3]||!p.size[4]||p.size[3]%1024)return XNUL_PLAN_GEOMETRY;
 *out=p;return XNUL_PLAN_OK;
}
