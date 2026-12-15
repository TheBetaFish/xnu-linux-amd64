/* SPDX-License-Identifier: BSD-2-Clause */
#ifndef XNUL_XSTATE_PLAN_H
#define XNUL_XSTATE_PLAN_H
#include "cpu_discovery.h"
enum xnul_xstate_status { XNUL_XSTATE_OK, XNUL_XSTATE_READ, XNUL_XSTATE_INVALID, XNUL_XSTATE_LAYOUT };
struct xnul_xstate_plan {
 uint32_t leaf0[4],leaf1[4],ymm[4];
 uint32_t xsave,osxsave,avx,has_ymm,standard_avx_size,host_owned;
};
enum xnul_xstate_status xnul_xstate_probe(xnul_read_cpuid,void *,unsigned,struct xnul_xstate_plan *);
#endif
