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
