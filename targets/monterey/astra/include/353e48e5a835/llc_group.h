/* SPDX-License-Identifier: BSD-2-Clause */
#ifndef XNUL_LLC_GROUP_H
#define XNUL_LLC_GROUP_H
#include <stdint.h>
enum xnul_llc_status { XNUL_LLC_OK, XNUL_LLC_INVALID, XNUL_LLC_UNQUALIFIED };
struct xnul_llc_group {
 uint32_t threads_per_core,cores_per_group,threads_per_group,groups_per_package;
};
/* Homogeneous, fully populated package only. A cache group is not a die ID. */
enum xnul_llc_status xnul_llc_group_plan(uint32_t cores,uint32_t threads,
 uint32_t package_cores,uint32_t package_threads,uint32_t sharing,
 struct xnul_llc_group *);
#endif
