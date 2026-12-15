/* SPDX-License-Identifier: GPL-2.0-only
 * Codex (OpenAI), build host. Private Xvfb integration adapter for the actual
 * xnu-display service. XCB is the independent observer and input producer.
 */
#include <xcb/xcb.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <errno.h>
#include "display.h"
#include "xnu/bsd/kern/xnufb.h"

#define WIDTH 640
#define HEIGHT 400
#define RGB_BYTES (WIDTH*HEIGHT*3u)
struct harness {
    struct display *backend;
    xcb_connection_t *client;
    xcb_window_t root, window;
    uint32_t ack;
};

static int submit(struct harness *s,struct xfb_blit *m,struct xfb_reply *response)
{
    size_t len=sizeof(m->req);
    m->req.magic=XFB_MAGIC;
    m->req.session=1;
    if (m->req.op==XFB_BLIT) len+=4u*m->req.box.w*m->req.box.h;
    long n=display_serve(s->backend,m,len,response,sizeof(*response));
    if (n<0) return (int)n;
    if (n<XFB_REPLY_BYTES || response->magic!=XFB_MAGIC || response->session!=1 ||
        !xfb_valid_input(&response->input) ||
        n!=XFB_REPLY_BYTES+8*response->input.count) return -EPROTO;
    return 0;
}

struct harness *screen_start(void)
{
    struct harness *s=calloc(1,sizeof *s);
    if (!s) return NULL;
    int n=0;
    s->client=xcb_connect(NULL,&n);
    if (xcb_connection_has_error(s->client)) goto fail;
    xcb_screen_iterator_t it=xcb_setup_roots_iterator(xcb_get_setup(s->client));
    while (it.rem && n-->0) xcb_screen_next(&it);
    if (!it.rem) goto fail;
    s->root=it.data->root;
    s->backend=display_open();
    if (s->backend) return s;
fail:
    xcb_disconnect(s->client);
    free(s);
    return NULL;
}

void screen_end(struct harness *s)
{
    if (!s) return;
    struct xfb_reply response={0};
    struct xfb_blit tile={.req.op=XFB_CLOSE};
    (void)submit(s,&tile,&response);
    display_close(s->backend);
    xcb_disconnect(s->client);
    free(s);
}

int screen_mode(struct harness *s)
{
    struct xfb_reply response={0};
    struct xfb_blit tile={.req={.op=XFB_MODE,.box={0,0,WIDTH,HEIGHT}}};
    return submit(s,&tile,&response);
}

int screen_tile(struct harness *s,unsigned x,unsigned y,unsigned w,unsigned h,
                const uint8_t *bits,size_t n)
{
    struct xfb_reply response={0};
    struct xfb_blit tile={.req={.op=XFB_BLIT,.box={x,y,w,h}}};
    if (x>=WIDTH || y>=HEIGHT || w>WIDTH-x || h>HEIGHT-y || !w || !h ||
        w*h>XFB_PIXELS || !bits || n!=((w+7)/8)*h) return -EINVAL;
    for (unsigned r=0;r<h;r++) {
        for (unsigned i=0;i<w;i++) {
            uint8_t b=bits[r*((w+7)/8)+i/8];
            tile.pixels[r*w+i]=(b&(1u<<(i%8)))?0xd3f1ee:0x101a25;
        }
    }
    return submit(s,&tile,&response);
}

int screen_events(struct harness *s,struct xfb_event *events)
{
    struct xfb_reply response={0};
    struct xfb_blit tile={.req={.op=XFB_POLL,.ack=s->ack}};
    int rc=submit(s,&tile,&response);
    if (rc) return rc;
    struct xfb_input *p=&response.input;
    if (p->serial!=s->ack+(p->count>0)) return -EPROTO;
    memcpy(events,p->events,sizeof(*events)*p->count);
    s->ack=p->serial;
    return (int)p->count;
}

int screen_find(struct harness *s)
{
    if (s->window) return 1;
    xcb_connection_t *c=s->client;
    const char title[]="XNULINUX software display";
    xcb_query_tree_reply_t *tree=xcb_query_tree_reply(c,xcb_query_tree(c,s->root),NULL);
    if (!tree) return -EIO;
    xcb_window_t *children=xcb_query_tree_children(tree);
    int n=xcb_query_tree_children_length(tree);
    for (int i=0;i<n;i++) {
        xcb_window_t w=children[i];
        xcb_get_property_reply_t *v=xcb_get_property_reply(c,
            xcb_get_property(c,0,w,XCB_ATOM_WM_NAME,XCB_ATOM_STRING,0,64),NULL);
        int match=v && v->format==8 && xcb_get_property_value_length(v)==(int)sizeof title-1 &&
                    !memcmp(xcb_get_property_value(v),title,sizeof title-1);
        free(v);
        if (!match) continue;
        xcb_get_window_attributes_reply_t *a=xcb_get_window_attributes_reply(c,
            xcb_get_window_attributes(c,w),NULL);
        xcb_get_geometry_reply_t *g=xcb_get_geometry_reply(c,xcb_get_geometry(c,w),NULL);
        if (a && a->map_state==XCB_MAP_STATE_VIEWABLE && g && g->width==WIDTH &&
            g->height==HEIGHT && g->depth==24) s->window=w;
        free(a); free(g);
        if (s->window) break;
    }
    free(tree);
    return s->window?1:0;
}

int screen_event(struct harness *s,int kind,unsigned detail,int x,int y)
{
    if (!s->window) return -ENODEV;
    uint32_t mask;
    switch (kind) {
    case XCB_KEY_PRESS: mask=XCB_EVENT_MASK_KEY_PRESS; break;
    case XCB_KEY_RELEASE: mask=XCB_EVENT_MASK_KEY_RELEASE; break;
    case XCB_BUTTON_PRESS: mask=XCB_EVENT_MASK_BUTTON_PRESS; break;
    case XCB_BUTTON_RELEASE: mask=XCB_EVENT_MASK_BUTTON_RELEASE; break;
    case XCB_MOTION_NOTIFY: mask=XCB_EVENT_MASK_POINTER_MOTION; break;
    default: return -EINVAL;
    }
    /* These five core X11 events have the same 32-byte wire layout. */
    xcb_key_press_event_t ev={ .response_type=kind,.detail=detail,
        .root=s->root,.event=s->window,.event_x=x,.event_y=y,.same_screen=1 };
    _Static_assert(sizeof(ev)==32,"X11 core event size");
    xcb_void_cookie_t seq=xcb_send_event_checked(s->client,0,s->window,mask,(const char *)&ev);
    xcb_generic_error_t *err=xcb_request_check(s->client,seq);
    if (err) { free(err); return -EIO; }
    return xcb_connection_has_error(s->client)?-EIO:0;
}

int screen_rgb(struct harness *s,uint8_t *rgb,size_t cap)
{
    if (!s->window || !rgb || cap!=RGB_BYTES) return -EINVAL;
    xcb_get_image_cookie_t q=xcb_get_image(s->client,XCB_IMAGE_FORMAT_Z_PIXMAP,
        s->window,0,0,WIDTH,HEIGHT,UINT32_MAX);
    xcb_get_image_reply_t *r=xcb_get_image_reply(s->client,q,NULL);
    if (!r || r->depth!=24 || xcb_get_image_data_length(r)!=WIDTH*HEIGHT*4) {
        free(r); return -EIO;
    }
    const uint8_t *src=xcb_get_image_data(r);
    for (size_t i=0;i<WIDTH*HEIGHT;i++) {
        rgb[i*3]=src[i*4+2];
        rgb[i*3+1]=src[i*4+1];
        rgb[i*3+2]=src[i*4];
    }
    free(r);
    return 0;
}
