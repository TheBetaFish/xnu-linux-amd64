/* SPDX-License-Identifier: BSD-2-Clause */
#ifndef XNUL_MEMBERSHIP_H
#define XNUL_MEMBERSHIP_H
#include "domain.h"
#define XNUL_MEMBERS_MAX 64u
struct xnul_observed_cpu {
 struct xnul_apic_topology topo;
 uint32_t logical_index, addressable_slots;
 uint64_t observed_members;
};
struct xnul_membership {
 uint64_t members;
 uint32_t domain, active_count, addressable_slots;
};
/* Complete homogeneous observed packages, not physical cache qualification. */
enum xnul_discovery_status xnul_validate_membership(
 const struct xnul_observed_cpu *,uint32_t,struct xnul_membership *);
#endif
