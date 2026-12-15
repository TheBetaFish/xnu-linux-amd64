/* SPDX-License-Identifier: BSD-2-Clause */
#ifndef XNUL_TLB_PLAN_H
#define XNUL_TLB_PLAN_H
#include "cpu_discovery.h"
/* Counts, not inferred associativity or shared capacity. [I/D][4K/2M][L1/L2]. */
struct xnul_tlb_plan { uint32_t entries[2][2][2]; uint32_t raw[4]; uint32_t valid; };
enum xnul_discovery_status xnul_amd_tlb_probe(xnul_read_cpuid, void *, struct xnul_tlb_plan *);
#endif
