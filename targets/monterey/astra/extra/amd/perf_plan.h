/* SPDX-License-Identifier: BSD-2-Clause */
#ifndef XNUL_PERF_PLAN_H
#define XNUL_PERF_PLAN_H
#include "cpu_discovery.h"
enum xnul_perf_status { XNUL_PERF_OK, XNUL_PERF_READ, XNUL_PERF_VENDOR, XNUL_PERF_INVALID };
enum xnul_perf_context { XNUL_PERF_STANDALONE, XNUL_PERF_HOSTED };
enum xnul_perf_backend { XNUL_PERF_NONE, XNUL_PERF_INTEL_REVIEW, XNUL_PERF_AMD_REVIEW, XNUL_PERF_HOST_OWNED };
/* Raw hardware enumeration is not permission to program a counter.
 * Backend REVIEW is never an executable capability. */
struct xnul_perf_plan {
 uint32_t vendor,context,backend,max_basic,max_ext;
 uint32_t intel_version,intel_count,intel_width,intel_fixed_count,intel_fixed_width;
 uint32_t amd_core_extension,amd_ibs,amd_v2,amd_lbr_v2,amd_freeze,amd_core_count,amd_lbr_depth;
 uint32_t raw_intel_a[4],raw_amd_22[4];
};
enum xnul_perf_status xnul_perf_probe(xnul_read_cpuid,void *,enum xnul_perf_context,struct xnul_perf_plan *);
#endif
