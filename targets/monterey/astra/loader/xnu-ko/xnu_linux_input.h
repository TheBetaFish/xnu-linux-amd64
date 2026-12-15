// SPDX-License-Identifier: APSL-2.0
/* XNULINUX modification, 2026-12-12. Linux inputs used directly by
 * the Fusion loader, before any XNU execution. No guest callbacks.
 */
#pragma once

#include <linux/firmware.h>
#include <linux/printk.h>
#include <linux/random.h>

typedef const struct firmware *xnu_firmware_t;

/* Keep the same synchronous search path and fallback policy. Firmware
 * backs all payload views until image_release invalidates the views.
 */
static inline int xnu_image_get(const char *name, const void **data,
				unsigned long *size, xnu_firmware_t *owner)
{
	xnu_firmware_t fw;
	int err = request_firmware(&fw, name, NULL);

	if (err)
		return err;
	*owner = fw;
	*data = fw->data;
	*size = fw->size;
	return 0;
}

static inline void xnu_image_put(xnu_firmware_t owner)
{
	release_firmware(owner);
}

static inline int xnu_random_wait(void)
{
	return wait_for_random_bytes();
}

static inline void xnu_random(void *dst, unsigned long bytes)
{
	get_random_bytes(dst, bytes);
}

static inline void xnu_log(const char *message, unsigned long bytes)
{
	pr_info("fki: %.*s\n", (int)bytes, message);
}
