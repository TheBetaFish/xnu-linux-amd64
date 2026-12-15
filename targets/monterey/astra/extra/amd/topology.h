/* SPDX-License-Identifier: BSD-2-Clause */
#ifndef XNUL_TOPOLOGY_H
#define XNUL_TOPOLOGY_H
#include "cpu_discovery.h"
struct xnul_apic_topology {
 uint32_t apic,threads_per_core,logical_per_package,smt_shift,package_shift;
 uint32_t thread_id,core_id,package_id;
};
enum xnul_discovery_status xnul_apic_topology_probe(xnul_read_cpuid,void *,struct xnul_apic_topology *);
#endif
