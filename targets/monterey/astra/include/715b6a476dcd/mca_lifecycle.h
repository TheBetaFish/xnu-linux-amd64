/* SPDX-License-Identifier: BSD-2-Clause */
#ifndef XNUL_MCA_LIFECYCLE_H
#define XNUL_MCA_LIFECYCLE_H
#include "banks.h"
enum xnul_mca_lifecycle_status {
 XNUL_MCA_LIFE_OK, XNUL_MCA_LIFE_INVALID, XNUL_MCA_LIFE_UNQUALIFIED,
 XNUL_MCA_LIFE_PENDING_ERROR, XNUL_MCA_LIFE_CONTROL_HOLD
};
enum { XNUL_MCA_NEED_IDT=1, XNUL_MCA_NEED_STORAGE=2, XNUL_MCA_NEED_REPORTER=4 };
struct xnul_mca_requirements {uint32_t idt_ready,storage_ready,reporter_ready;};
struct xnul_mca_lifecycle {uint32_t banks,cmci,missing,requires_mce;};
enum xnul_mca_lifecycle_status xnul_mca_lifecycle(
 const struct xnul_mca_plan *,const struct xnul_mca_snapshot *,
 const struct xnul_mca_requirements *,unsigned,struct xnul_mca_lifecycle *);
#endif
