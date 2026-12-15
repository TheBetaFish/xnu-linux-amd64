/* SPDX-License-Identifier: BSD-2-Clause */
#include "clock_plan.h"
_Static_assert(sizeof(struct xnul_clock_packet)==32, "legacy clock ABI");
_Static_assert(sizeof(struct xnul_clock_plan)==72, "clock plan ABI");
/* Retain XNU's 32.32 reciprocal and multiply semantics, including floor. */
enum xnul_clock_status
xnul_clock_prepare(const struct xnul_clock_packet *p, uint64_t now,
 struct xnul_clock_plan *out)
{
 if (!p || !out || p->version!=1 || (p->method!=1 && p->method!=2))
  return XNUL_CLOCK_FORMAT;
 if (p->tsc_hz<10000000ULL || p->tsc_hz>20000000000ULL ||
     p->apic_hz<1000000ULL || p->apic_hz>20000000000ULL)
  return XNUL_CLOCK_RANGE;
 if (!p->initial_tsc || p->initial_tsc>now)
  return XNUL_CLOCK_EPOCH;
 struct xnul_clock_plan v;
 v.tsc_hz=p->tsc_hz;v.apic_hz=p->apic_hz;v.initial_tsc=p->initial_tsc;
 const uint64_t scale=1000000000ULL<<32;
 v.tsc_to_ns=scale/v.tsc_hz;v.apic_to_ns=scale/v.apic_hz;
 v.ns_to_tsc=UINT64_MAX/v.tsc_to_ns;v.ns_to_apic=UINT64_MAX/v.apic_to_ns;
 v.granularity=v.tsc_hz/v.apic_hz;
 /* XNU tmrCvt uses the low 64 bits of product >> 32. Within these bounds
  * the result fits, and the conversion cannot be unity-fastpath (1). */
 __uint128_t q=(__uint128_t)v.apic_to_ns*v.ns_to_tsc;
 if ((q>>32)>UINT64_MAX) return XNUL_CLOCK_RATIO;
 v.apic_to_tsc=(uint64_t)(q>>32);
 if (!v.apic_to_tsc) return XNUL_CLOCK_RATIO;
 *out=v;
 return XNUL_CLOCK_OK;
}
