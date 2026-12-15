/* SPDX-License-Identifier: BSD-2-Clause */
#ifndef XNUL_DOMAIN_H
#define XNUL_DOMAIN_H
#include "topology.h"
struct xnul_domain {uint32_t package,core,cache,cache_shift;};
/* Homogeneous two-level package only; callers must qualify actual cache groups. */
enum xnul_discovery_status xnul_domain_plan(const struct xnul_apic_topology *,uint32_t,struct xnul_domain *);
#endif
