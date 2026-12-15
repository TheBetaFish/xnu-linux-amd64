/* XNULINUX, 2026-12-11. Private to the single Linux-owned Monterey BSP. */
#ifndef _I386_XNUFUSION_BSP_PMAP_H_
#define _I386_XNUFUSION_BSP_PMAP_H_
extern __attribute__((visibility("hidden"))) _Bool xnufusion_owned_bsp;
extern __attribute__((visibility("hidden"))) void xnufusion_bsp_pmap_publish(void);
extern __attribute__((visibility("hidden"))) void xnufusion_bsp_pmap_seal(uintptr_t, uintptr_t);
extern __attribute__((visibility("hidden"))) uint64_t xnufusion_bsp_service_generation(void);
#endif
