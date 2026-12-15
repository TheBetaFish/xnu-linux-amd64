/* SPDX-License-Identifier: GPL-2.0-only
 * XNULINUX, Codex (OpenAI). Single hostcall reader, separate XCB event thread.
 * AFK fb_dump XRGB + input_in records and Beringia-style motion coalescing.
 * No X connection operations under the mutex shared with the root service.
 */
#define _POSIX_C_SOURCE 200809L
#include <errno.h>
#include <pthread.h>
#include <poll.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <xcb/xcb.h>
#include <linux/input-event-codes.h>
#include "xnu/bsd/kern/xnufb.h"
#include "display-channel.h"
#include "xfb_present.h"
#include "present.h"

#define QMAX 2048u
#define KEY_SLOTS (BTN_MIDDLE+1u)
#define CHUNK 61440u
struct display {
    xcb_connection_t *c;
    xcb_screen_t *screen;
    xcb_window_t window;
    xcb_gcontext_t gc;
    xcb_atom_t wm_delete, wm_protocols;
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
};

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

static void event(struct display *s, const xcb_generic_event_t *generic)
{
    unsigned type=generic->response_type&0x7f;
    if (!type) { s->offline=1; return; }
    if (!s->session) return;
    if (type==XCB_MAP_NOTIFY || type==XCB_UNMAP_NOTIFY) {
        const xcb_map_notify_event_t *m=(const void *)generic;
        if (s->iokit && m->window==s->window) s->timing.ready=type==XCB_MAP_NOTIFY;
        return;
    }
    /* Events queued by the old window can reach XCB after a mode switch.
     * Match the XID as well as the service session before publishing input. */
    xcb_window_t target;
    switch (type) {
    case XCB_KEY_PRESS: case XCB_KEY_RELEASE:
        target=((const xcb_key_press_event_t *)generic)->event;
        break;
    case XCB_MOTION_NOTIFY:
        target=((const xcb_motion_notify_event_t *)generic)->event;
        break;
    case XCB_BUTTON_PRESS: case XCB_BUTTON_RELEASE:
        target=((const xcb_button_press_event_t *)generic)->event;
        break;
    case XCB_FOCUS_OUT:
        target=((const xcb_focus_out_event_t *)generic)->event;
        break;
    case XCB_EXPOSE:
        target=((const xcb_expose_event_t *)generic)->window;
        break;
    case XCB_CLIENT_MESSAGE:
        target=((const xcb_client_message_event_t *)generic)->window;
        break;
    default:
        return;
    }
    if (target!=s->window) return;
    if (type==XCB_EXPOSE) { dirty(s,s->mode); return; }
    if (type==XCB_CLIENT_MESSAGE) {
        const xcb_client_message_event_t *msg=(const void *)generic;
        if (msg->type==s->wm_protocols && msg->format==32 &&
            msg->data.data32[0]==s->wm_delete) s->offline=1;
        return;
    }
    if (type==XCB_FOCUS_OUT) { release(s); return; }
    /* Room for every key/button release and SYN, even with an outstanding batch.
     * In overload release first, then ignore new presses until space returns. */
    if (s->n > QMAX-2*KEY_SLOTS-8) {
        release(s);
        s->overflow++;
        return;
    }
    if (type==XCB_KEY_PRESS || type==XCB_KEY_RELEASE) {
        const xcb_key_press_event_t *key=(const void *)generic;
        if (key->detail<=8) return;
        unsigned code=key->detail-8u;
        int down=type==XCB_KEY_PRESS;
        if (s->held[code]==down) return;
        s->held[code]=down;
        append(s,EV_KEY,code,down);
        syn(s);
    } else if (type==XCB_BUTTON_PRESS || type==XCB_BUTTON_RELEASE || type==XCB_MOTION_NOTIFY) {
        const xcb_button_press_event_t *b=(const void *)generic;
        int move=type==XCB_MOTION_NOTIFY;
        if (!move && (b->detail==4 || b->detail==5)) {
            if (type==XCB_BUTTON_PRESS) {
                append(s,EV_REL,REL_WHEEL,b->detail==4?1:-1);
                syn(s);
            }
            return;
        }
        if (!move && (b->detail<1 || b->detail>3)) return;
        if (move && s->n>=s->sent+s->reserved+3 && s->q[s->n-3].type==EV_ABS &&
            s->q[s->n-3].code==ABS_X && s->q[s->n-2].type==EV_ABS &&
            s->q[s->n-2].code==ABS_Y) s->n-=3;
        append(s,EV_ABS,ABS_X,coord(b->event_x,s->mode.w));
        append(s,EV_ABS,ABS_Y,coord(b->event_y,s->mode.h));
        if (!move) {
            unsigned code=b->detail==1?BTN_LEFT:b->detail==2?BTN_MIDDLE:BTN_RIGHT;
            int down=type==XCB_BUTTON_PRESS;
            s->held[code]=down;
            append(s,EV_KEY,code,down);
        }
        syn(s);
    }
}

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

/* XCB keeps a broken X server local to this backend. Keep disk service alive. */
static xcb_atom_t atom(xcb_connection_t *c, const char *name)
{
    xcb_intern_atom_reply_t *r=xcb_intern_atom_reply(c,xcb_intern_atom(c,0,
        (uint16_t)strlen(name),name),NULL);
    xcb_atom_t id=r?r->atom:XCB_ATOM_NONE;
    free(r);
    return id;
}
static int make_window(struct display *s, struct xfb_box m)
{
    xcb_connection_t *c=s->c;
    int mask=XCB_EVENT_MASK_EXPOSURE|XCB_EVENT_MASK_KEY_PRESS|XCB_EVENT_MASK_KEY_RELEASE|
        XCB_EVENT_MASK_BUTTON_PRESS|XCB_EVENT_MASK_BUTTON_RELEASE|XCB_EVENT_MASK_POINTER_MOTION|
        XCB_EVENT_MASK_FOCUS_CHANGE|XCB_EVENT_MASK_STRUCTURE_NOTIFY;
    uint32_t attrs[]={s->screen->black_pixel,(uint32_t)mask};
    const char name[]="XNULINUX software display";
    uint32_t size[18]={0};
    size[0]=(1u<<4)|(1u<<5); /* ICCCM PMinSize and PMaxSize */
    size[5]=size[7]=m.w; size[6]=size[8]=m.h;
    s->window=xcb_generate_id(c);
    s->gc=xcb_generate_id(c);
    xcb_create_window(c,24,s->window,s->screen->root,0,0,m.w,m.h,0,
        XCB_WINDOW_CLASS_INPUT_OUTPUT,s->screen->root_visual,XCB_CW_BACK_PIXEL|XCB_CW_EVENT_MASK,attrs);
    xcb_create_gc(c,s->gc,s->window,0,NULL);
    xcb_change_property(c,XCB_PROP_MODE_REPLACE,s->window,XCB_ATOM_WM_NAME,XCB_ATOM_STRING,8,
        sizeof name-1,name);
    xcb_change_property(c,XCB_PROP_MODE_REPLACE,s->window,XCB_ATOM_WM_NORMAL_HINTS,
        XCB_ATOM_WM_SIZE_HINTS,32,18,size);
    xcb_change_property(c,XCB_PROP_MODE_REPLACE,s->window,s->wm_protocols,
        XCB_ATOM_ATOM,32,1,&s->wm_delete);
    xcb_map_window(c,s->window);
    return xcb_flush(c)>0;
}
static void *draw(void *opaque)
{
    struct display *s=opaque;
    uint64_t current=0, observed=0;
    struct clock_source clock={0};
    struct pollfd fd={ .fd=xcb_get_file_descriptor(s->c), .events=POLLIN };
    unsigned char *dirty_pixels=NULL;
    size_t capacity=0;
    for (;;) {
        /* A fixed budget prevents continuous pointer movement starving scanout. */
        for (int i=0;i<512;i++) {
            xcb_generic_event_t *e=xcb_poll_for_event(s->c);
            if (!e) break;
            pthread_mutex_lock(&s->lock);
            if (s->generation==observed && !present_event(&clock,s->window,&s->timing,e))
                event(s,e);
            pthread_mutex_unlock(&s->lock);
            free(e);
        }
        pthread_mutex_lock(&s->lock);
        if (s->quit || s->offline) {
            pthread_mutex_unlock(&s->lock);
            break;
        }
        uint64_t id=s->session, generation=s->generation;
        struct xfb_box m=s->mode;
        bool io=s->iokit;
        unsigned x=s->left, y=s->top;
        unsigned w=s->right>x?s->right-x:0;
        unsigned h=s->bottom>y?s->bottom-y:0;
        if (id && w && h) {
            size_t need=(size_t)w*h*4;
            if (need>capacity) {
                pthread_mutex_unlock(&s->lock);
                unsigned char *new_pixels=realloc(dirty_pixels,need);
                if (!new_pixels) break;
                dirty_pixels=new_pixels;
                capacity=need;
                continue;
            }
            for (unsigned i=0;i<h;i++)
                memcpy(dirty_pixels+i*w*4,s->pixels+(i+y)*m.w+x,w*4);
            s->left=m.w; s->top=m.h; s->right=s->bottom=0;
        }
        pthread_mutex_unlock(&s->lock);
        if (generation!=observed) {
            if (current) {
                xcb_free_gc(s->c,s->gc);
                xcb_destroy_window(s->c,s->window);
            }
            if (id && !make_window(s,m)) break;
            clock=(struct clock_source){0};
            if (id && io) {
                present_start(s->c,s->window,&clock);
                xcb_get_window_attributes_reply_t *att=xcb_get_window_attributes_reply(s->c,
                    xcb_get_window_attributes(s->c,s->window),NULL);
                pthread_mutex_lock(&s->lock);
                if (s->generation==generation && att && att->map_state==XCB_MAP_STATE_VIEWABLE)
                    s->timing.ready=1;
                pthread_mutex_unlock(&s->lock);
                free(att);
            }
            current=id; observed=generation;
        }
        if (id && w && h) {
            for (unsigned r=0;r<h;) {
                unsigned rows=CHUNK/(4*w);
                if (rows>h-r) rows=h-r;
                xcb_put_image(s->c,XCB_IMAGE_FORMAT_Z_PIXMAP,s->window,s->gc,w,rows,
                    x,y+r,0,24,rows*w*4,dirty_pixels+r*w*4);
                r+=rows;
            }
        }
        if (id && io) present_next(s->c,s->window,&clock);
        if (xcb_flush(s->c)<=0 || xcb_connection_has_error(s->c)) break;
        if (poll(&fd,1,12)<0 && errno!=EINTR) break;
    }
    free(dirty_pixels);
    pthread_mutex_lock(&s->lock);
    s->offline=1;
    int closed=s->quit;
    pthread_mutex_unlock(&s->lock);
    if (!closed) fprintf(stderr,"Display offline. Disk service stays active.\n");
    return NULL;
}

static bool compatible(xcb_connection_t *c, xcb_screen_t *s)
{
    const xcb_setup_t *setup=xcb_get_setup(c);
    if (!s || s->root_depth!=24 || setup->image_byte_order!=XCB_IMAGE_ORDER_LSB_FIRST)
        return false;
    bool format=false, color=false;
    xcb_format_iterator_t f=xcb_setup_pixmap_formats_iterator(setup);
    for (; f.rem; xcb_format_next(&f))
        if (f.data->depth==24 && f.data->bits_per_pixel==32) format=true;
    xcb_depth_iterator_t d=xcb_screen_allowed_depths_iterator(s);
    for (;d.rem;xcb_depth_next(&d)) {
        if (d.data->depth!=24) continue;
        xcb_visualtype_iterator_t v=xcb_depth_visuals_iterator(d.data);
        for (;v.rem;xcb_visualtype_next(&v))
            if (v.data->visual_id==s->root_visual && v.data->_class==XCB_VISUAL_CLASS_TRUE_COLOR &&
                v.data->red_mask==0xff0000 && v.data->green_mask==0xff00 && v.data->blue_mask==0xff)
                color=true;
    }
    return format && color;
}

struct display *display_open(void)
{
    int n=0;
    struct display *s=calloc(1,sizeof *s);
    if (!s) return NULL;
    s->c=xcb_connect(NULL,&n);
    if (xcb_connection_has_error(s->c)) goto fail;
    xcb_screen_iterator_t i=xcb_setup_roots_iterator(xcb_get_setup(s->c));
    while (i.rem && n-->0) xcb_screen_next(&i);
    if (!i.rem || !compatible(s->c,i.data)) goto fail;
    s->screen=i.data;
    s->wm_delete=atom(s->c,"WM_DELETE_WINDOW");
    s->wm_protocols=atom(s->c,"WM_PROTOCOLS");
    if (!s->wm_delete || !s->wm_protocols || pthread_mutex_init(&s->lock,NULL)) goto fail;
    if (pthread_create(&s->thread,NULL,draw,s)) {
        pthread_mutex_destroy(&s->lock);
        goto fail;
    }
    return s;
fail:
    xcb_disconnect(s->c);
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
    pthread_mutex_destroy(&s->lock);
    xcb_disconnect(s->c);
    free(s->pixels);
    free(s);
}
