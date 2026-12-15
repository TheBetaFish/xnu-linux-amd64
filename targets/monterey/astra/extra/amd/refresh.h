/* SPDX-License-Identifier: BSD-2-Clause */
#ifndef XNUL_XSTATE_REFRESH_H
#define XNUL_XSTATE_REFRESH_H
#include "enabled.h"
/* Standalone AVX metadata transition only. Caller owns serialization.
 * This routine does not activate state or transfer CPU ownership. */
enum xnul_xstate_status xnul_xstate_refresh_avx(
 const struct xnul_xstate_plan *,const struct xnul_xstate_plan *,
 const struct xnul_xstate_enabled *,struct xnul_xstate_plan *);
#endif
