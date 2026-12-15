/* SPDX-License-Identifier: BSD-2-Clause */
#ifndef XNUL_MONITOR_PLAN_H
#define XNUL_MONITOR_PLAN_H
#include "cpu_discovery.h"
enum xnul_monitor_status { XNUL_MONITOR_OK, XNUL_MONITOR_READ, XNUL_MONITOR_INVALID };
struct xnul_monitor_plan {
 uint32_t advertised, leaf_present, line_valid, host_owned;
 uint32_t raw[4];
 uint32_t min_line,max_line;
};
enum xnul_monitor_status xnul_monitor_probe(xnul_read_cpuid,void *,unsigned,struct xnul_monitor_plan *);
#endif
