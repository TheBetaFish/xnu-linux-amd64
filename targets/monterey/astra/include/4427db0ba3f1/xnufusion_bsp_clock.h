/* SPDX-License-Identifier: APSL-2.0 */
/* Monterey private BSP clock handoff. Linux supplies a paired observation
 * in the last cache line of the read-only EFI-map page. No host pointers. */
#ifndef XNUFUSION_BSP_CLOCK_H
#define XNUFUSION_BSP_CLOCK_H
#include <stdint.h>

struct xnufusion_bsp_clock {
	uint32_t version, mode;
	uint64_t generation, raw_epoch_ns, tsc_base, raw_base_ns, tsc_hz, magic;
	uint32_t scale, shift;
};

_Static_assert(sizeof(struct xnufusion_bsp_clock) == 64, "BSP clock size");
_Static_assert(__builtin_offsetof(struct xnufusion_bsp_clock, tsc_base) == 24,
    "BSP TSC offset");
_Static_assert(__builtin_offsetof(struct xnufusion_bsp_clock, scale) == 56,
    "BSP scale offset");

/* The independent generation comes from the accepted Idle handoff.
 * HOST_RAW_NS defines the time origin. TSC kHz comes from the provider.
 * Require Monterey's fast Q32 path and a single, simultaneous epoch. */
static inline _Bool
xnufusion_bsp_clock_valid(const struct xnufusion_bsp_clock *c,
    uint64_t generation, uint64_t now_tsc)
{
	return c && c->version == 2 && c->mode == 2 &&
	       c->magic == 0x584e55434c4f434bULL && generation != 0 &&
	       c->generation == generation && c->raw_base_ns <= INT64_MAX &&
	       c->raw_epoch_ns == c->raw_base_ns && c->tsc_base != 0 &&
	       now_tsc >= c->tsc_base && c->tsc_hz > 1000067800ULL &&
	       c->tsc_hz <= UINT32_MAX * 1000ULL && c->tsc_hz % 1000 == 0 &&
	       c->shift == 0 && c->scale != 0 &&
	       c->scale == (1000000000ULL << 32) / c->tsc_hz;
}

extern __attribute__((visibility("hidden"))) _Bool xnufusion_owned_bsp;
__attribute__((visibility("hidden"))) void
xnufusion_bsp_clock_bind(uintptr_t, uint64_t);

#endif
