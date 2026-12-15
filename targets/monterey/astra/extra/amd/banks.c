/* SPDX-License-Identifier: BSD-2-Clause */
#include "banks.h"
/* Explicit QEMU legacy bank fixture only, not native AMD SMCA.
 * Do not clear error status or program controls. */
enum xnul_mca_status xnul_mca_tcg_snapshot(const struct xnul_mca_plan *c,xnul_mca_read_reg read,void *ctx,struct xnul_mca_snapshot *out)
{
 if(!c||!read||!out)return XNUL_MCA_INVALID;
 if(c->context!=XNUL_MCA_STANDALONE||c->host_owned||c->smca||
    c->vendor!=XNUL_AMD||c->layout!=XNUL_MCA_AMD_UNQUALIFIED||
    !c->mca||!c->mce)return XNUL_MCA_INVALID;
 struct xnul_mca_snapshot p={0};
 if(!read(ctx,0x179,&p.cap)||!read(ctx,0x17a,&p.status))return XNUL_MCA_READ;
 p.count=p.cap&255;p.ctl_present=(p.cap>>8)&1;
 if(p.count!=10)return XNUL_MCA_INVALID;
 if(p.ctl_present&&!read(ctx,0x17b,&p.ctl))return XNUL_MCA_READ;
 for(unsigned i=0;i<p.count;i++){
  struct xnul_mca_bank *b=&p.bank[i];uint32_t id=0x400+4*i;
  if(!read(ctx,id,&b->ctl)||!read(ctx,id+1,&b->status))return XNUL_MCA_READ;
  if(b->status&(1ULL<<63)){
   p.valid_count++;
   if((b->status&(1ULL<<58))&&!read(ctx,id+2,&b->addr))return XNUL_MCA_READ;
   if((b->status&(1ULL<<59))&&!read(ctx,id+3,&b->misc))return XNUL_MCA_READ;
  }
 }
 *out=p;return XNUL_MCA_OK;
}
