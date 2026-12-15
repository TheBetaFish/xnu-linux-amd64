/* SPDX-License-Identifier: BSD-2-Clause */
#ifndef XNUL_TSC_FEATURE_H
#define XNUL_TSC_FEATURE_H
#include "cpu_discovery.h"
struct xnul_tsc_feature {
 uint64_t projected,raw_ext;
 uint32_t power_edx,power_valid,invariant;
};
enum xnul_discovery_status xnul_amd_tsc_feature(xnul_read_cpuid,void *,struct xnul_tsc_feature *);
#endif
