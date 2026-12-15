/* SPDX-License-Identifier: BSD-2-Clause */
#ifndef XNUL_CLOCK_PLAN_H
#define XNUL_CLOCK_PLAN_H
#include <stdint.h>
struct xnul_clock_packet {
 uint32_t version, method;
 uint64_t tsc_hz, apic_hz, initial_tsc;
};
struct xnul_clock_plan {
 uint64_t tsc_hz, apic_hz, initial_tsc;
 uint64_t tsc_to_ns, ns_to_tsc, apic_to_ns, ns_to_apic, granularity, apic_to_tsc;
};
enum xnul_clock_status {
 XNUL_CLOCK_OK, XNUL_CLOCK_FORMAT, XNUL_CLOCK_RANGE,
 XNUL_CLOCK_EPOCH, XNUL_CLOCK_RATIO
};
enum xnul_clock_status xnul_clock_prepare(const struct xnul_clock_packet *,
 uint64_t now, struct xnul_clock_plan *);
#endif
