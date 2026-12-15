/* SPDX-License-Identifier: BSD-2-Clause */
#ifndef XNUL_EFFECTIVE_TYPE_H
#define XNUL_EFFECTIVE_TYPE_H
#include "memtype.h"
enum xnul_effective_status { XNUL_EFFECTIVE_OK, XNUL_EFFECTIVE_INVALID, XNUL_EFFECTIVE_HOLD };
/* Common documented legacy subset, normal caching only, no alias qualification. */
enum xnul_effective_status xnul_effective_type(const struct xnul_mem_caps *,
 unsigned normal_caching,enum xnul_mem_type mtrr,enum xnul_mem_type pat,
 enum xnul_mem_type *out);
#endif
