/* SPDX-License-Identifier: BSD-2-Clause */
#include "lookup.h"
static int valid(unsigned t,unsigned wc){
 return t==XNUL_UC||(t==XNUL_WC&&wc)||t==XNUL_WT||t==XNUL_WP||t==XNUL_WB;
}
enum xnul_lookup_status xnul_mtrr_lookup(const struct xnul_mem_caps *c,
 const struct xnul_mem_snapshot *s,uint64_t address,unsigned common_layout,enum xnul_mem_type *out)
{
 if(!c||!s||!out||common_layout>1||c->phys_bits<32||c->phys_bits>52)return XNUL_LOOKUP_INVALID;
 if(c->owner!=XNUL_MEM_STANDALONE||!common_layout||!c->mtrr)return XNUL_LOOKUP_UNQUALIFIED;
 if(address>=(1ULL<<c->phys_bits)||s->count>XNUL_MTRR_SNAPSHOT_MAX||
    s->count!=(s->cap&255)||s->fixed_supported!=((s->cap>>8)&1)||
    s->wc_supported!=((s->cap>>10)&1)||s->enabled!=((s->def>>11)&1)||
    s->fixed_enabled!=((s->def>>10)&1)||(s->fixed_enabled&&!s->fixed_supported))return XNUL_LOOKUP_INVALID;
 if(s->def&~0xcffULL)return XNUL_LOOKUP_INVALID;
 if(!valid(s->def&255,s->wc_supported))return XNUL_LOOKUP_INVALID;
 if(!s->enabled){*out=XNUL_UC;return XNUL_LOOKUP_OK;}
 if(s->fixed_enabled&&address<0x100000){
  unsigned n,b;
  if(address<0x80000){n=0;b=address>>16;}
  else if(address<0xc0000){n=1+((address-0x80000)>>17);b=(address&0x1ffff)>>14;}
  else{n=3+((address-0xc0000)>>15);b=(address&0x7fff)>>12;}
  unsigned t=(s->fixed[n]>>(b*8))&255;
  if(!valid(t,s->wc_supported))return XNUL_LOOKUP_UNQUALIFIED;
  *out=t;return XNUL_LOOKUP_OK;
 }
 unsigned types=0;
 for(unsigned i=0;i<s->count;i++){
  struct xnul_mtrr_range r;
  if(xnul_mtrr_decode(c,s->variable[i][0],s->variable[i][1],s->wc_supported,&r)!=XNUL_MEM_OK)
   return XNUL_LOOKUP_INVALID;
  if(r.valid&&address>=r.base&&address-r.base<r.length)types|=1u<<r.type;
 }
 if(!types){*out=s->def&255;return XNUL_LOOKUP_OK;}
 if(types&1){*out=XNUL_UC;return XNUL_LOOKUP_OK;}
 if(types==((1u<<XNUL_WB)|(1u<<XNUL_WT))){*out=XNUL_WT;return XNUL_LOOKUP_OK;}
 if(types&(types-1))return XNUL_LOOKUP_CONFLICT;
 for(unsigned t=0;t<8;t++)if(types==(1u<<t)){*out=t;return XNUL_LOOKUP_OK;}
 return XNUL_LOOKUP_INVALID;
}
