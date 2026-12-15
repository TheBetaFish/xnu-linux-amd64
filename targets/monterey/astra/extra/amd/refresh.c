/* SPDX-License-Identifier: BSD-2-Clause */
#include "refresh.h"
enum xnul_xstate_status xnul_xstate_refresh_avx(
 const struct xnul_xstate_plan *before,const struct xnul_xstate_plan *after,
 const struct xnul_xstate_enabled *enabled,struct xnul_xstate_plan *out)
{
 if(!before||!after||!enabled||!out||
    before->host_owned||after->host_owned||enabled->host_owned)
  return XNUL_XSTATE_INVALID;
 if(before->xsave!=1||after->xsave!=1||
    before->osxsave!=0||after->osxsave!=1||
    before->avx!=1||after->avx!=1||
    before->has_ymm!=1||after->has_ymm!=1||
    before->standard_avx_size!=832||after->standard_avx_size!=832||
    before->leaf0[1]!=576||after->leaf0[1]!=832||
    (before->leaf0[0]&7)!=7||before->leaf0[2]<832||
    before->ymm[0]!=256||before->ymm[1]!=576||(before->ymm[2]&1)||
    enabled->osxsave!=1||enabled->valid!=1||
    enabled->xcr0!=7||enabled->standard_size!=832||
    enabled->xnu_avx_layout_match!=1)return XNUL_XSTATE_LAYOUT;
 for(unsigned i=0;i<4;i++){
  if(i!=1&&(before->leaf0[i]!=after->leaf0[i]||
            before->leaf1[i]!=after->leaf1[i]))return XNUL_XSTATE_LAYOUT;
  if(before->ymm[i]!=after->ymm[i])return XNUL_XSTATE_LAYOUT;
 }
 struct xnul_xstate_plan p=*before;
 p.osxsave=after->osxsave;
 p.leaf0[1]=after->leaf0[1];
 /* D.1 EBX is a separate observed size, not a standard-area size. */
 p.leaf1[1]=after->leaf1[1];
 *out=p;return XNUL_XSTATE_OK;
}
