/* SPDX-License-Identifier: GPL-2.0-only
 * Test double for devices/fb/fbdev.c. Claude (Anthropic), Astra 1.
 * A regular file stands in for /dev/fb0, FIFOs for /dev/input/event*, and
 * console and grab calls are recorded in $FAKE_DIR/log. Never in production.
 */
#define _GNU_SOURCE
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "fbdev.h"

static char *dir(const char *leaf)
{
    static char path[512];
    snprintf(path,sizeof path,"%s/%s",getenv("FAKE_DIR"),leaf);
    return path;
}
static void note(const char *fmt, const char *a, int b)
{
    FILE *f=fopen(dir("log"),"a");
    if (!f) abort();
    fprintf(f,fmt,a,b);
    fclose(f);
}
int fbdev_open(struct fb_target *t)
{
    FILE *g=fopen(dir("fb.geom"),"r");
    if (!g || fscanf(g,"%u %u %u",&t->width,&t->height,&t->stride)!=3) abort();
    fclose(g);
    t->size=(size_t)t->stride*t->height;
    return open(dir("fb"),O_RDWR|O_CLOEXEC);
}
int fbdev_console(int graphics)
{
    note("console %s%d\n","",graphics);
    if (graphics && !access(dir("console-fail"),F_OK)) { errno=EIO; return -1; }
    return 0;
}
int fbdev_input_list(char names[][INPUT_NAME], unsigned max)
{
    DIR *d=opendir(dir("input"));
    if (!d) return -1;
    unsigned n=0;
    struct dirent *e;
    while (n<max && (e=readdir(d)))
        if (!strncmp(e->d_name,"event",5) && !strchr(e->d_name,'.') && strlen(e->d_name)<INPUT_NAME)
            memcpy(names[n++],e->d_name,strlen(e->d_name)+1);
    closedir(d);
    return (int)n;
}
static char names[256][INPUT_NAME];
int fbdev_input_open(const char *name, struct input_caps *caps)
{
    char leaf[64];
    snprintf(leaf,sizeof leaf,"input/%s.caps",name);
    FILE *c=fopen(dir(leaf),"r");
    if (!c) { errno=ENODEV; return -1; }
    *caps=(struct input_caps){0};
    if (fscanf(c,"%u %d %d %d %d",&caps->kind,&caps->min[0],&caps->max[0],&caps->min[1],&caps->max[1])<1) abort();
    fclose(c);
    snprintf(leaf,sizeof leaf,"input/%s",name);
    int fd=open(dir(leaf),O_RDONLY|O_NONBLOCK|O_CLOEXEC);
    if (fd>=0 && fd<256 && strlen(name)<INPUT_NAME) memcpy(names[fd],name,strlen(name)+1);
    return fd;
}
int fbdev_input_grab(int fd, int on)
{
    note("grab %s %d\n",names[fd],on);
    if (on && !access(dir("grab-fail"),F_OK)) { errno=EBUSY; return -1; }
    return 0;
}
