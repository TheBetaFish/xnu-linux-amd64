/* SPDX-License-Identifier: BSD-2-Clause */
#ifndef XNUL_MACHINE_PLAN_H
#define XNUL_MACHINE_PLAN_H
#include "cpu_discovery.h"
enum xnul_plan_status { XNUL_PLAN_OK, XNUL_PLAN_VENDOR, XNUL_PLAN_GEOMETRY, XNUL_PLAN_TOPOLOGY };
enum xnul_geometry_mode { XNUL_NATIVE_ONLY, XNUL_EXPLICIT_TCG_FIXTURE };
/* Slots deliberately match the pinned i386_cpu_info cache enum. */
struct xnul_machine_plan {
 uint32_t family,model,stepping,cores,threads,line,l2_ways;
 uint32_t size[5],sharing[5],partitions[5],origin;
};
enum xnul_plan_status xnul_amd_plan(const struct xnul_cpu *,enum xnul_geometry_mode,struct xnul_machine_plan *);
#endif
