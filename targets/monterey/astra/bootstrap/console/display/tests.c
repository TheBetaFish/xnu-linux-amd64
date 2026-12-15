/* SPDX-License-Identifier: GPL-2.0-only
 * X11 software scanout and input on real Xvfb. AF_UNIX SOCK_SEQPACKET
 * emulates the transport only. No Darwin kernel or hardware is running.
 */
#define _POSIX_C_SOURCE 200809L
#include <assert.h>
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <time.h>
#include <unistd.h>
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include "display.h"
#include "xnu/bsd/kern/xnufb.h"
#include "root_hostcall.h"

static int sv[2];
static uint64_t serial;
static struct display *viewer;
static struct root_medium *medium;
static Display *server;
static Window win;
static unsigned long payloads;

static void pause_ms(int ms)
{
    struct timespec ts={.tv_nsec=ms*1000000};
    nanosleep(&ts,NULL);
}
static size_t exchange(const void *bytes, size_t n, void *out, size_t cap)
{
    unsigned char packet[16328];
    uint64_t got;
    ++serial;
    assert(n+8<=sizeof packet);
    memcpy(packet,&serial,8);
    memcpy(packet+8,bytes,n);
    assert(write(sv[0],packet,8+n)==(ssize_t)(8+n));
    assert(root_exchange(sv[1],medium,display_serve,viewer)==1);
    ssize_t r=read(sv[0],packet,sizeof packet);
    assert(r>=8 && (size_t)r-8<=cap);
    memcpy(&got,packet,8);
    assert(got==serial);
    memcpy(out,packet+8,r-8);
    return r-8;
}
static void md0(void)
{
    unsigned char q[56]={0},r[512];
    memcpy(q,"XNUMD001",8);
    q[8]=1;
    assert(exchange(q,sizeof q,r,sizeof r)==48);
    assert(!memcmp(r,"XNUMD001",8));
    uint64_t sz;
    memcpy(&sz,r+8,8);
    assert(sz==8388608);
    memcpy(q+24,r+16,32);
    q[8]=2;
    q[13]=2;
    q[17]=4;
    assert(exchange(q,sizeof q,r,sizeof r)==512);
    assert(!memcmp(r,"H+\0\4",4));
    printf("md0, same dispatcher: %lu bytes, sector 2 H+ volume header read\n",(unsigned long)sz);
}
static struct xfb_req req(unsigned op)
{
    return (struct xfb_req){ .magic=XFB_MAGIC,.session=19,.op=op };
}
static struct xfb_input invoke(const void *q, size_t len)
{
    struct xfb_reply r={0};
    const struct xfb_req *a=q;
    size_t n=exchange(q,len,&r,sizeof r);
    assert(n>=XFB_REPLY_BYTES && r.magic==XFB_MAGIC && r.session==a->session);
    assert(xfb_valid_input(&r.input));
    assert(n==XFB_REPLY_BYTES+8*r.input.count);
    ++payloads;
    return r.input;
}
static void reject(const void *q, size_t len)
{
    struct xfb_reply r;
    assert(!exchange(q,len,&r,sizeof r));
}

static Window lookup(void)
{
    for (int i=0;i<100;i++) {
        Window root,parent,*children=NULL,found=None;
        unsigned n;
        assert(XQueryTree(server,DefaultRootWindow(server),&root,&parent,&children,&n));
        for (unsigned j=0;j<n;j++) {
            char *name=NULL;
            XWindowAttributes attr;
            if (XFetchName(server,children[j],&name) && name &&
                !strcmp(name,"XNULINUX software display") && XGetWindowAttributes(server,children[j],&attr) &&
                attr.width==640 && attr.height==400 && attr.map_state==IsViewable) found=children[j];
            XFree(name);
        }
        XFree(children);
        if (found!=None) return found;
        pause_ms(10);
    }
    return None;
}
static void pixel(int x,int y,unsigned long wanted)
{
    unsigned long actual=0;
    for (int i=0;i<120;i++) {
        XImage *img=XGetImage(server,win,x,y,1,1,AllPlanes,ZPixmap);
        assert(img);
        actual=XGetPixel(img,0,0)&0xffffff;
        XDestroyImage(img);
        if (actual==wanted) return;
        pause_ms(5);
    }
    fprintf(stderr,"pixel %d,%d expected %lx actual %lx\n",x,y,wanted,actual);
    abort();
}
static void paint(void)
{
    struct xfb_blit tile={.req=req(XFB_BLIT)};
    for (unsigned y=0;y<400;y+=3) {
        unsigned rows=y==399?1:3;
        tile.req.box=(struct xfb_box){0,y,640,rows};
        for (unsigned j=0;j<rows;j++) for (unsigned i=0;i<640;i++)
            tile.pixels[j*640+i]=0xfa000000 | ((i%256)<<16) | (((y+j)%256)<<8) | 0x3b;
        invoke(&tile,sizeof(tile.req)+4*640*rows);
        if (y==90) md0();
    }
    pixel(639,399,0x7f8f3b);
    pixel(0,0,0x00003b);
    pixel(221,112,0xdd703b);
    tile.req.box=(struct xfb_box){221,112,1,1};
    tile.pixels[0]=0xff104060;
    invoke(&tile,sizeof(tile.req)+4);
    pixel(221,112,0x104060);
    pixel(220,112,0xdc703b);
    XClearArea(server,win,0,0,640,400,True);
    XSync(server,False);
    pixel(221,112,0x104060);
    puts("XGetImage confirmed 640x400 XRGB, row boundaries, damage isolation and exposure redraw");
}
static void send_event(int t,int value,int x,int y)
{
    XEvent e={0};
    e.xany.display=server; e.xany.window=win; e.type=t;
    long mask=0;
    switch (t) {
    case KeyPress: case KeyRelease:
        e.xkey.keycode=value; mask=t==KeyPress?KeyPressMask:KeyReleaseMask; break;
    case MotionNotify:
        e.xmotion.x=x; e.xmotion.y=y;
        mask=PointerMotionMask; break;
    case ButtonPress: case ButtonRelease:
        e.xbutton.button=value; e.xbutton.x=x; e.xbutton.y=y;
        mask=t==ButtonPress?ButtonPressMask:ButtonReleaseMask; break;
    case FocusOut:
        e.xfocus.mode=NotifyNormal; e.xfocus.detail=NotifyNonlinear;
        mask=FocusChangeMask; break;
    default: abort();
    }
    assert(XSendEvent(server,win,False,mask,&e));
}
static struct xfb_input poll_input(unsigned ack)
{
    struct xfb_req q=req(XFB_POLL);
    q.ack=ack;
    return invoke(&q,sizeof q);
}
static void events(void)
{
    struct xfb_input initial=poll_input(0);
    unsigned ack=initial.serial;
    /* Deliver an event bearing an obsolete window ID to the live X client. */
    XEvent stale={0};
    stale.xkey.type=KeyPress;
    stale.xkey.display=server;
    stale.xkey.window=DefaultRootWindow(server);
    stale.xkey.keycode=39;
    assert(XSendEvent(server,win,False,KeyPressMask,&stale));
    send_event(KeyPress,38,0,0);
    send_event(KeyRelease,38,0,0);
    send_event(MotionNotify,0,3,4);
    send_event(MotionNotify,0,639,399);
    send_event(ButtonPress,1,639,399);
    send_event(ButtonPress,5,639,399);
    send_event(KeyPress,50,0,0);
    send_event(FocusOut,0,0,0);
    XSync(server,False);
    pause_ms(100);
    struct xfb_input batch=poll_input(ack);
    struct xfb_input replay=poll_input(ack);
    assert(batch.count && batch.serial==ack+1 && !memcmp(&batch,&replay,sizeof batch));
    int a=0,shift=0,left=0,x=0,y=0,wheel=0;
    for (unsigned j=0;j<batch.count;j++) {
        struct xfb_event e=batch.events[j];
        printf("evdev %u %u %d\n",e.type,e.code,e.value);
        assert(!(e.type==1 && e.code==31)); /* stale XID */
        if (e.type==1 && e.code==30) a|=1<<e.value;
        if (e.type==1 && e.code==42) shift|=1<<e.value;
        if (e.type==1 && e.code==272) left|=1<<e.value;
        if (e.type==3 && !e.code) x=e.value;
        if (e.type==3 && e.code==1) y=e.value;
        if (e.type==2 && e.code==8) wheel+=e.value;
    }
    assert(a==3 && shift==3 && left==3 && x==32767 && y==32767 && wheel==-1);
    assert(!poll_input(batch.serial).count);
    struct xfb_req q=req(XFB_POLL);
    q.ack=batch.serial+10;
    reject(&q,sizeof q);
    puts("XSendEvent confirmed XID rejection, keys, absolute position, wheel, focus releases and replay");
    /* Keep the first batch outstanding during overload. A repeated poll must
     * return identical data and the last delivered key must be released. */
    for (int k=0;k<1200;k++) {
        send_event(KeyPress,38,0,0);
        send_event(KeyRelease,38,0,0);
    }
    XSync(server,False);
    pause_ms(180);
    ack=batch.serial;
    int down=0;
    unsigned count=0;
    for (int k=0;k<90;k++) {
        struct xfb_input part=poll_input(ack);
        if (!part.count) break;
        if (!k) {
            struct xfb_input again=poll_input(ack);
            assert(!memcmp(&part,&again,sizeof part));
        }
        assert(part.serial==ack+1);
        ack=part.serial;
        for (unsigned j=0;j<part.count;j++) {
            if (part.events[j].type==1 && part.events[j].code==30) {
                down=part.events[j].value;
                ++count;
            }
        }
    }
    assert(count>0 && !down && !poll_input(ack).count);
    printf("Queued %u key transitions through pressure, last state released\n",count);
}
int main(int argc,char **argv)
{
    assert(argc==3);
    setbuf(stdout,NULL);
    medium=root_open(argv[1],argv[2]);
    if (!medium) { perror("fixture");return 1; }
    assert(!socketpair(AF_UNIX,SOCK_SEQPACKET,0,sv));
    viewer=display_open();
    server=XOpenDisplay(NULL);
    assert(viewer && server);
    md0();
    struct xfb_req m=req(XFB_MODE);
    reject(&m,sizeof m);
    m.box=(struct xfb_box){0,0,640,400};
    reject(&m,sizeof m-1);
    invoke(&m,sizeof m);
    reject(&m,sizeof m);
    win=lookup();
    assert(win!=None);
    struct xfb_blit bad={.req=req(XFB_BLIT)};
    bad.req.box=(struct xfb_box){639,399,2,1};
    reject(&bad,40);
    bad.req.box=(struct xfb_box){0,0,640,4};
    reject(&bad,sizeof bad);
    bad.req.box=(struct xfb_box){0,0,1,1};
    reject(&bad,sizeof bad);
    bad.req.session++;
    reject(&bad,36);
    paint();
    events();
    struct xfb_req done=req(XFB_CLOSE);
    invoke(&done,sizeof done);
    reject(&done,sizeof done);
    md0();
    display_close(viewer);
    XCloseDisplay(server);
    close(sv[0]); close(sv[1]); root_close(medium);
    printf("Completed %lu display exchanges, transport sequence %lu\n",payloads,(unsigned long)serial);
    return 0;
}
