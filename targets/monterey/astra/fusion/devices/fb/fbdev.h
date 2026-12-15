/* SPDX-License-Identifier: GPL-2.0-only
 * XNULINUX Astra, Claude (Anthropic). Linux device boundary of the physical
 * display backend: one fbdev scanout, VT graphics mode and evdev input nodes.
 * host-fb.c holds no device paths or ioctls, so the component test can
 * substitute regular files and FIFOs without test hooks in production code.
 */
#ifndef XNULINUX_FBDEV_H
#define XNULINUX_FBDEV_H
#include <stddef.h>

struct fb_target {
    unsigned width, height, stride; /* pixels, pixels, bytes per line */
    size_t size;                    /* bytes to map */
};
/* Opens the scanout. Fails unless it is a 32 bpp XRGB8888 true-color fbdev.
 * Returns a file descriptor or -1 with errno set. */
int fbdev_open(struct fb_target *t);
/* Switches the active VT between KD_GRAPHICS (1) and KD_TEXT (0). */
int fbdev_console(int graphics);

enum { INPUT_KEYBOARD=1u, INPUT_POINTER=2u, INPUT_ABSOLUTE=4u, INPUT_TOUCHPAD=8u };
struct input_caps {
    unsigned kind;
    int min[2], max[2]; /* ABS_X, ABS_Y range for INPUT_ABSOLUTE and INPUT_TOUCHPAD */
};
#define INPUT_NAME 16u
/* Fills at most max event node names (eventN). Returns the count or -1. */
int fbdev_input_list(char names[][INPUT_NAME], unsigned max);
/* Opens one node nonblocking. Returns -1 with errno ENODEV when the node is
 * neither a keyboard nor a pointer, so power buttons and sensors stay Linux's. */
int fbdev_input_open(const char *name, struct input_caps *caps);
/* Exclusive grab (1) or release (0), so keys never reach the Linux tty. */
int fbdev_input_grab(int fd, int on);
#endif
