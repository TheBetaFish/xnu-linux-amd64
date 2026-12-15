/* SPDX-License-Identifier: BSD-2-Clause */
#include "llc_group.h"
enum xnul_llc_status xnul_llc_group_plan(uint32_t cores,uint32_t threads,
 uint32_t package_cores,uint32_t package_threads,uint32_t sharing,
 struct xnul_llc_group *out)
{
 if(!out||!cores||!threads||!package_cores||!package_threads||!sharing||
    cores>threads||package_cores>package_threads||threads%cores||
    package_threads%package_cores)return XNUL_LLC_INVALID;
 if(cores!=package_cores||threads!=package_threads||sharing>threads)
  return XNUL_LLC_UNQUALIFIED;
 uint32_t smt=threads/cores;
 if(sharing%smt||threads%sharing)return XNUL_LLC_UNQUALIFIED;
 struct xnul_llc_group p={smt,sharing/smt,sharing,threads/sharing};
 *out=p;return XNUL_LLC_OK;
}
