/* SPDX-License-Identifier: MIT
 * XNULINUX development client. Codex (OpenAI), build host.
 * A line-oriented file viewer for the 52 x 15 Darwin desktop PTY.
 */
#include "darwin.h"
#include <sys/dirent.h>
_Static_assert(__builtin_offsetof(struct dirent,d_name)==21,"dirent64");

enum { SLOTS=8, WIDTH=48, MAXNAME=1024 };
static char names[SLOTS][MAXNAME], path[MAXNAME], line[MAXNAME];
static unsigned char kind[SLOTS];
static char records[4096] __attribute__((aligned(8)));

static void label(const char *s, int width) {
    char b[WIDTH];
    int i=0;
    for (;i<width && s[i];++i) b[i]=s[i]>=32 && s[i]<127?s[i]:'?';
    if (s[i] && i) b[i-1]='~';
    emit(1,b,i);
}

static int command(void) {
    for (;;) {
        long n=D3(read,0,line,sizeof line);
        if (n==-EINTR_D) continue;
        if (n<=0) return 0;
        if (line[n-1]=='\n') {
            line[n-1]=0;
            return 1;
        }
        if (n<(long)sizeof line) return 0;
    }
}

/* Only open regular directory members. Never treat a devfs terminal as text. */
static int entries(int fd, unsigned int skip, int *more) {
    long offset=0;
    int count=0;
    *more=0;
    for (;;) {
        long n=D4(getdirentries64,fd,records,sizeof records,&offset);
        if (n==-EINTR_D) continue;
        if (n<0) { report("readdir",n); return -1; }
        if (!n) return count;
        for (long at=0;at<n;) {
            if ((at%8) || n-at<22) return -1;
            const struct dirent *de=(const struct dirent *)(records+at);
            if (de->d_reclen>n-at || de->d_reclen<22+de->d_namlen ||
                de->d_namlen>=MAXNAME || de->d_name[de->d_namlen]) return -1;
            at+=de->d_reclen;
            if (!de->d_ino || !de->d_namlen ||
                same(de->d_name,".") || same(de->d_name,"..")) continue;
            if (skip) { --skip; continue; }
            if (count==SLOTS) { *more=1; return count; }
            for (int i=0;i<=de->d_namlen;++i) names[count][i]=de->d_name[i];
            kind[count++]=de->d_type;
        }
    }
}

static void title(const char *text) {
    say(1,"\n  "); label(text,46); say(1,"\n");
    say(1,"  ..............................................\n");
}

static int view(const char *name) {
    int fd=D2(open,name,0x104); /* O_NOFOLLOW | O_NONBLOCK */
    if (fd<0) { report("open",fd); return 1; }
    char b[256], row[WIDTH];
    int rows=0, col=0, done=0, keep=1;
    title(name);
    while (!done) {
        long n=D3(read,fd,b,sizeof b);
        if (n==-EINTR_D) continue;
        if (n<0) { report("read",n); break; }
        if (!n) break;
        for (int i=0;i<n;++i) {
            char c=b[i];
            if (!c) { say(1,"  [binary file]\n"); col=0; done=2; break; }
            if (c=='\r') continue;
            if (rows==9) {
                say(1,"  n next  Enter back  q quit > ");
                if (!command() || same(line,"q")) { keep=0; done=1; break; }
                if (!same(line,"n")) { done=1; break; }
                title(name);
                rows=0;
            }
            if (c!='\n') row[col++]=c=='\t'?' ':c>=32 && c<127?c:'?';
            if (c=='\n' || col==WIDTH) {
                say(1,"  "); emit(1,row,col); say(1,"\n");
                ++rows; col=0;
            }
        }
    }
    CLOSE(fd);
    if (!done && col) { say(1,"  "); emit(1,row,col); say(1,"\n"); }
    if (done!=1) {
        say(1,"\n  Enter back  q quit > ");
        keep=command() && !same(line,"q");
    }
    return keep;
}

int main(void) {
    if (D1(chdir,"/")<0) return 1;
    unsigned int start=0;
    for (;;) {
        int fd=D2(open,".",0x100000); /* O_DIRECTORY */
        if (fd<0) return report("directory",fd);
        long e=D3(sys_fcntl,fd,50,path); /* F_GETPATH */
        if (e<0) { CLOSE(fd); return report("path",e); }
        path[MAXNAME-1]=0;
        int more=0;
        int count=entries(fd,start,&more);
        CLOSE(fd);
        if (count<0) return report("directory record",count);
        if (!count && start) { start=0; continue; }
        title(path);
        if (!count) say(1,"  [empty]\n");
        for (int i=0;i<count;++i) {
            say(1,"  "); decimal(1,i+1);
            say(1,kind[i]==DT_DIR?"  [dir]  ":"         ");
            label(names[i],38); say(1,"\n");
        }
        say(1,"  Number or name    .. up    q quit\n");
        if (more || start) say(1,"  n next page       p previous page\n");
        say(1,"files> ");
        if (!command() || same(line,"q")) return 0;
        if (!*line) continue;
        if (same(line,"n") && more) { start+=SLOTS; continue; }
        if (same(line,"p") && start) { start-=SLOTS; continue; }
        if (same(line,"..") || same(line,"/")) {
            if ((e=D1(chdir,line))<0) report("chdir",e);
            else start=0;
            continue;
        }
        const char *choice=line;
        if (*choice=='/' && same(path,"/")) ++choice;
        int index=-1;
        if (*choice>='1' && *choice<='8' && !choice[1]) index=*choice-'1';
        else for (int i=0;i<count;++i)
            if (same(names[i],choice)) { index=i; break; }
        if (index<0 || index>=count) { say(2,"Select a visible entry.\n"); continue; }
        if (kind[index]==DT_DIR) {
            e=D1(chdir,names[index]);
            if (e<0) report("chdir",e);
            else start=0;
        } else if (kind[index]==DT_REG) {
            if (!view(names[index])) return 0;
        } else say(2,"Special file. No preview.\n");
    }
}
