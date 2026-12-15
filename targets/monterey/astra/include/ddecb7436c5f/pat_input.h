/* SPDX-License-Identifier: BSD-2-Clause */
#ifndef XNUL_PAT_INPUT_H
#define XNUL_PAT_INPUT_H
#include "pat_plan.h"
extern boolean_t xnul_amd_boot_pat_plan(struct xnul_pat_plan *);
extern void xnul_amd_boot_pat_verify(const struct xnul_pat_plan *);
#endif
