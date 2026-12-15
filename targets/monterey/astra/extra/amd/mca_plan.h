/* SPDX-License-Identifier: BSD-2-Clause */
#ifndef XNUL_MCA_PLAN_H
#define XNUL_MCA_PLAN_H
#include "cpu_discovery.h"
enum xnul_mca_status { XNUL_MCA_OK, XNUL_MCA_READ, XNUL_MCA_INVALID, XNUL_MCA_UNKNOWN };
enum xnul_mca_context { XNUL_MCA_STANDALONE, XNUL_MCA_HOSTED };
enum xnul_mca_layout { XNUL_MCA_UNAVAILABLE, XNUL_MCA_INTEL, XNUL_MCA_AMD_LEGACY, XNUL_MCA_AMD_SCALABLE, XNUL_MCA_AMD_UNQUALIFIED };
struct xnul_mca_plan {
 uint32_t vendor,context,layout,family,model,stepping;
 uint32_t mce,mca,max_basic,max_ext,ext7_ebx,smca,overflow_recovery,succor;
 uint32_t host_owned,bank_access_qualified;
};
enum xnul_mca_status xnul_mca_probe(xnul_read_cpuid,void *,enum xnul_mca_context,struct xnul_mca_plan *);
#endif
