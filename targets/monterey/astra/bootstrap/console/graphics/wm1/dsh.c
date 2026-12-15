/* SPDX-License-Identifier: MIT
 * Development shell for Darwin's standalone signed HFS+ test image.
 * One foreground child at a time. PATH is fixed. No expansion, pipes,
 * redirection or background commands. White space and quoting are explicit.
 */
#include "darwin.h"
static int words(char *line, char **av, int capacity) {
    char *out=line;
    int count=0;
    while (*line) {
        while (*line==' ' || *line=='\t') ++line;
        if (!*line) break;
        if (count == capacity - 1) return -1;
        av[count++]=out;
        int quote=0;
        while (*line) {
            int c=(unsigned char)*line++;
            if (c == quote) { quote=0; continue; }
            if (!quote && (c==' ' || c=='\t')) break;
            if (!quote && (c=='\'' || c=='"')) { quote=c; continue; }
            if (c=='\\' && quote!='\'') {
                if (!*line) return -1;
                c=*line++;
            }
            *out++=c;
        }
        if (quote) return -1;
        *out++=0;
    }
    av[count]=0;
    return count;
}
static int command(char **av) {
    char path[300];
    for (int j=0; j<5; ++j) path[j]="/bin/"[j];
    int i=0, slash=0;
    for (; av[0][i]; ++i) {
        if (av[0][i]=='/') slash=1;
        path[5+i]=av[0][i];
    }
    if (!i) return 1;
    path[5+i]=0;
    const char *file=slash ? av[0] : path;
    long child=spawn_copy();
    if (child < 0) return report("fork",child);
    if (!child) {
        report(file,run(file,av));
        D1(exit,127);
        __builtin_trap();
    }
    int status;
    long r=reap(child,&status,0);
    if (r!=child) return report("wait4",r);
    return (status & 127) ? 128 + (status & 127) : (status >> 8) & 255;
}
int main(void) {
    char line[256], *av[20];
    int status=0;
    say(1,"Darwin test shell. Try ls /bin, cat /motd, id, pwd, cd, echo or exit.\n");
    for (;;) {
        if (say(1,"dsh$ ")) return 1;
        long n;
        do { n=D3(read,0,line,sizeof(line)-1); } while (n==-EINTR_D);
        if (!n) return 0;
        if (n<0) return report("stdin",n);
        if (line[n-1]!='\n') {
            if (n==sizeof(line)-1) {
                do { n=D3(read,0,line,sizeof(line)); } while (n>0 && line[n-1]!='\n');
            }
            say(2,"incomplete line\n");
            continue;
        }
        line[n-1]=0;
        int argc=words(line,av,sizeof av / sizeof av[0]);
        if (argc<0) { say(2,"syntax or argument count\n"); status=2; continue; }
        if (!argc) continue;
        if (same(av[0],"exit")) return 0;
        if (same(av[0],"status")) { decimal(1,status); say(1,"\n"); continue; }
        if (same(av[0],"cd")) {
            const char *path=argc>1?av[1]:"/";
            long r=D1(chdir,path);
            status=r<0 ? report(path,r) : 0;
        } else {
            status=command(av);
        }
    }
}
