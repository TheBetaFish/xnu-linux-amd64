/* SPDX-License-Identifier: BSD-2-Clause */
#include "mca_lifecycle.h"
/* A strictly bounded legacy QEMU TCG UP fixture. This is a read-only
 * readiness calculation, not a native AMD SMCA or hosted MCA policy.
 * Preserve every observed error; no clearing, programming or enable callback. */
enum xnul_mca_lifecycle_status xnul_mca_lifecycle(
 const struct xnul_mca_plan *c,const struct xnul_mca_snapshot *s,
 const struct xnul_mca_requirements *r,unsigned cr4_mce,struct xnul_mca_lifecycle *out)
{
 if(!c||!s||!r||!out||cr4_mce>1||r->idt_ready>1||r->storage_ready>1||r->reporter_ready>1)
  return XNUL_MCA_LIFE_INVALID;
 if(c->context!=XNUL_MCA_STANDALONE||c->host_owned||c->vendor!=XNUL_AMD||
    c->layout!=XNUL_MCA_AMD_UNQUALIFIED||c->smca||!c->mce||!c->mca||c->family!=25||c->model!=1)
  return XNUL_MCA_LIFE_UNQUALIFIED;
 if(s->count!=10||s->count!=(s->cap&255)||s->ctl_present!=((s->cap>>8)&1)||s->reserved)
  return XNUL_MCA_LIFE_INVALID;
 unsigned valid=0;
 for(unsigned i=0;i<10;i++) valid+=(unsigned)(s->bank[i].status>>63);
 if(valid!=s->valid_count)return XNUL_MCA_LIFE_INVALID;
 if(s->status)return XNUL_MCA_LIFE_PENDING_ERROR;
 for(unsigned i=0;i<10;i++)if(s->bank[i].status)return XNUL_MCA_LIFE_PENDING_ERROR;
 if(s->cap!=0x100010aULL||s->ctl!=~0ULL)return XNUL_MCA_LIFE_CONTROL_HOLD;
 for(unsigned i=0;i<10;i++)
  if(s->bank[i].ctl!=~0ULL||s->bank[i].addr||s->bank[i].misc)
   return XNUL_MCA_LIFE_CONTROL_HOLD;
 struct xnul_mca_lifecycle z={.banks=10,.cmci=0,.requires_mce=!cr4_mce};
 if(!r->idt_ready)z.missing|=XNUL_MCA_NEED_IDT;
 if(!r->storage_ready)z.missing|=XNUL_MCA_NEED_STORAGE;
 if(!r->reporter_ready)z.missing|=XNUL_MCA_NEED_REPORTER;
 *out=z;return XNUL_MCA_LIFE_OK;
}
