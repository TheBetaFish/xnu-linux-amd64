/* SPDX-License-Identifier: BSD-2-Clause */
#ifndef XNUL_MCA_BANKS_H
#define XNUL_MCA_BANKS_H
#include "mca_plan.h"
typedef int (*xnul_mca_read_reg)(void *,uint32_t,uint64_t *);
struct xnul_mca_bank {uint64_t ctl,status,addr,misc;};
struct xnul_mca_snapshot {
 uint64_t cap,ctl,status;
 uint32_t count,ctl_present,valid_count,reserved;
 struct xnul_mca_bank bank[10];
};
enum xnul_mca_status xnul_mca_tcg_snapshot(const struct xnul_mca_plan *,xnul_mca_read_reg,void *,struct xnul_mca_snapshot *);
#endif
