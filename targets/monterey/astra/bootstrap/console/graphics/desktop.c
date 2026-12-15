/* SPDX-License-Identifier: MIT
 * OpenAI Codex. Two-window Darwin desktop for the XNULINUX development fixture.
 * PTYs, child processes, clipping and composition run in Darwin user space.
 * blit.inc and keyboard.inc are extracted verbatim from display/fbterm.c.
 */
#include "darwin.h"
#include "xnu/bsd/kern/xnufb.h"
#include "iso_font.c"
#define COLS 80
#define ROWS 25
#define CELLS 15
#define W 52
#define H 15
#define NW 2
struct window {
    int x,y,master,pid,row,col;
    unsigned char text[H][W];
};
static struct window wins[NW];
static int focus, held=-1, dx,dy, mx,my, caps;
static unsigned char keys[256],shown[ROWS][COLS],canvas[ROWS][COLS];
static struct xfb_blit tile;
static struct xfb_input batch;
_Static_assert(CELLS*8*16==XFB_PIXELS,"tile");
#ifdef SERIAL
#include "../transport.c"
#define CTL_FB transport
#else
#define CTL_FB CTL
#endif

static unsigned char cell(int x,int y) { return canvas[y][x]; }
#include "blit.inc"

static int clamp(int n, int a,int b) {return n<a?a:(n>b?b:n);}
static void put(struct window *w, unsigned char c) {
    if (c=='\r') {w->col=0; return;}
    if (c=='\b') {if (w->col) --w->col; return;}
    if (c=='\t') {int n=8-w->col%8; while(n--) put(w,' '); return;}
    if (c!='\n' && (c<32 || c>126)) return;
    if (c=='\n' || w->col==W) {
        w->col=0;
        if (++w->row==H) {
            w->row=H-1;
            for (int y=0;y<H;y++) for (int x=0;x<W;x++)
                w->text[y][x]=(y==H-1)?0:w->text[y+1][x];
        }
    }
    if (c!='\n') w->text[w->row][w->col++]=c;
}
static void label(int x,int y,const char *s,int mark) {
    for (; *s && x<COLS;x++) canvas[y][x]=*s++|mark;
}
static void compose(void) {
    for (int y=0;y<ROWS;y++) for (int x=0;x<COLS;x++)
        canvas[y][x]=' '|((y==0 || y==ROWS-1)?128:0);
    label(1,0,"XNULINUX    [F1 Terminal]    [F2 Files]                         Darwin 21.6.0",128);
    label(1,ROWS-1,"Click to focus    Drag title to move    Close with exit in Terminal, q in Files",128);
    for (int layer=0;layer<NW;layer++) {
        int i=layer?focus:1-focus;
        struct window *w=&wins[i];
        if (w->pid<=0) continue;
        int x=w->x, y=w->y, mark=layer?128:0;
        for (int k=0;k<W+2;k++) {
            canvas[y][x+k]='-'|mark;
            canvas[y+H+1][x+k]='-';
        }
        label(x+1,y,i?" Files ":" Terminal ",mark);
        label(x+W-11,y," pid ",mark);
        int pid=w->pid;
        for (int k=W-1;pid && k>W-7;k--,pid/=10)
            canvas[y][x+k]=('0'+pid%10)|mark;
        for (int r=0;r<H;r++) {
            unsigned char *p=&canvas[y+r+1][x];
            p[0]=p[W+1]='|';
            for (int c=0;c<W;c++)
                p[c+1]=(w->text[r][c]?w->text[r][c]:' ') |
                    ((layer && r==w->row && c==w->col)?128:0);
        }
    }
}
static int start(int fd, int i) {
    struct window *w=&wins[i];
    char name[128];
    struct winsize size={H,W,W*8,H*16};
    int master=D2(open,"/dev/ptmx",RDWR_NOCTTY);
    if (master<3 || master>=32) return report("master",master);
    w->master=master;
    if (CTL(master,TIOCPTYGRANT,0)<0 || CTL(master,TIOCPTYUNLK,0)<0 ||
        CTL(master,TIOCPTYGNAME,name)<0) return report("ptmx",-1);
    name[127]=0;
    int slave=D2(open,name,RDWR_NOCTTY);
    if (slave<3 || CTL(slave,TIOCSWINSZ,&size)<0) return report("slave",slave);
    int pid=spawn_copy();
    if (pid<0) return report("fork",pid);
    if (!pid) {
        CLOSE(fd);
        for (int j=0;j<NW;j++) if (wins[j].master>=3) CLOSE(wins[j].master);
        if (D0(setsid)<0 || CTL(slave,TIOCSCTTY,0)<0) D1(exit,126);
        for (int j=0;j<3;j++) if (D2(sys_dup2,slave,j)<0) D1(exit,126);
        CLOSE(slave);
        char *av[]={i?"files":"dsh",0};
        report(av[0],run(i?"/bin/files":"/bin/dsh",av));
        D1(exit,127);
        __builtin_trap();
    }
    CLOSE(slave);
    w->pid=pid;
    w->row=w->col=0;
    for (int y=0;y<H;y++) for (int x=0;x<W;x++) w->text[y][x]=0;
    focus=i;
    return 0;
}
static int choose(int fd,int i) {
    held=-1;
    if (!wins[i].pid) return start(fd,i);
    focus=i;
    return 0;
}
static int event(int fd,struct xfb_event e) {
    #include "keyboard.inc"
    if (e.type==3) {
        if (e.code) my=e.value*ROWS/32768;
        else mx=e.value*COLS/32768;
        if (held>=0) {
            wins[held].x=clamp(mx-dx,0,COLS-W-2);
            wins[held].y=clamp(my-dy,1,ROWS-H-3);
        }
    } else if (e.type==1 && e.code==272) {
        held=-1;
        if (!e.value) return 0;
        if (my==0 && mx>=13 && mx<26) return choose(fd,0);
        if (my==0 && mx>=30 && mx<40) return choose(fd,1);
        for (int k=0;k<NW;k++) {
            int i=k?1-focus:focus;
            struct window *w=&wins[i];
            dx=mx-w->x; dy=my-w->y;
            if (w->pid && dx>=0 && dx<W+2 && dy>=0 && dy<H+2) {
                focus=i;
                if (!dy) held=i;
                break;
            }
        }
    } else if (e.type==1 && e.code<256) {
        int key=e.code;
        keys[key]=e.value;
        if (!e.value) return 0;
        if (key==59 || key==60) return choose(fd,key-59);
        if (key==58) { caps^=1; return 0; }
        if ((unsigned)key>=sizeof plain-1) return 0;
        int upper=keys[42] || keys[54];
        if (caps && plain[key]>='a' && plain[key]<='z') upper^=1;
        char c=(upper?shift:plain)[key];
        if (!c) return 0;
        if ((keys[29] || keys[97]) && ((c>='A' && c<='Z') || (c>='a' && c<='z'))) c&=31;
        return emit(wins[focus].master,&c,1);
    }
    return 0;
}
static int loop(int fd) {
    wins[0].x=2; wins[0].y=2;
    wins[1].x=24; wins[1].y=6;
    if (start(fd,1) || start(fd,0)) return 1;
    int failed=0;
    while (wins[0].pid || wins[1].pid) {
        compose();
        if (flush_screen(fd)) return 1;
        long n=CTL_FB(fd,XFB_GET,&batch);
        if (n<0 || !xfb_valid_input(&batch)) return report("XFB_GET",n);
        for (unsigned j=0;j<batch.count;j++) if (event(fd,batch.events[j])) return 1;
        struct {long sec; int usec,pad;} tick={0,15000,0};
        unsigned ready=0;
        int high=0;
        for (int i=0;i<NW;i++) if (wins[i].pid) {
            ready|=1u<<wins[i].master;
            if (high<wins[i].master) high=wins[i].master;
        }
        n=D5(select,high+1,&ready,0,0,&tick);
        if (n==-EINTR_D) continue;
        if (n<0) return report("select",n);
        for (int i=0;i<NW;i++) {
            struct window *w=&wins[i];
            if (!w->pid) continue;
            int eof=0;
            if (ready&(1u<<w->master)) {
                unsigned char b[512];
                long count=D3(read,w->master,b,sizeof b);
                if (count==-EINTR_D) continue;
                if (count>0) {
                    for (int j=0;j<count;j++) put(w,b[j]);
                    continue;
                }
                eof=1;
            }
            int status;
            long done=reap(w->pid,&status,!eof);
            if (done<0) return report("wait",done);
            if (!done) continue;
            if (status) failed=1;
            CLOSE(w->master);
            w->pid=0; w->master=-1;
            if (held==i) held=-1;
            if (focus==i) focus=1-i;
        }
    }
    return failed;
}
#ifdef SERIAL
static int fb_serial(void) {
    int fd=D2(sys_dup2,0,3);
#else
int main(void) {
    int fd=D2(open,XFB_PATH,RDWR_NOCTTY);
#endif
    if (fd<3) return report(XFB_PATH,fd);
    struct xfb_box mode={0,0,COLS*8,ROWS*16};
    if (CTL_FB(fd,XFB_SET_MODE,&mode)<0) return report("mode",-1);
    int status=loop(fd);
    CLOSE(fd);
    return status;
}
