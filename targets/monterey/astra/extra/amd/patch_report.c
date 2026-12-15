/* SPDX-License-Identifier: BSD-2-Clause */
#include "patch_report.h"
/* Decode metadata only. The origin is supplied by the owning environment;
 * a numeric patch level alone never establishes hardware qualification. */
enum xnul_patch_status
xnul_amd_patch_report(uint64_t raw,enum xnul_patch_origin origin,struct xnul_patch_report *out)
{
 if(!out||origin<XNUL_PATCH_TCG_MODEL||origin>XNUL_PATCH_LINUX_VIRTUAL_REPORT)
  return XNUL_PATCH_INVALID;
 struct xnul_patch_report p={0};
 p.origin=origin;p.host_owned=origin!=XNUL_PATCH_TCG_MODEL;
 p.raw_low=(uint32_t)raw;p.raw_high=(uint32_t)(raw>>32);
 if(!p.raw_high&&p.raw_low&&p.raw_low!=UINT32_MAX){
  p.valid=1;p.revision=p.raw_low;
 }
 *out=p;return XNUL_PATCH_OK;
}
