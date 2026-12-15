/* SPDX-License-Identifier: BSD-2-Clause */
/* Decode reported capabilities; no MSR access, vendor remapping or feature synthesis. */
#include "cpu_discovery.h"
/* Legacy AMD leaves report capacity and line size, not sharing or sets.
 * L3 size is a range in units of 512 KiB; never promote it to exact geometry.
 * AMD CPUID Specification 25481, functions 80000005h and 80000006h. */
static int legacy_cache(struct xnul_cpu *o, uint32_t level, uint32_t type, uint32_t v){
 uint32_t line=v&255, assoc=level==1?(v>>16)&255:(v>>12)&15;
 uint64_t bytes=level==1?(uint64_t)(v>>24)*1024:level==2?(uint64_t)(v>>16)*1024:(uint64_t)(v>>18)*524288;
 if(!line||!bytes||!assoc||(line&(line-1)))return 0;
 struct xnul_cache *c=&o->cache[o->cache_count++];
 c->level=level;c->type=type;c->line=line;c->bytes=bytes;
 c->bytes_upper_exclusive=bytes+(level==3?524288:1);
 /* Zero ways/sets/partitions/sharing means unknown, not one. */
 return 1;
}
enum xnul_discovery_status xnul_discover(xnul_read_cpuid read,void *ctx,struct xnul_cpu *o){
 struct xnul_regs r,b,e,t;*o=(struct xnul_cpu){0};
 if(!read(ctx,0,0,&b)||!read(ctx,1,0,&r)||b.a<1)return XNUL_INCOMPLETE;
 if(b.b==0x756e6547&&b.d==0x49656e69&&b.c==0x6c65746e)o->vendor=XNUL_INTEL;
 else if(b.b==0x68747541&&b.d==0x69746e65&&b.c==0x444d4163)o->vendor=XNUL_AMD;
 else return XNUL_UNSUPPORTED;
 uint32_t f=(r.a>>8)&15,m=(r.a>>4)&15;
 o->family=f+(f==15?((r.a>>20)&255):0);o->model=m+((f==6||f==15)?((r.a>>16)&15)*16:0);o->stepping=r.a&15;
 if(!read(ctx,0x80000000,0,&e))return XNUL_INCOMPLETE;
 if(o->vendor==XNUL_AMD){
  if(o->family!=0x17&&o->family!=0x19)return XNUL_UNSUPPORTED;
  if(e.a<0x80000001||!read(ctx,0x80000001,0,&t))return XNUL_INCOMPLETE;
  o->topoext=!!(t.c&(1u<<22));
  if(o->topoext){if(e.a<0x8000001d)return XNUL_INCOMPLETE;o->cache_leaf=0x8000001d;}
  else {if(e.a<0x80000006)return XNUL_INCOMPLETE;o->cache_leaf=0x80000005;}
 }else{if(b.a<4)return XNUL_INCOMPLETE;o->cache_leaf=4;}
 /* For the first Zen/Intel baseline, use only complete SMT/package enumeration. */
 uint32_t leaf=b.a>=0x1f&&o->vendor==XNUL_INTEL?0x1f:0xb;
 if(b.a>=leaf){
  uint32_t smt=0,pkg=0,apic=0,shift=0,term=0;
  for(uint32_t i=0;i<32;i++){
   if(!read(ctx,leaf,i,&t))break;
   uint32_t n=t.b&65535,type=(t.c>>8)&255,s=t.a&31;
   if(!n){term=1;break;}
   if(i==0)apic=t.d;else if(t.d!=apic||s<shift)return XNUL_INCONSISTENT;
   shift=s;
   if(type==1){if(smt)return XNUL_INCONSISTENT;smt=n;}
   if(type==2){if(pkg)return XNUL_INCONSISTENT;pkg=n;}
  }
  if(term&&smt&&pkg){if(pkg<smt||pkg%smt)return XNUL_INCONSISTENT;o->logical=pkg;o->threads_per_core=smt;o->topology_leaf=leaf;}
 }
 if(!o->logical&&o->vendor==XNUL_AMD){
  if(!o->topoext||e.a<0x8000001e||!read(ctx,0x80000008,0,&t))return XNUL_INCOMPLETE;
  o->logical=(t.c&255)+1;
  if(!read(ctx,0x8000001e,0,&t))return XNUL_INCOMPLETE;
  o->threads_per_core=((t.b>>8)&255)+1;o->topology_leaf=0x8000001e;
 }
 if(!o->logical||!o->threads_per_core||o->logical%o->threads_per_core)return XNUL_INCOMPLETE;
 o->cores=o->logical/o->threads_per_core;
 if(o->vendor==XNUL_AMD&&!o->topoext){
  if(!read(ctx,0x80000005,0,&t)||!legacy_cache(o,1,1,t.c)||!legacy_cache(o,1,2,t.d))return XNUL_INCOMPLETE;
  if(!read(ctx,0x80000006,0,&t)||!legacy_cache(o,2,3,t.c))return XNUL_INCOMPLETE;
  if(t.d>>18){if(!legacy_cache(o,3,3,t.d))return XNUL_INCOMPLETE;}
  return XNUL_PARTIAL;
 }
 uint32_t seen=0;
 for(uint32_t i=0;i<16;i++){
  if(!read(ctx,o->cache_leaf,i,&t))return XNUL_INCOMPLETE;
  uint32_t type=t.a&31,level=(t.a>>5)&7;
  if(!type){if((seen&7)!=7)return XNUL_INCOMPLETE;o->geometry_complete=1;o->geometry_origin=1;return XNUL_OK;}
  if(type>3||!level||level>3)return XNUL_UNSUPPORTED;
  struct xnul_cache *x=&o->cache[o->cache_count++];
  x->level=level;x->type=type;x->line=(t.b&4095)+1;x->partitions=((t.b>>12)&1023)+1;x->ways=(t.b>>22)+1;x->sets=(uint64_t)t.c+1;x->sharing=((t.a>>14)&4095)+1;
  uint64_t factor=(uint64_t)x->line*x->partitions*x->ways;
  if(x->sets>UINT64_MAX/factor)return XNUL_INCONSISTENT;
  x->bytes=factor*x->sets;if(x->bytes==UINT64_MAX)return XNUL_INCONSISTENT;x->bytes_upper_exclusive=x->bytes+1;
  if(level==1&&type==1)seen|=1;
  if(level==1&&type==2)seen|=2;
  if(level==2&&type==3)seen|=4;
 }
 return XNUL_INCOMPLETE;
}


/* Cross-check QEMU's reported deterministic cache descriptors against its
 * independently reported legacy capacities. No feature bit is synthesized.
 * This API is for an explicitly identified, controlled TCG fixture only.
 * A successful result remains PARTIAL for native architectural qualification. */
enum xnul_discovery_status xnul_discover_tcg_cache(xnul_read_cpuid read,void *ctx,struct xnul_cpu *o){
 enum xnul_discovery_status rc=xnul_discover(read,ctx,o);
 if(rc!=XNUL_PARTIAL||o->vendor!=XNUL_AMD||o->topoext)return rc;
 struct xnul_regs t;
 if(!read(ctx,0x80000000,0,&t)||t.a<0x8000001d)return XNUL_PARTIAL;
 struct xnul_cache verified[16]={0};
 uint32_t mask=0;
 for(uint32_t i=0;i<=o->cache_count;i++){
  if(!read(ctx,0x8000001d,i,&t))return XNUL_PARTIAL;
  uint32_t type=t.a&31,level=(t.a>>5)&7;
  if(!type){
   if(i!=o->cache_count||mask!=((1u<<o->cache_count)-1))return XNUL_INCONSISTENT;
   for(uint32_t j=0;j<o->cache_count;j++)o->cache[j]=verified[j];
   o->geometry_origin=2; /* emulator-described and cross-checked, not native */
   return XNUL_PARTIAL;
  }
  if(i==o->cache_count)return XNUL_INCONSISTENT;
  uint32_t j;
  for(j=0;j<o->cache_count;j++)if(o->cache[j].type==type&&o->cache[j].level==level)break;
  if(j==o->cache_count||(mask&(1u<<j)))return XNUL_INCONSISTENT;
  mask|=1u<<j;
  struct xnul_cache *x=&verified[j];
  x->type=type;x->level=level;x->line=(t.b&4095)+1;
  x->partitions=((t.b>>12)&1023)+1;x->ways=(t.b>>22)+1;
  x->sets=(uint64_t)t.c+1;x->sharing=((t.a>>14)&4095)+1;
  uint64_t factor=(uint64_t)x->line*x->partitions*x->ways;
  if(x->sets>UINT64_MAX/factor)return XNUL_INCONSISTENT;
  x->bytes=factor*x->sets;
  if(x->line!=o->cache[j].line||x->bytes<o->cache[j].bytes||x->bytes>=o->cache[j].bytes_upper_exclusive||x->sharing>o->logical)return XNUL_INCONSISTENT;
  x->bytes_upper_exclusive=x->bytes+1;
 }
 return XNUL_PARTIAL;
}
