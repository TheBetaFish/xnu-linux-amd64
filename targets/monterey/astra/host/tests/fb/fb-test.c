/* SPDX-License-Identifier: GPL-2.0-only
 * Component test of devices/fb/host-fb.c. Claude (Anthropic), Astra 1.
 * Cloud only: fake scanout file, FIFO input nodes, synchronous display_serve.
 * No /dev/fb0, no evdev, no VT, no FKI device, no XNU.
 */
#define _GNU_SOURCE
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>
#include <linux/input.h>
#include "xnu/bsd/kern/xnufb.h"
#include "display-channel.h"
#include "xfb_present.h"

#define FBW 1280u
#define FBH 800u
#define STRIDE (FBW*4u+64u)
#define MW 1024u
#define MH 768u
#define OX ((FBW-MW)/2)
#define OY ((FBH-MH)/2)

static int failures;
static const char *root;
static struct display *d;
static void check(const char *what, int ok)
{
    printf("%s: %s\n",ok?"PASS":"FAIL",what);
    if (!ok) failures++;
}
static void pause_ms(int ms)
{
    struct timespec t={ms/1000,(ms%1000)*1000000L};
    nanosleep(&t,NULL);
}
static char *path(const char *leaf)
{
    static char p[512];
    snprintf(p,sizeof p,"%s/%s",root,leaf);
    return p;
}
static int device(const char *name, const char *caps)
{
    char leaf[64];
    snprintf(leaf,sizeof leaf,"input/%s.caps",name);
    FILE *c=fopen(path(leaf),"w"); fputs(caps,c); fclose(c);
    snprintf(leaf,sizeof leaf,"input/%s",name);
    if (mkfifo(path(leaf),0600)) abort();
    return open(path(leaf),O_RDWR|O_CLOEXEC);
}
static void emit(int fd, unsigned type, unsigned code, int value)
{
    struct input_event e={.type=type,.code=code,.value=value};
    if (write(fd,&e,sizeof e)!=sizeof e) abort();
}
static void key(int fd, unsigned code, int value)
{
    emit(fd,EV_KEY,code,value);
    emit(fd,EV_SYN,SYN_REPORT,0);
}
static long req(unsigned long long session, unsigned op, unsigned ack, struct xfb_box b,
                const void *pixels, void *reply, size_t cap)
{
    static unsigned char buf[sizeof(struct xfb_req)+4*XFB_PIXELS];
    struct xfb_req q={XFB_MAGIC,session,op,ack,b};
    size_t len=sizeof q;
    memcpy(buf,&q,sizeof q);
    if (pixels) { memcpy(buf+sizeof q,pixels,4u*b.w*b.h); len+=4u*b.w*b.h; }
    return display_serve(d,buf,len,reply,cap);
}
static unsigned serial;
/* Poll once, acknowledging the previous batch, and copy the events out. */
static int poll_events(unsigned long long session, struct xfb_event *out, int *valid)
{
    struct xfb_reply r;
    long rc=req(session,XFB_POLL,serial,(struct xfb_box){0},NULL,&r,sizeof r);
    if (rc<0) return (int)rc;
    *valid=xfb_valid_input(&r.input) && rc==(long)(XFB_REPLY_BYTES+r.input.count*8u);
    memcpy(out,r.input.events,r.input.count*sizeof *out);
    serial=r.input.serial;
    return (int)r.input.count;
}
static int same(const struct xfb_event *got, int n, const struct xfb_event *want, int m)
{
    if (n!=m) {
        printf("  got %d events, want %d:", n, m);
        for (int i=0;i<n;i++) printf(" (%u,%u,%d)",got[i].type,got[i].code,got[i].value);
        printf("\n");
        return 0;
    }
    for (int i=0;i<n;i++)
        if (got[i].type!=want[i].type || got[i].code!=want[i].code || got[i].value!=want[i].value) {
            printf("  event %d: (%u,%u,%d) want (%u,%u,%d)\n",i,got[i].type,got[i].code,got[i].value,
                   want[i].type,want[i].code,want[i].value);
            return 0;
        }
    return 1;
}
static unsigned coord(int v, int max)
{
    return v<=0?0:v>=max-1?32767u:(unsigned)(v*32767/(max-1));
}
static int logged(const char *line)
{
    char buf[8192]={0};
    FILE *f=fopen(path("log"),"r");
    if (!f) return 0;
    size_t n=fread(buf,1,sizeof buf-1,f);
    buf[n]=0;
    fclose(f);
    return strstr(buf,line)!=NULL;
}
static void reset_log(void) { fclose(fopen(path("log"),"w")); }
static unsigned pattern(unsigned x, unsigned y) { return ((x*7u+y*13u)^0x00a5c3u)&0xffffffu; }

int main(int argc, char **argv)
{
    if (argc!=2) return 2;
    root=argv[1];
    setenv("FAKE_DIR",root,1);
    mkdir(path("input"),0700);
    FILE *g=fopen(path("fb.geom"),"w"); fprintf(g,"%u %u %u\n",FBW,FBH,STRIDE); fclose(g);
    int fbf=open(path("fb"),O_RDWR|O_CREAT|O_TRUNC,0600);
    static unsigned char fill[STRIDE*FBH];
    memset(fill,0x55,sizeof fill);
    if (write(fbf,fill,sizeof fill)!=(ssize_t)sizeof fill) abort();
    unsigned char *fb=mmap(NULL,sizeof fill,PROT_READ,MAP_SHARED,fbf,0);
    int kbd=device("event0","1\n"), mouse=device("event1","2\n");
    int tablet=device("event2","4 0 4095 0 4095\n"), pad=device("event3","8 0 1000 0 1000\n");
    reset_log();

    d=display_open();
    check("display_open on an XRGB8888 scanout and four input nodes",d!=NULL);
    if (!d) return 1;
    pause_ms(60);
    check("no grab and no graphics mode before a Darwin session",!logged("grab") && !logged("console"));
    key(kbd,KEY_Q,1); key(kbd,KEY_Q,0);
    pause_ms(60);

    unsigned char reply[XFB_REPLY_BYTES+8*XFB_EVENTS];
    long rc=req(7,XFB_IOSTART,0,(struct xfb_box){0,0,MW,MH},NULL,reply,sizeof reply);
    check("IOSTART 1024x768 accepted",rc==XFB_REPLY_BYTES);
    pause_ms(60);
    check("session takes KD_GRAPHICS and grabs every node",logged("console 1") &&
          logged("grab event0 1") && logged("grab event1 1") && logged("grab event2 1") && logged("grab event3 1"));
    struct xfb_timing t;
    rc=req(7,XFB_TIMING,0,(struct xfb_box){0},NULL,&t,sizeof t);
    check("TIMING ready=1, measured=0, no invented refresh",rc==sizeof t && t.ready==1 && !t.measured && !t.refresh_16_16);
    int black=1;
    for (unsigned y=0;y<FBH;y++) for (unsigned x=0;x<FBW;x++)
        if (*(unsigned *)(fb+y*STRIDE+x*4)) black=0;
    check("scanout cleared to black at session start",black);

    static unsigned tile[XFB_PIXELS];
    long blits=0, ok=0;
    for (unsigned y=0;y<MH;y+=30) for (unsigned x=0;x<MW;x+=64) {
        unsigned h=MH-y<30?MH-y:30;
        for (unsigned r=0;r<h;r++) for (unsigned c=0;c<64;c++) tile[r*64+c]=pattern(x+c,y+r);
        blits++;
        ok+=req(7,XFB_BLIT,0,(struct xfb_box){x,y,64,h},tile,reply,sizeof reply)==XFB_REPLY_BYTES;
    }
    check("every BLIT tile accepted",blits==ok);
    pause_ms(80);
    long bad=0, outside=0;
    for (unsigned y=0;y<FBH;y++) for (unsigned x=0;x<FBW;x++) {
        unsigned v=*(unsigned *)(fb+y*STRIDE+x*4);
        int in=x>=OX && x<OX+MW && y>=OY && y<OY+MH;
        if (in && v!=pattern(x-OX,y-OY)) bad++;
        if (!in && v) outside++;
    }
    check("all 786432 pixels centred at (128,16) with the line stride",bad==0);
    check("nothing drawn outside the Darwin mode",outside==0);

    struct xfb_event ev[XFB_EVENTS];
    int valid=0, n;
    key(kbd,KEY_A,1); key(kbd,KEY_A,2); key(kbd,KEY_A,0);
    pause_ms(60);
    n=poll_events(7,ev,&valid);
    struct xfb_event want_key[]={{EV_KEY,KEY_A,1},{0,0,0},{EV_KEY,KEY_A,0},{0,0,0}};
    check("key press/release forwarded, autorepeat dropped, earlier keys absent",valid && same(ev,n,want_key,4));

    emit(mouse,EV_REL,REL_X,10); emit(mouse,EV_REL,REL_Y,-5); emit(mouse,EV_SYN,SYN_REPORT,0);
    key(mouse,BTN_LEFT,1); key(mouse,BTN_LEFT,0);
    emit(mouse,EV_REL,REL_WHEEL,1); emit(mouse,EV_SYN,SYN_REPORT,0);
    pause_ms(60);
    n=poll_events(7,ev,&valid);
    unsigned ax=coord(MW/2+10,MW), ay=coord(MH/2-5,MH);
    struct xfb_event want_ptr[]={
        {EV_ABS,ABS_X,(int)ax},{EV_ABS,ABS_Y,(int)ay},{0,0,0},
        {EV_ABS,ABS_X,(int)ax},{EV_ABS,ABS_Y,(int)ay},{EV_KEY,BTN_LEFT,1},{0,0,0},
        {EV_ABS,ABS_X,(int)ax},{EV_ABS,ABS_Y,(int)ay},{EV_KEY,BTN_LEFT,0},{0,0,0},
        {EV_REL,REL_WHEEL,1},{0,0,0}};
    check("relative mouse becomes absolute XnuInput pointer, button and wheel",valid && same(ev,n,want_ptr,13));

    emit(tablet,EV_ABS,ABS_X,4095); emit(tablet,EV_ABS,ABS_Y,0); emit(tablet,EV_SYN,SYN_REPORT,0);
    pause_ms(40);
    n=poll_events(7,ev,&valid);
    struct xfb_event want_tab[]={{EV_ABS,ABS_X,32767},{EV_ABS,ABS_Y,0},{0,0,0}};
    check("absolute device scaled from its ABS range",valid && same(ev,n,want_tab,3));
    emit(pad,EV_KEY,BTN_TOUCH,1); emit(pad,EV_ABS,ABS_X,500); emit(pad,EV_ABS,ABS_Y,500); emit(pad,EV_SYN,SYN_REPORT,0);
    emit(pad,EV_ABS,ABS_X,400); emit(pad,EV_SYN,SYN_REPORT,0);
    emit(pad,EV_KEY,BTN_TOUCH,0); emit(pad,EV_SYN,SYN_REPORT,0);
    pause_ms(60);
    n=poll_events(7,ev,&valid);
    int tx=1023-(100*1023/1000);
    struct xfb_event want_abs[]={{EV_ABS,ABS_X,(int)coord(tx,MW)},{EV_ABS,ABS_Y,0},{0,0,0}};
    check("touchpad moves relatively, no jump on first touch",valid && same(ev,n,want_abs,3));

    for (int i=0;i<40;i++) { emit(mouse,EV_REL,REL_X,1); emit(mouse,EV_SYN,SYN_REPORT,0); }
    pause_ms(60);
    n=poll_events(7,ev,&valid);
    check("unsent motion coalesces to one pointer report",valid && n==3 && ev[0].value==(int)coord(tx+40,MW));

    key(kbd,KEY_B,1);
    pause_ms(40);
    n=poll_events(7,ev,&valid);
    struct xfb_event want_b[]={{EV_KEY,KEY_B,1},{0,0,0}};
    check("held key delivered",valid && same(ev,n,want_b,2));
    close(kbd);
    pause_ms(80);
    n=poll_events(7,ev,&valid);
    struct xfb_event want_rel[]={{EV_KEY,KEY_B,0},{0,0,0}};
    check("unplugged keyboard: its held key is released to Darwin",valid && same(ev,n,want_rel,2));

    int kbd2=device("event4","1\n");
    pause_ms(1200);
    check("hot-plugged keyboard grabbed during the session",logged("grab event4 1"));
    key(kbd2,KEY_C,1); key(kbd2,KEY_C,0);
    pause_ms(60);
    n=poll_events(7,ev,&valid);
    struct xfb_event want_c[]={{EV_KEY,KEY_C,1},{0,0,0},{EV_KEY,KEY_C,0},{0,0,0}};
    check("hot-plugged keyboard delivers keys",valid && same(ev,n,want_c,4));

    reset_log();
    rc=req(7,XFB_CLOSE,0,(struct xfb_box){0},NULL,reply,sizeof reply);
    pause_ms(60);
    check("CLOSE returns the text console and ungrabs",rc==XFB_REPLY_BYTES && logged("console 0") &&
          logged("grab event4 0") && !logged("grab event4 1"));
    key(kbd2,KEY_D,1); key(kbd2,KEY_D,0);
    pause_ms(60);
    rc=req(8,XFB_MODE,0,(struct xfb_box){0,0,800,600},NULL,reply,sizeof reply);
    pause_ms(60);
    serial=0;
    n=poll_events(8,ev,&valid);
    check("keys typed without a session never reach the next session",rc==XFB_REPLY_BYTES && valid && n==0);
    rc=req(8,XFB_TIMING,0,(struct xfb_box){0},NULL,&t,sizeof t);
    check("plain MODE session has no IOKit timing",rc==-ESTALE);
    black=1;
    for (unsigned y=0;y<FBH;y++) for (unsigned x=0;x<FBW;x++)
        if (*(unsigned *)(fb+y*STRIDE+x*4)) black=0;
    check("new mode starts black, no pixels of the earlier mode",black);

    reset_log();
    key(kbd2,KEY_LEFTCTRL,1); key(kbd2,KEY_LEFTALT,1); key(kbd2,KEY_F12,1);
    pause_ms(80);
    n=poll_events(8,ev,&valid);
    check("Ctrl+Alt+F12 takes the display offline",n==-ENODEV);
    check("escape returns the console and ungrabs",logged("console 0") && logged("grab event4 0"));
    rc=req(9,XFB_MODE,0,(struct xfb_box){0,0,800,600},NULL,reply,sizeof reply);
    check("an offline display refuses a new session",rc==-ENODEV);
    display_close(d);
    check("display_close after offline",1);

    /* Refused ownership must not deliver input to both Darwin and Linux. */
    reset_log();
    fclose(fopen(path("grab-fail"),"w"));
    d=display_open();
    if (!d) abort();
    rc=req(10,XFB_IOSTART,0,(struct xfb_box){0,0,MW,MH},NULL,reply,sizeof reply);
    pause_ms(80);
    n=poll_events(10,ev,&valid);
    check("failed EVIOCGRAB takes display offline without KD_GRAPHICS",rc==XFB_REPLY_BYTES &&
          n==-ENODEV && !logged("console 1"));
    display_close(d);
    unlink(path("grab-fail"));

    reset_log();
    fclose(fopen(path("console-fail"),"w"));
    d=display_open();
    if (!d) abort();
    rc=req(11,XFB_IOSTART,0,(struct xfb_box){0,0,MW,MH},NULL,reply,sizeof reply);
    pause_ms(80);
    n=poll_events(11,ev,&valid);
    check("failed KDSETMODE rolls back grabs and refuses input",rc==XFB_REPLY_BYTES &&
          n==-ENODEV && logged("grab event4 0"));
    display_close(d);
    unlink(path("console-fail"));

    reset_log();
    d=display_open();
    if (!d) abort();
    rc=req(12,XFB_IOSTART,0,(struct xfb_box){0,0,MW,MH},NULL,reply,sizeof reply);
    pause_ms(80);
    fclose(fopen(path("grab-fail"),"w"));
    int badkbd=device("event5","1\n");
    pause_ms(1200);
    n=poll_events(12,ev,&valid);
    check("ungrabbable hot-plug input ends display ownership",rc==XFB_REPLY_BYTES && n==-ENODEV &&
          logged("console 0") && logged("grab event4 0"));
    display_close(d);
    unlink(path("grab-fail"));
    close(badkbd);
    close(mouse); close(tablet); close(pad); close(kbd2);
    printf("%s %d failures\n",failures?"FAIL":"PASS",failures);
    return failures!=0;
}
