/* SPDX-License-Identifier: BSD-2-Clause */
#include "snapshot.h"
/* Only a caller with explicit standalone ownership may supply a reader.
 * No register writes, no effective-type or alias-accounting claim. */
enum xnul_mem_status xnul_mem_snapshot(const struct xnul_mem_caps *c,xnul_mem_read_reg read,void *ctx,struct xnul_mem_snapshot *out)
{
 if(!c||!read||!out)return XNUL_MEM_INVALID;
 if(c->owner!=XNUL_MEM_STANDALONE)return XNUL_MEM_UNSUPPORTED;
 if(!c->pat||!c->mtrr)return XNUL_MEM_UNSUPPORTED;
 struct xnul_mem_snapshot p={0};struct xnul_pat_view view;
 if(!read(ctx,0x277,&p.pat)||!read(ctx,0xfe,&p.cap)||!read(ctx,0x2ff,&p.def))return XNUL_MEM_READ;
 if(xnul_pat_decode(p.pat,&view)!=XNUL_MEM_OK)return XNUL_MEM_INVALID;
 p.pat_valid=1;p.count=p.cap&255;p.fixed_supported=(p.cap>>8)&1;p.wc_supported=(p.cap>>10)&1;
 p.enabled=(p.def>>11)&1;p.fixed_enabled=(p.def>>10)&1;
 if(p.count>XNUL_MTRR_SNAPSHOT_MAX||(p.fixed_enabled&&!p.fixed_supported))return XNUL_MEM_INVALID;
 for(unsigned i=0;i<p.count;i++){
  if(!read(ctx,0x200+2*i,&p.variable[i][0])||!read(ctx,0x201+2*i,&p.variable[i][1]))return XNUL_MEM_READ;
  struct xnul_mtrr_range range;
  if(xnul_mtrr_decode(c,p.variable[i][0],p.variable[i][1],p.wc_supported,&range)!=XNUL_MEM_OK)return XNUL_MEM_INVALID;
 }
 if(p.fixed_supported){
  const uint32_t ids[11]={0x250,0x258,0x259,0x268,0x269,0x26a,0x26b,0x26c,0x26d,0x26e,0x26f};
  for(unsigned i=0;i<11;i++)if(!read(ctx,ids[i],&p.fixed[i]))return XNUL_MEM_READ;
 }
 *out=p;return XNUL_MEM_OK;
}
