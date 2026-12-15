/* SPDX-License-Identifier: BSD-2-Clause */
#include "range_check.h"
static enum xnul_range_status sample(const struct xnul_mem_caps *c,
 const struct xnul_mem_snapshot *s,uint64_t a,enum xnul_mem_type first)
{
 enum xnul_mem_type t;
 enum xnul_lookup_status r=xnul_mtrr_lookup(c,s,a,1,&t);
 if(r==XNUL_LOOKUP_INVALID)return XNUL_RANGE_INVALID;
 if(r!=XNUL_LOOKUP_OK)return XNUL_RANGE_HOLD;
 return t==first?XNUL_RANGE_OK:XNUL_RANGE_MIXED;
}
enum xnul_range_status xnul_mtrr_page_type(const struct xnul_mem_caps *c,
 const struct xnul_mem_snapshot *s,uint64_t base,unsigned shift,unsigned common,
 enum xnul_mem_type *out)
{
 if(!c||!s||!out||common>1||(shift!=12&&shift!=21&&shift!=30)||
    c->phys_bits<32||c->phys_bits>52)return XNUL_RANGE_INVALID;
 uint64_t size=1ULL<<shift,limit=1ULL<<c->phys_bits;
 if((base&(size-1))||base>=limit||size>limit-base)return XNUL_RANGE_INVALID;
 if(!common||c->owner!=XNUL_MEM_STANDALONE||!c->mtrr)return XNUL_RANGE_HOLD;
 if(s->count>XNUL_MTRR_SNAPSHOT_MAX)return XNUL_RANGE_INVALID;
 /* Validate every variable range, including those shadowed by fixed ranges. */
 struct xnul_mtrr_range ranges[XNUL_MTRR_SNAPSHOT_MAX];
 for(unsigned i=0;i<s->count;i++)
  if(xnul_mtrr_decode(c,s->variable[i][0],s->variable[i][1],s->wc_supported,&ranges[i])!=XNUL_MEM_OK)
   return XNUL_RANGE_INVALID;
 enum xnul_mem_type first;
 enum xnul_lookup_status r=xnul_mtrr_lookup(c,s,base,1,&first);
 if(r==XNUL_LOOKUP_INVALID)return XNUL_RANGE_INVALID;
 if(r!=XNUL_LOOKUP_OK)return XNUL_RANGE_HOLD;
 uint64_t end=base+size;
 if(s->enabled&&s->fixed_enabled)
  for(uint64_t a=base+4096;a<end&&a<=0x100000ULL;a+=4096){
   enum xnul_range_status v=sample(c,s,a,first);if(v!=XNUL_RANGE_OK)return v;
  }
 if(s->enabled)
  for(unsigned i=0;i<s->count;i++)if(ranges[i].valid){
   uint64_t a=ranges[i].base,b=a+ranges[i].length;
   if(a>base&&a<end){enum xnul_range_status v=sample(c,s,a,first);if(v!=XNUL_RANGE_OK)return v;}
   if(b>base&&b<end){enum xnul_range_status v=sample(c,s,b,first);if(v!=XNUL_RANGE_OK)return v;}
  }
 *out=first;return XNUL_RANGE_OK;
}
