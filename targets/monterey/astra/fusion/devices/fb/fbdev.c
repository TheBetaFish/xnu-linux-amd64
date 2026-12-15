/* SPDX-License-Identifier: GPL-2.0-only
 * XNULINUX Astra, Claude (Anthropic). Production Linux boundary for host-fb.c.
 * Only the firmware framebuffer the Linux kernel already owns (efifb or
 * simpledrm fbdev emulation) is used. No mode set, no DRM master, no PCI.
 */
#define _GNU_SOURCE
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/stat.h>
#include <unistd.h>
#include <linux/fb.h>
#include <linux/input.h>
#include <linux/kd.h>
#include "fbdev.h"

#define FB_PATH "/dev/fb0"
#define TTY_PATH "/dev/tty0"
#define INPUT_DIR "/dev/input"

static int open_char(const char *path, int flags)
{
    struct stat st;
    int fd=open(path,flags|O_CLOEXEC|O_NOFOLLOW|O_NOCTTY);
    if (fd<0) return -1;
    if (fstat(fd,&st) || !S_ISCHR(st.st_mode)) {
        close(fd);
        errno=ENODEV;
        return -1;
    }
    return fd;
}

int fbdev_open(struct fb_target *t)
{
    struct fb_var_screeninfo v;
    struct fb_fix_screeninfo f;
    int fd=open_char(FB_PATH,O_RDWR);
    if (fd<0) return -1;
    if (ioctl(fd,FBIOGET_VSCREENINFO,&v) || ioctl(fd,FBIOGET_FSCREENINFO,&f)) goto fail;
    if (f.type!=FB_TYPE_PACKED_PIXELS || f.visual!=FB_VISUAL_TRUECOLOR ||
        v.bits_per_pixel!=32 || v.red.offset!=16 || v.red.length!=8 ||
        v.green.offset!=8 || v.green.length!=8 || v.blue.offset!=0 || v.blue.length!=8 ||
        v.xres<2 || v.yres<2 || f.line_length<v.xres*4u ||
        (size_t)f.line_length*v.yres>f.smem_len) {
        errno=EMEDIUMTYPE;
        goto fail;
    }
    t->width=v.xres;
    t->height=v.yres;
    t->stride=f.line_length;
    t->size=(size_t)f.line_length*v.yres;
    return fd;
fail:
    close(fd);
    return -1;
}

int fbdev_console(int graphics)
{
    int fd=open_char(TTY_PATH,O_RDWR);
    if (fd<0) return -1;
    int rc=ioctl(fd,KDSETMODE,graphics?KD_GRAPHICS:KD_TEXT);
    int saved=errno;
    close(fd);
    errno=saved;
    return rc;
}

int fbdev_input_list(char names[][INPUT_NAME], unsigned max)
{
    DIR *dir=opendir(INPUT_DIR);
    if (!dir) return -1;
    unsigned n=0;
    struct dirent *e;
    while (n<max && (e=readdir(dir))) {
        if (strncmp(e->d_name,"event",5) || !e->d_name[5] ||
            e->d_name[5+strspn(e->d_name+5,"0123456789")] ||
            strlen(e->d_name)>=INPUT_NAME) continue;
        memcpy(names[n++],e->d_name,strlen(e->d_name)+1);
    }
    closedir(dir);
    return (int)n;
}

#define BIT(a,b) (((a)[(b)/(8*sizeof(long))]>>((b)%(8*sizeof(long))))&1ul)
int fbdev_input_open(const char *name, struct input_caps *caps)
{
    char path[sizeof INPUT_DIR+INPUT_NAME+1];
    unsigned long ev[1]={0}, key[KEY_MAX/(8*sizeof(long))+1]={0};
    unsigned long rel[REL_MAX/(8*sizeof(long))+1]={0}, abs[ABS_MAX/(8*sizeof(long))+1]={0};
    snprintf(path,sizeof path,INPUT_DIR "/%s",name);
    int fd=open_char(path,O_RDONLY|O_NONBLOCK);
    if (fd<0) return -1;
    *caps=(struct input_caps){0};
    if (ioctl(fd,EVIOCGBIT(0,sizeof ev),ev)<0) goto fail;
    if (BIT(ev,EV_KEY) && ioctl(fd,EVIOCGBIT(EV_KEY,sizeof key),key)<0) goto fail;
    if (BIT(ev,EV_REL) && ioctl(fd,EVIOCGBIT(EV_REL,sizeof rel),rel)<0) goto fail;
    if (BIT(ev,EV_ABS) && ioctl(fd,EVIOCGBIT(EV_ABS,sizeof abs),abs)<0) goto fail;
    if (BIT(key,KEY_A) && BIT(key,KEY_Z) && BIT(key,KEY_ENTER)) caps->kind|=INPUT_KEYBOARD;
    if (BIT(key,BTN_LEFT) && BIT(rel,REL_X) && BIT(rel,REL_Y)) caps->kind|=INPUT_POINTER;
    if (BIT(key,BTN_LEFT) && BIT(abs,ABS_X) && BIT(abs,ABS_Y)) {
        struct input_absinfo x, y;
        if (!ioctl(fd,EVIOCGABS(ABS_X),&x) && !ioctl(fd,EVIOCGABS(ABS_Y),&y) &&
            x.maximum>x.minimum && y.maximum>y.minimum) {
            /* A touchpad reports finger position; it moves the pointer relatively. */
            caps->kind|=BIT(key,BTN_TOOL_FINGER)?INPUT_TOUCHPAD:INPUT_ABSOLUTE;
            caps->min[0]=x.minimum; caps->max[0]=x.maximum;
            caps->min[1]=y.minimum; caps->max[1]=y.maximum;
        }
    }
    if (caps->kind) return fd;
    errno=ENODEV;
fail:
    close(fd);
    return -1;
}

int fbdev_input_grab(int fd, int on)
{
    return ioctl(fd,EVIOCGRAB,on?1:0);
}
