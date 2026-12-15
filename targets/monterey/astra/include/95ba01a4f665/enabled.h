/* SPDX-License-Identifier: BSD-2-Clause */
#ifndef XNUL_XSTATE_ENABLED_H
#define XNUL_XSTATE_ENABLED_H
#include "xstate_plan.h"
typedef int (*xnul_read_xcr0)(void *,uint64_t *);
struct xnul_xstate_enabled {
 uint64_t xcr0;
 uint32_t osxsave,valid,standard_size,xnu_avx_layout_match,host_owned;
};
/* Standard XSAVE base/YMM/MPX/PKRU observation only. No state changes. */
enum xnul_xstate_status xnul_xstate_enabled(xnul_read_cpuid,xnul_read_xcr0,void *,unsigned,struct xnul_xstate_enabled *);
#endif
