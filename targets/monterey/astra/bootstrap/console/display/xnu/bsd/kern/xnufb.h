/* SPDX-License-Identifier: MIT
 * XNULINUX, Codex (OpenAI), 2026-12-12. x86_64 little endian.
 * An XRGB8888 scanout and the evdev records used by AFK XnuInput.
 * The kernel fills the envelope. Neither end accepts a page or pointer.
 */
#ifndef XNULINUX_XNUFB_H
#define XNULINUX_XNUFB_H

#define XFB_MAGIC 0x3130304246554e58ULL /* XNUFB001 */
#define XFB_PIXELS 1920u
#define XFB_EVENTS 64u
#define XFB_MAX_W 3840u
#define XFB_MAX_H 2160u
#define XFB_PATH "/dev/xnu-display"

enum xfb_op { XFB_MODE = 1, XFB_BLIT, XFB_POLL, XFB_CLOSE };
struct xfb_box { unsigned short x, y, w, h; };
struct xfb_req {
    unsigned long long magic, session;
    unsigned op, ack;
    struct xfb_box box;
};
struct xfb_blit {
    struct xfb_req req;
    unsigned pixels[XFB_PIXELS]; /* subsequent rows packed to box.w */
};
struct xfb_event { unsigned short type, code; int value; };
struct xfb_input {
    unsigned serial, count; /* acknowledge the previous serial on the next poll */
    struct xfb_event events[XFB_EVENTS];
};
struct xfb_reply {
    unsigned long long magic, session;
    struct xfb_input input;
};
#define XFB_REPLY_BYTES 24u
_Static_assert(sizeof(struct xfb_req)==32 && sizeof(struct xfb_event)==8 &&
    sizeof(struct xfb_reply)==XFB_REPLY_BYTES+8*XFB_EVENTS &&
    sizeof(struct xfb_blit)==7712 && sizeof(struct xfb_blit)+sizeof(struct xfb_reply)<=16320,
    "FKI ABI 9 packet and Monterey ioctl bounds");

static inline int xfb_valid_mode(struct xfb_box b)
{
    return b.x==0 && b.y==0 && b.w>=2 && b.w<=XFB_MAX_W && b.h>=2 && b.h<=XFB_MAX_H;
}
static inline int xfb_valid_rect(struct xfb_box mode, struct xfb_box b)
{
    return b.w && b.h && (unsigned)b.w*b.h<=XFB_PIXELS &&
        b.x+b.w<=mode.w && b.y+b.h<=mode.h;
}
static inline int xfb_valid_input(const struct xfb_input *p)
{
    if (p->count > XFB_EVENTS) return 0;
    for (unsigned i=0; i<p->count; i++) {
        const struct xfb_event *e=&p->events[i];
        switch (e->type) {
        case 0:
            if (e->code || e->value) return 0;
            break;
        case 1:
            if ((!e->code || (e->code>=256 && (e->code<272 || e->code>274))) ||
                (e->value!=0 && e->value!=1)) return 0;
            break;
        case 2:
            if (e->code!=8 || e->value<-127 || e->value>127) return 0;
            break;
        case 3:
            if (e->code>1 || e->value<0 || e->value>32767) return 0;
            break;
        default: return 0;
        }
    }
    return !p->count || p->events[p->count-1].type==0;
}

#if defined(__APPLE__) || defined(KERNEL)
#include <sys/ioccom.h>
#define XFB_SET_MODE _IOW('Z', 0x41, struct xfb_box)
#define XFB_PUT      _IOW('Z', 0x42, struct xfb_blit)
#define XFB_GET      _IOWR('Z', 0x43, struct xfb_input)
#endif
#endif
