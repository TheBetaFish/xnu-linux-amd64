/* SPDX-License-Identifier: MIT
 * XNULINUX, Codex (OpenAI). Development-only x86_64 Darwin framebuffer terminal.
 * The real Darwin PTY and /bin/dsh own command processing. The screen uses
 * Ka-Ping Yee's ISO font in Monterey XNU, osfmk/console/iso_font.c.
 * Mirror video_console.c's low-bit-first glyph order. ASCII, US key positions.
 */
#include "darwin.h"
#include "xnu/bsd/kern/xnufb.h"
#include "iso_font.c"

#define COLS 80
#define ROWS 25
#define HIST 128
#define CELLS 15
_Static_assert(CELLS * 8 * 16 == XFB_PIXELS, "tile width");
static unsigned char screen[HIST][COLS], shown[ROWS][COLS], keys[256];
static int row, col, top, history, offset, caps, mouse_col, mouse_row;
static int sx=-1, ex=-1, dragging;
static struct xfb_blit tile;
static struct xfb_input batch;

/* SPDX-License-Identifier: MIT
 * Standalone DP361 development transport for the shared Darwin fbterm.
 * Each eight guest-rendered pixels encode a byte in LSB-first order.
 */
static struct termios saved_tty;
static int changed;
static const char digits[]="0123456789abcdef";
static void hexout(char **p, unsigned x, unsigned n) {
    while(n) { --n; *(*p)++=digits[(x>>(4*n))&15]; }
}
static int digit(char c) {
    if (c>='0' && c<='9') return c-'0';
    if (c>='a' && c<='f') return c-'a'+10;
    return -1;
}
static long transport_mode(struct xfb_box *mode) {
    if (mode->w!=640 || mode->h!=400 || CTL(0,TIOCGETA,&saved_tty)<0) return -1;
    struct termios plain=saved_tty;
    plain.c_lflag |= ICANON;
    plain.c_lflag &= ~(ECHO | ECHONL | IEXTEN | ISIG);
    plain.c_iflag &= ~(IXON | ICRNL);
    plain.c_oflag &= ~OPOST;
    if (CTL(0,TIOCSETA,&plain)<0) return -1;
    changed=1;
    for (int y=0; y<ROWS; ++y)
        for (int x=0; x<COLS; ++x) shown[y][x]=' ';
    return say(1,"\n@MODE 640 400 101a25 d3f1ee\n");
}
static long transport_tile(const struct xfb_blit *b) {
    const struct xfb_box box=b->req.box;
    if (!xfb_valid_rect((struct xfb_box){0,0,640,400},box) || box.w%8 || box.h!=16) return -1;
    char msg[512],*p=msg;
    *p++='@'; *p++='B';
    hexout(&p,box.x,3); hexout(&p,box.y,3); hexout(&p,box.w,2);
    for (int k=0;k<box.w*16;k+=8) {
        unsigned v=0;
        for (int j=0;j<8;j++) {
            unsigned c=b->pixels[k+j];
            if (c==0xd3f1ee) v|=1U<<j;
            else if (c!=0x101a25) return -1;
        }
        hexout(&p,v,2);
    }
    *p++='\n';
    return emit(1,msg,p-msg);
}
static long transport_input(struct xfb_input *b) {
    char line[140];
    if (say(1,"@P\n")) return -1;
    long n;
    do { n=D3(read,0,line,sizeof line); } while(n==-EINTR_D);
    if (n<1 || line[n-1]!='\n' || (n-1)%16 || n>129) return -1;
    b->count=(unsigned)(n-1)/16;
    unsigned char *raw=(unsigned char *)b->events;
    for (int i=0;i<n-1;i+=2) {
        int hi=digit(line[i]),lo=digit(line[i+1]);
        if (hi<0 || lo<0) return -1;
        raw[i/2]=(unsigned char)(16*hi+lo);
    }
    if (b->count) b->serial++;
    return xfb_valid_input(b)?0:-1;
}
static long transport(int fd, unsigned long cmd, void *data) {
    if (fd < 3) return -1;
    if (cmd==XFB_SET_MODE) return transport_mode(data);
    if (cmd==XFB_PUT) return transport_tile(data);
    if (cmd==XFB_GET) return transport_input(data);
    return -1;
}
static int fb_serial(void);
int main(void) {
    int rc=fb_serial();
    if (changed) {
        if (CTL(0,TIOCSETA,&saved_tty)<0) return 1;
        say(1,"\n@CLOSE ");
        decimal(1,rc);
        say(1,"\n");
    }
    return rc;
}

static void newline(void)
{
    col=0;
    if (++row < ROWS) return;
    row=ROWS-1;
    top=(top+1)%HIST;
    if (history<HIST-ROWS) history++;
    if (offset && offset<history) ++offset;
    for (int j=0;j<COLS;j++) screen[(top+row)%HIST][j]=0;
    sx=ex=-1;
}

static void output(unsigned char c)
{
    if (c=='\r') col=0;
    else if (c=='\n') newline();
    else if (c=='\b') { if (col) --col; }
    else if (c=='\t') {
        int spaces=8-col%8;
        while (spaces--) output(' ');
    } else if (c>=32 && c<127) {
        if (col==COLS) newline();
        screen[(top+row)%HIST][col++]=c;
    }
}

static unsigned char cell(int x, int y)
{
    unsigned char ch=screen[(top+HIST-offset+y)%HIST][x];
    if (!ch) ch=' ';
    int p=y*COLS+x;
    int marked=sx>=0 && ((sx<=p && p<=ex) || (ex<=p && p<=sx));
    if (marked || (!offset && x==col && y==row)) ch|=128;
    return ch;
}

/* Send changed character runs, with no acknowledgement of unrelated pixels. */
static int flush_screen(int fd)
{
    for (int y=0;y<ROWS;y++) {
        int x=0;
        while (x<COLS) {
            if (cell(x,y)==shown[y][x]) { ++x; continue; }
            int start=x;
            while (x<COLS && x-start<CELLS && cell(x,y)!=shown[y][x]) ++x;
            int width=(x-start)*8;
            for (int j=start;j<x;j++) {
                unsigned char ch=cell(j,y);
                for (int r=0;r<16;r++) {
                    unsigned bits=iso_font[16*(ch&127)+r];
                    if (ch&128) bits^=255;
                    for (int b=0;b<8;b++)
                        tile.pixels[r*width+8*(j-start)+b]=(bits&(1u<<b))?0xd3f1ee:0x101a25;
                }
            }
            tile.req.box=(struct xfb_box){8*start,16*y,width,16};
            long rc=transport(fd,XFB_PUT,&tile);
            if (rc<0) return report("XFB_PUT",rc);
            for (int j=start;j<x;j++) shown[y][j]=cell(j,y);
        }
    }
    return 0;
}

static int input_event(int master, struct xfb_event e)
{
    static const char plain[]="\0\0331234567890-=\177\tqwertyuiop[]\r\0asdfghjkl;'"
        "`\0\\zxcvbnm,./\0*\0 ";
    static const char shift[]="\0\033!@#$%^&*()_+\177\tQWERTYUIOP{}\r\0ASDFGHJKL:\""
        "~\0|ZXCVBNM<>?\0*\0 ";
    if (e.type==3) {
        if (e.code) mouse_row=e.value*ROWS/32768;
        else mouse_col=e.value*COLS/32768;
        if (dragging) ex=mouse_row*COLS+mouse_col;
    } else if (e.type==2) {
        offset+=e.value*3;
        if (offset<0) offset=0;
        if (offset>history) offset=history;
        sx=ex=-1;
        dragging=0;
    } else if (e.type==1 && e.code==272) {
        dragging=e.value;
        if (dragging) sx=ex=mouse_row*COLS+mouse_col;
    } else if (e.type==1 && e.code==273 && e.value) {
        offset=0;
        sx=ex=-1;
        dragging=0;
    } else if (e.type==1 && e.code<256) {
        int key=e.code;
        keys[key]=e.value;
        if (!e.value) return 0;
        if (key==58) { caps^=1; return 0; }
        if ((unsigned)key>=sizeof plain-1) return 0;
        int upper=keys[42] || keys[54];
        if (caps && plain[key]>='a' && plain[key]<='z') upper^=1;
        char c=(upper?shift:plain)[key];
        if (!c) return 0;
        if ((keys[29] || keys[97]) && ((c>='A' && c<='Z') || (c>='a' && c<='z'))) c&=31;
        offset=0;
        sx=ex=-1;
        dragging=0;
        return emit(master,&c,1);
    }
    return 0;
}

static int terminal(int fd, int master, int pid)
{
    int status;
    for (;;) {
        if (flush_screen(fd)) return 1;
        long n=transport(fd,XFB_GET,&batch);
        if (n<0 || !xfb_valid_input(&batch)) return report("XFB_GET",n);
        for (unsigned i=0;i<batch.count;i++)
            if (input_event(master,batch.events[i])) return 1;
        struct { long sec; int usec; int pad; } tick={0,15000,0};
        unsigned reads=1u<<master;
        n=D5(select,master+1,&reads,0,0,&tick);
        if (n==-EINTR_D) continue;
        if (n<0) return report("select",n);
        if (!n) {
            n=reap(pid,&status,1);
            if (n==pid) return status ? 1 : 0;
            if (n<0) return report("wait4",n);
            continue;
        }
        unsigned char buf[512];
        n=D3(read,master,buf,sizeof buf);
        if (n==-EINTR_D) continue;
        if (n<=0) {
            if (reap(pid,&status,0)!=pid) return 1;
            return status ? 1 : 0;
        }
        for (long i=0;i<n;i++) output(buf[i]);
    }
}

static int fb_serial(void)
{
    struct xfb_box mode={0,0,COLS*8,ROWS*16};
    struct winsize ws={ROWS,COLS,COLS*8,ROWS*16};
    char name[128];
    int fd=D2(sys_dup2,0,3);
    if (fd<3) return report(XFB_PATH,fd);
    long n=transport(fd,XFB_SET_MODE,&mode);
    if (n<0) return report("XFB_SET_MODE",n);
    int master=D2(open,"/dev/ptmx",RDWR_NOCTTY);
    if (master<3 || master>=32) return report("ptmx",master);
    if ((n=CTL(master,TIOCPTYGRANT,0))<0 || (n=CTL(master,TIOCPTYUNLK,0))<0 ||
        (n=CTL(master,TIOCPTYGNAME,name))<0) return report("pty",n);
    name[sizeof name-1]=0;
    int slave=D2(open,name,RDWR_NOCTTY);
    if (slave<0) return report("open replica",slave);
    if ((n=CTL(slave,TIOCSWINSZ,&ws))<0) return report("TIOCSWINSZ",n);
    long pid=spawn_copy();
    if (pid<0) return report("fork",pid);
    if (!pid) {
        CLOSE(fd);
        CLOSE(master);
        if ((n=D0(setsid))<0 || (n=CTL(slave,TIOCSCTTY,0))<0) return report("ctty",n);
        for (int i=0;i<3;i++) if ((n=D2(sys_dup2,slave,i))<0) return report("dup2",n);
        CLOSE(slave);
        char *av[]={"dsh",0};
        return report("/bin/dsh",run("/bin/dsh",av));
    }
    CLOSE(slave);
    int result=terminal(fd,master,pid);
    CLOSE(master);
    CLOSE(fd);
    return result;
}
