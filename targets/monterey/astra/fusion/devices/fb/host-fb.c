/* SPDX-License-Identifier: GPL-2.0-only
 * XNULINUX Astra, Claude (Anthropic), 2026-12-14. Physical display backend for
 * the single ABI 9 reader: XNUFB001 scanout to the Linux fbdev console and
 * evdev keyboard and pointer input, without X11 or Wayland.
 *
 * The transaction code (dirty .. release, preview .. display_serve) is copied
 * byte for byte from the pinned XCB backend runtime-continuation/devices/host.c
 * (sha256 ebf2b63c..., Codex/OpenAI), so the reply-then-publish ordering, the
 * display generation and the bounded input queue stay identical. tests/fb
 * checks that the copied regions still match. Only event intake and drawing
 * differ. Device paths and ioctls live in fbdev.c.
 *
 * Policy: input nodes are grabbed and the VT is in KD_GRAPHICS only while a
 * Darwin display session exists. Ctrl+Alt+F12 takes the display offline for
 * this reader (as WM_DELETE does in the XCB backend): keys are released to
 * Darwin, the grab ends and the text console returns. Disk service continues.
 * No refresh rate is measured; XFB_TIMING reports ready with measured=0.
 */
#define _GNU_SOURCE
#include <errno.h>
#include <pthread.h>
#include <poll.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <time.h>
#include <unistd.h>
#include <linux/input.h>
#include "xnu/bsd/kern/xnufb.h"
#include "display-channel.h"
#include "xfb_present.h"
#include "fbdev.h"

#define QMAX 2048u
#define KEY_SLOTS (BTN_MIDDLE+1u)
#define DEVICES 32u
#define RESCAN_MS 1000

struct device {
    int fd;
    struct input_caps caps;
    char name[INPUT_NAME];
    int touch, last[2], have[2]; /* touchpad finger tracking */
};

struct display {
    pthread_mutex_t lock;
    pthread_t thread;
    int quit, offline;
    uint64_t session, generation;
    struct xfb_box mode;
    unsigned *pixels;
    unsigned left, right, top, bottom;
    struct xfb_event q[QMAX];
    unsigned n, sent, ack, reserved;
    unsigned char held[KEY_SLOTS];
    unsigned overflow;
    int iokit;
    struct xfb_timing timing;
    /* Physical side, owned by the draw thread except where noted. */
    int fb;
    struct fb_target target;
    unsigned char *map;
    struct device dev[DEVICES];
    unsigned ndev;
    int active;                  /* grab and KD_GRAPHICS held */
    int px, py, moved;           /* pointer in mode pixels, under lock */
    unsigned char ctrl[2], alt[2];
};

/* ---- copied from host.c lines 46-79 ---- */
static void dirty(struct display *s, struct xfb_box r)
{
    if (s->left>r.x) s->left=r.x;
    if (s->top>r.y) s->top=r.y;
    if (s->right<(unsigned)r.x+r.w) s->right=r.x+r.w;
    if (s->bottom<(unsigned)r.y+r.h) s->bottom=r.y+r.h;
}

static unsigned coord(int v, int max)
{
    return v<=0?0:v>=max-1?32767u:(unsigned)(v*32767/(max-1));
}

static void append(struct display *s, unsigned type, unsigned code, int value)
{
    s->q[s->n++]=(struct xfb_event){type,code,value};
}
static void syn(struct display *s)
{
    append(s,EV_SYN,SYN_REPORT,0);
}
static void release(struct display *s)
{
    int changed=0;
    for (unsigned code=0;code<KEY_SLOTS;code++) {
        if (!s->held[code]) continue;
        s->held[code]=0;
        append(s,EV_KEY,code,0);
        changed=1;
        /* Every packet must fit into one poll, including the SYN. */
        if (s->n % 32==0) { syn(s); changed=0; }
    }
    if (changed) syn(s);
}
/* ---- end copy ---- */

static int clamp(int v, int lo, int hi)
{
    return v<lo?lo:v>hi?hi:v;
}

/* Queue the pointer as the XCB backend does: ABS_X, ABS_Y, optional button,
 * SYN, coalescing only motion that is neither sent nor reserved. */
static void pointer(struct display *s, int button, int down)
{
    if (button<0 && s->n>=s->sent+s->reserved+3 && s->q[s->n-3].type==EV_ABS &&
        s->q[s->n-3].code==ABS_X && s->q[s->n-2].type==EV_ABS &&
        s->q[s->n-2].code==ABS_Y) s->n-=3;
    append(s,EV_ABS,ABS_X,coord(s->px,s->mode.w));
    append(s,EV_ABS,ABS_Y,coord(s->py,s->mode.h));
    if (button>=0) {
        s->held[button]=down;
        append(s,EV_KEY,button,down);
    }
    syn(s);
}

static int escape(struct display *s, const struct input_event *e)
{
    if (e->type!=EV_KEY || e->value==2) return 0;
    switch (e->code) {
    case KEY_LEFTCTRL: s->ctrl[0]=e->value!=0; return 0;
    case KEY_RIGHTCTRL: s->ctrl[1]=e->value!=0; return 0;
    case KEY_LEFTALT: s->alt[0]=e->value!=0; return 0;
    case KEY_RIGHTALT: s->alt[1]=e->value!=0; return 0;
    case KEY_F12: return e->value==1 && (s->ctrl[0]||s->ctrl[1]) && (s->alt[0]||s->alt[1]);
    }
    return 0;
}

/* Called with the lock held, for the current generation only. */
static void event(struct display *s, struct device *d, const struct input_event *e)
{
    if (s->offline) return;
    if (escape(s,e)) {
        if (s->session) release(s);
        s->offline=1;
        return;
    }
    if (!s->session) return;
    if (e->type==EV_SYN) {
        if (e->code==SYN_DROPPED) { release(s); s->moved=0; return; }
        if (e->code==SYN_REPORT && s->moved) { s->moved=0; pointer(s,-1,0); }
        return;
    }
    if (s->n > QMAX-2*KEY_SLOTS-8) {
        release(s);
        s->overflow++;
        return;
    }
    if (e->type==EV_KEY) {
        unsigned code=e->code;
        if (code==BTN_TOUCH && (d->caps.kind&INPUT_TOUCHPAD)) {
            d->touch=e->value!=0;
            d->have[0]=d->have[1]=0;
            return;
        }
        if (e->value==2) return; /* Darwin generates its own key repeat. */
        int down=e->value!=0;
        if (code==BTN_LEFT || code==BTN_RIGHT || code==BTN_MIDDLE) {
            if (s->held[code]==down) return;
            s->moved=0;
            pointer(s,(int)code,down);
            return;
        }
        if (!code || code>=256 || s->held[code]==down) return;
        s->held[code]=down;
        append(s,EV_KEY,code,down);
        syn(s);
    } else if (e->type==EV_REL) {
        if (e->code==REL_X) { s->px=clamp(s->px+e->value,0,s->mode.w-1); s->moved=1; }
        else if (e->code==REL_Y) { s->py=clamp(s->py+e->value,0,s->mode.h-1); s->moved=1; }
        else if (e->code==REL_WHEEL && e->value) {
            append(s,EV_REL,REL_WHEEL,clamp(e->value,-127,127));
            syn(s);
        }
    } else if (e->type==EV_ABS && (e->code==ABS_X || e->code==ABS_Y)) {
        int axis=e->code==ABS_Y;
        int span=d->caps.max[axis]-d->caps.min[axis];
        int size=axis?s->mode.h:s->mode.w;
        int *p=axis?&s->py:&s->px;
        if (d->caps.kind&INPUT_ABSOLUTE) {
            long long v=(long long)(e->value-d->caps.min[axis])*(size-1)/span;
            *p=clamp((int)v,0,size-1);
            s->moved=1;
        } else if (d->caps.kind&INPUT_TOUCHPAD && d->touch) {
            if (d->have[axis]) {
                long long delta=(long long)(e->value-d->last[axis])*(size-1)/span;
                *p=clamp(*p+(int)delta,0,size-1);
                s->moved=1;
            }
            d->last[axis]=e->value;
            d->have[axis]=1;
        }
    }
}

/* ---- copied from host.c lines 167-326 ---- */
/* One stack transaction per serialized reader. The bytes remain owned by
 * root_exchange_complete until the callback returns. No lock across write. */
struct change {
    struct display *display;
    struct xfb_req q;
    const unsigned char *src;
    unsigned *surface;
    unsigned drop, count;
};

static int preview(struct change *tx, unsigned ack, struct xfb_input *out)
{
    struct display *s=tx->display;
    const bool advance=s->sent && ack==s->ack+1u;
    if (!advance && ack!=s->ack) return -ESTALE;
    tx->drop=advance?s->sent:0;
    unsigned n=s->n-tx->drop;
    if (s->sent && !advance) {
        tx->count=s->sent;
    } else {
        tx->count=n<XFB_EVENTS?n:XFB_EVENTS;
        while (tx->count && s->q[tx->drop+tx->count-1].type!=EV_SYN) tx->count--;
        /* XCB may append events during write. Never coalesce a pending motion. */
        s->reserved=tx->count;
    }
    out->count=tx->count;
    out->serial=ack+(tx->count!=0);
    memcpy(out->events,s->q+tx->drop,tx->count*sizeof(*s->q));
    return 0;
}

static long prepare(void *priv, const void *req, size_t len, void *reply, size_t cap)
{
    struct change *tx=priv;
    struct display *s=tx->display;
    struct xfb_req q;
    struct xfb_reply result={0};
    if (!s || !req || !reply || len<sizeof q || cap<XFB_REPLY_BYTES) return -EINVAL;
    memcpy(&q,req,sizeof q);
    if (q.magic!=XFB_MAGIC || !q.session || (q.op!=XFB_POLL && q.ack) ||
        (q.op!=XFB_BLIT && len!=sizeof q)) return -EINVAL;
    struct xfb_box b=q.box;
    int start=q.op==XFB_IOSTART;
    if (start) q.op=XFB_MODE;
    if (q.op==XFB_TIMING) {
        if (b.x || b.y || b.w || b.h) return -EINVAL;
        if (cap<sizeof(struct xfb_timing)) return -EMSGSIZE;
        pthread_mutex_lock(&s->lock);
        long status=(s->offline || s->quit)?-ENODEV:
            (!s->iokit || s->session!=q.session)?-ESTALE:0;
        struct xfb_timing t=s->timing;
        pthread_mutex_unlock(&s->lock);
        if (status) return status;
        t.magic=q.magic; t.session=q.session;
        memcpy(reply,&t,sizeof t);
        return sizeof t;
    }
    unsigned *pixels=NULL;
    if (q.op==XFB_MODE) {
        if (!xfb_valid_mode(b)) return -EINVAL;
        pixels=calloc((size_t)b.w*b.h,sizeof *pixels);
        if (!pixels) return -ENOMEM;
    }
    pthread_mutex_lock(&s->lock);
    long rc=0;
    if (s->offline || s->quit) rc=-ENODEV;
    else if (q.op==XFB_MODE) {
        if (q.session==s->session) rc=-ESTALE;
        else if (s->session && (start || s->iokit)) rc=-EBUSY;
        else { tx->surface=pixels; pixels=NULL; }
    } else if (q.session!=s->session) rc=-ESTALE;
    else if (q.op==XFB_BLIT) {
        if (!xfb_valid_rect(s->mode,b) || len!=sizeof q+4u*b.w*b.h) rc=-EINVAL;
        else tx->src=(const unsigned char *)req+sizeof q;
    } else if (b.x || b.y || b.w || b.h) rc=-EINVAL;
    else if (q.op==XFB_POLL) {
        if (cap<sizeof result) rc=-EMSGSIZE;
        else rc=preview(tx,q.ack,&result.input);
    } else if (q.op!=XFB_CLOSE) rc=-EINVAL;
    if (!rc) {
        tx->q=q;
        if (start) tx->q.op=XFB_IOSTART;
    }
    pthread_mutex_unlock(&s->lock);
    free(pixels);
    if (rc<0) return rc;
    result.magic=XFB_MAGIC;
    result.session=q.session;
    unsigned n=XFB_REPLY_BYTES+result.input.count*sizeof(struct xfb_event);
    memcpy(reply,&result,n);
    return n;
}

static void complete(void *priv, int accepted)
{
    struct change *tx=priv;
    struct display *s=tx->display;
    const struct xfb_req q=tx->q;
    const struct xfb_box b=q.box;
    unsigned *retired=NULL;
    if (!q.op) return; /* Timing and rejected packets change nothing. */
    pthread_mutex_lock(&s->lock);
    if (accepted) switch (q.op) {
    case XFB_MODE:
    case XFB_IOSTART:
    case XFB_CLOSE:
        retired=s->pixels;
        s->pixels=tx->surface;
        tx->surface=NULL;
        s->mode=b;
        s->iokit=q.op==XFB_IOSTART;
        s->timing=(struct xfb_timing){0};
        s->session=q.op==XFB_CLOSE?0:q.session;
        s->generation++;
        s->n=s->sent=s->ack=0;
        memset(s->held,0,sizeof s->held);
        s->left=s->top=0;
        s->right=b.w; s->bottom=b.h;
        break;
    case XFB_BLIT:
        for (unsigned i=0;i<b.h;i++)
            memcpy(s->pixels+(b.y+i)*s->mode.w+b.x,tx->src+i*b.w*4,b.w*4);
        dirty(s,b);
        break;
    case XFB_POLL:
        if (tx->drop) {
            s->n-=tx->drop;
            memmove(s->q,s->q+tx->drop,s->n*sizeof(*s->q));
        }
        s->ack=q.ack;
        s->sent=tx->count;
        break;
    }
    s->reserved=0;
    pthread_mutex_unlock(&s->lock);
    free(retired);
    free(tx->surface);
}

int display_exchange(int fd, const struct root_medium *m, struct display *d)
{
    struct change tx={.display=d};
    return root_exchange_complete(fd,m,prepare,&tx,complete);
}

int display_run(int fd, const struct root_medium *m, struct display *d)
{
    int rc;
    while ((rc=display_exchange(fd,m,d))>0) {}
    return rc;
}

/* Synchronous in-process API. Device service always uses display_run. */
long display_serve(void *priv, const void *req, size_t len, void *reply, size_t cap)
{
    struct change tx={.display=priv};
    long rc=prepare(&tx,req,len,reply,cap);
    complete(&tx,rc>0);
    return rc;
}
/* ---- end copy ---- */

static long long now_ms(void)
{
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC,&t);
    return (long long)t.tv_sec*1000+t.tv_nsec/1000000;
}

static void forget(struct display *s, unsigned i)
{
    if (s->active) fbdev_input_grab(s->dev[i].fd,0);
    close(s->dev[i].fd);
    s->dev[i]=s->dev[--s->ndev];
    /* A removed keyboard or mouse can leave keys down in Darwin. */
    pthread_mutex_lock(&s->lock);
    if (s->session) release(s);
    memset(s->ctrl,0,sizeof s->ctrl);
    memset(s->alt,0,sizeof s->alt);
    pthread_mutex_unlock(&s->lock);
}

static void scan(struct display *s)
{
    char names[DEVICES*2][INPUT_NAME];
    int n=fbdev_input_list(names,DEVICES*2);
    for (int i=0;i<n && s->ndev<DEVICES;i++) {
        bool known=false;
        for (unsigned j=0;j<s->ndev;j++)
            if (!strcmp(s->dev[j].name,names[i])) known=true;
        if (known) continue;
        struct device d={0};
        d.fd=fbdev_input_open(names[i],&d.caps);
        if (d.fd<0) continue;
        memcpy(d.name,names[i],INPUT_NAME);
        if (s->active && fbdev_input_grab(d.fd,1)) {
            fprintf(stderr,"Display: cannot exclusively grab %s: %s; display offline\n",d.name,strerror(errno));
            close(d.fd);
            pthread_mutex_lock(&s->lock);
            if (s->session) release(s);
            s->offline=1;
            pthread_mutex_unlock(&s->lock);
            return;
        }
        s->dev[s->ndev++]=d;
    }
}

/* Grab and KD_GRAPHICS exactly while a Darwin display session exists. */
static int activate(struct display *s, int on)
{
    if (s->active==on) return 0;
    unsigned taken=0;
    if (on) {
        for (;taken<s->ndev;taken++) {
            if (fbdev_input_grab(s->dev[taken].fd,1)) {
                fprintf(stderr,"Display: cannot exclusively grab %s: %s; display offline\n",
                        s->dev[taken].name,strerror(errno));
                goto rollback;
            }
        }
        if (fbdev_console(1)) {
            fprintf(stderr,"Display: cannot switch the console to graphics mode: %s; display offline\n",strerror(errno));
            goto rollback;
        }
        s->active=1;
        return 0;
rollback:
        while (taken) fbdev_input_grab(s->dev[--taken].fd,0);
        return -1;
    }
    s->active=0;
    for (unsigned i=0;i<s->ndev;i++) fbdev_input_grab(s->dev[i].fd,0);
    if (fbdev_console(0)) {
        fprintf(stderr,"Display: cannot switch the console to text mode: %s\n",strerror(errno));
        return -1;
    }
    return 0;
}

static void present(struct display *s, const unsigned char *src, struct xfb_box m,
                    unsigned x, unsigned y, unsigned w, unsigned h)
{
    /* Centre the Darwin mode; a larger mode is clipped at the bottom right. */
    unsigned ox=s->target.width>m.w?(s->target.width-m.w)/2:0;
    unsigned oy=s->target.height>m.h?(s->target.height-m.h)/2:0;
    if (ox+x>=s->target.width || oy+y>=s->target.height) return;
    unsigned cw=w, ch=h;
    if (ox+x+cw>s->target.width) cw=s->target.width-ox-x;
    if (oy+y+ch>s->target.height) ch=s->target.height-oy-y;
    for (unsigned r=0;r<ch;r++)
        memcpy(s->map+(size_t)(oy+y+r)*s->target.stride+(size_t)(ox+x)*4,src+(size_t)r*w*4,(size_t)cw*4);
}

static void *draw(void *opaque)
{
    struct display *s=opaque;
    uint64_t observed=0;
    unsigned char *dirty_pixels=NULL;
    size_t capacity=0;
    long long rescan=0;
    for (;;) {
        if (now_ms()>=rescan) { scan(s); rescan=now_ms()+RESCAN_MS; }
        struct pollfd fds[DEVICES];
        for (unsigned i=0;i<s->ndev;i++) fds[i]=(struct pollfd){ .fd=s->dev[i].fd, .events=POLLIN };
        if (poll(fds,s->ndev,12)<0 && errno!=EINTR) break;
        /* A fixed budget keeps a flood of motion from starving scanout. */
        for (unsigned i=s->ndev;i-->0;) {
            if (!(fds[i].revents&(POLLIN|POLLERR|POLLHUP|POLLNVAL))) continue;
            struct input_event ev[64];
            ssize_t got=read(s->dev[i].fd,ev,sizeof ev);
            if (got==0 || (got<0 && errno!=EAGAIN && errno!=EINTR)) { forget(s,i); continue; }
            if (got<0) continue;
            pthread_mutex_lock(&s->lock);
            if (s->generation==observed)
                for (size_t k=0;k<(size_t)got/sizeof *ev;k++) event(s,&s->dev[i],&ev[k]);
            pthread_mutex_unlock(&s->lock);
        }
        pthread_mutex_lock(&s->lock);
        if (s->quit || s->offline) {
            pthread_mutex_unlock(&s->lock);
            break;
        }
        uint64_t generation=s->generation;
        uint64_t id=s->session;
        struct xfb_box m=s->mode;
        bool io=s->iokit;
        unsigned x=s->left, y=s->top;
        unsigned w=s->right>x?s->right-x:0;
        unsigned h=s->bottom>y?s->bottom-y:0;
        if (generation!=observed) {
            s->px=m.w/2; s->py=m.h/2; s->moved=0;
        }
        if (id && w && h) {
            size_t need=(size_t)w*h*4;
            if (need>capacity) {
                pthread_mutex_unlock(&s->lock);
                unsigned char *grown=realloc(dirty_pixels,need);
                if (!grown) break;
                dirty_pixels=grown;
                capacity=need;
                continue;
            }
            for (unsigned i=0;i<h;i++)
                memcpy(dirty_pixels+(size_t)i*w*4,s->pixels+(size_t)(i+y)*m.w+x,(size_t)w*4);
            s->left=m.w; s->top=m.h; s->right=s->bottom=0;
        }
        pthread_mutex_unlock(&s->lock);
        if (generation!=observed) {
            if (activate(s,id!=0)) break;
            if (id) memset(s->map,0,s->target.size); /* no pixels of an earlier mode */
        }
        if (id && w && h) present(s,dirty_pixels,m,x,y,w,h);
        if (generation!=observed) {
            pthread_mutex_lock(&s->lock);
            if (s->generation==generation && io) s->timing.ready=1;
            pthread_mutex_unlock(&s->lock);
            observed=generation;
        }
    }
    free(dirty_pixels);
    pthread_mutex_lock(&s->lock);
    s->offline=1;
    int closed=s->quit;
    pthread_mutex_unlock(&s->lock);
    activate(s,0);
    if (!closed) fprintf(stderr,"Display offline. Disk service stays active.\n");
    return NULL;
}

struct display *display_open(void)
{
    struct display *s=calloc(1,sizeof *s);
    if (!s) return NULL;
    s->fb=fbdev_open(&s->target);
    if (s->fb<0) goto fail;
    s->map=mmap(NULL,s->target.size,PROT_READ|PROT_WRITE,MAP_SHARED,s->fb,0);
    if (s->map==MAP_FAILED) goto fail;
    if (pthread_mutex_init(&s->lock,NULL)) goto unmap;
    scan(s);
    if (pthread_create(&s->thread,NULL,draw,s)) {
        pthread_mutex_destroy(&s->lock);
        goto unmap;
    }
    return s;
unmap:
    for (unsigned i=0;i<s->ndev;i++) close(s->dev[i].fd);
    munmap(s->map,s->target.size);
fail:
    if (s->fb>=0) close(s->fb);
    free(s);
    return NULL;
}

void display_close(struct display *s)
{
    if (!s) return;
    pthread_mutex_lock(&s->lock);
    s->quit=1;
    pthread_mutex_unlock(&s->lock);
    pthread_join(s->thread,NULL);
    if (s->overflow) fprintf(stderr,"Display queue pressure, %u events skipped\n",s->overflow);
    for (unsigned i=0;i<s->ndev;i++) close(s->dev[i].fd);
    pthread_mutex_destroy(&s->lock);
    munmap(s->map,s->target.size);
    close(s->fb);
    free(s->pixels);
    free(s);
}
