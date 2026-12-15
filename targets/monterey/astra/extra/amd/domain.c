/* SPDX-License-Identifier: BSD-2-Clause */
#include "domain.h"
/* Addressable slots may exceed active CPU counts. This result is a
 * candidate identity only; the full observed membership must agree. */
enum xnul_discovery_status
xnul_domain_plan(const struct xnul_apic_topology *a,uint32_t sharing,struct xnul_domain *out)
{
 if(!a||!out||!sharing||!a->threads_per_core||!a->logical_per_package||
    a->smt_shift>31||a->package_shift>31||a->smt_shift>a->package_shift||
    a->threads_per_core>(1u<<a->smt_shift)||
    a->logical_per_package>(1u<<a->package_shift)||
    a->logical_per_package%a->threads_per_core||
    sharing>(1u<<a->package_shift))return XNUL_INCONSISTENT;
 unsigned shift=0;
 for(uint32_t n=sharing-1;n;n>>=1)shift++;
 if(shift<a->smt_shift||shift>a->package_shift)return XNUL_INCONSISTENT;
 struct xnul_domain d={a->apic>>a->package_shift,a->apic>>a->smt_shift,a->apic>>shift,shift};
 *out=d;return XNUL_OK;
}
