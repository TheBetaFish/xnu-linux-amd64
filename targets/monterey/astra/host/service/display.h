/* SPDX-License-Identifier: GPL-2.0-only */
#ifndef DISPLAY_HOST_H
#define DISPLAY_HOST_H
#include <stddef.h>
struct display;
struct display *display_open(void);
void display_close(struct display *display);
long display_serve(void *priv, const void *req, size_t len, void *reply, size_t cap);
#endif
