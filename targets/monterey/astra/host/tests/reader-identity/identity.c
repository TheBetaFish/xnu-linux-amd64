// SPDX-License-Identifier: GPL-2.0-only
/* The unchanged md0 reader (eight.c) keeps serving the content it verified
 * at open: a replaced name, an in-place change, truncation, a symlink and a
 * wrong pin. Claude (Anthropic), Astra 1 rev3. Synthetic HFS+ volume in
 * private regular files; raw mode uses the same prepare()/copy_read() and
 * unchanged() checks as recovery mode (which additionally pins the 21G83
 * DMG, map and projection digests and cannot run without Apple files). */
#define _GNU_SOURCE
#include "root_hostcall.h"
#include <errno.h>
#include <fcntl.h>
#include <openssl/evp.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#define SIZE (4u << 20)
static int fails;
static void check(const char *what, int ok) { printf("%-66s %s\n", what, ok ? "ok" : "FAIL"); fails += !ok; }

static void volume(unsigned char *v, unsigned seed)
{
    srand(seed);
    for (size_t i = 0; i < SIZE; i++) v[i] = (unsigned char)rand();
    unsigned char *h = v + 1024;
    memcpy(h, "H+\0\4", 4);
    uint32_t attr = __builtin_bswap32(0x100), block = __builtin_bswap32(4096), blocks = __builtin_bswap32(SIZE / 4096);
    memcpy(h + 4, &attr, 4);
    memcpy(h + 40, &block, 4);
    memcpy(h + 44, &blocks, 4);
}
static void hex(const unsigned char *v, size_t n, char out[65])
{
    unsigned char d[32];
    EVP_Digest(v, n, d, NULL, EVP_sha256(), NULL);
    for (int i = 0; i < 32; i++) sprintf(out + 2 * i, "%02x", d[i]);
}
static void put(const char *path, const unsigned char *v)
{
    int fd = open(path, O_WRONLY | O_CREAT | O_TRUNC, 0600);
    if (fd < 0 || write(fd, v, SIZE) != SIZE || close(fd)) { perror(path); exit(2); }
}
/* XNUMD001 op 1 (identity) then op 2 (read n bytes at off). */
static long rd(struct root_medium *m, uint64_t off, uint32_t n, unsigned char *out)
{
    unsigned char req[56] = "XNUMD001", rep[16384], id[32];
    uint32_t op = 1, zero = 0;
    memcpy(req + 8, &op, 4); memcpy(req + 12, &zero, 4); memset(req + 16, 0, 40);
    if (root_request(m, req, 56, rep, sizeof(rep)) != 48) return -1;
    memcpy(id, rep + 16, 32);
    op = 2;
    memcpy(req + 8, &op, 4); memcpy(req + 12, &n, 4); memcpy(req + 16, &off, 8); memcpy(req + 24, id, 32);
    long r = root_request(m, req, 56, rep, sizeof(rep));
    if (r > 0) memcpy(out, rep, (size_t)r);
    return r;
}

int main(int argc, char **argv)
{
    if (argc != 2) return 2;
    char a[4096], b[4096], c[4096], pin[65], pinb[65];
    snprintf(a, sizeof a, "%s/medium", argv[1]);
    snprintf(b, sizeof b, "%s/replacement", argv[1]);
    snprintf(c, sizeof c, "%s/link", argv[1]);
    unsigned char *va = malloc(SIZE), *vb = malloc(SIZE), buf[16384];
    volume(va, 1); volume(vb, 2);
    hex(va, SIZE, pin); hex(vb, SIZE, pinb);
    put(a, va); put(b, vb);

    struct root_medium *m = root_open(a, pin);
    check("verified open of the pinned volume", m != NULL);
    check("read returns the verified bytes", rd(m, 8192, 4096, buf) == 4096 && !memcmp(buf, va + 8192, 4096));
    check("read across a 1 MiB extent boundary", rd(m, (1u << 20) - 100, 200, buf) == 200 &&
                                                !memcmp(buf, va + (1u << 20) - 100, 200));
    check("read past the end refused", rd(m, SIZE - 100, 200, buf) <= 0);
    if (rename(b, a)) { perror("rename"); return 2; }
    /* The old inode's ctime moves when its last name goes (link count), so
     * unchanged() fails closed: the reader stops serving instead of reading
     * anything else. It never returns the new name's content. */
    long r = rd(m, 8192, 4096, buf);
    check("name replaced: never the new content (fails closed)", r <= 0 || (r == 4096 && !memcmp(buf, va + 8192, 4096)));
    check("name replaced: reader refuses further reads", r <= 0);
    root_close(m);

    m = root_open(a, pin);
    check("reopen by name now refuses the other content (pin)", m == NULL && errno == EBADMSG);
    m = root_open(a, pinb);
    check("open with that content's own pin succeeds", m != NULL);
    int fd = open(a, O_WRONLY);
    unsigned char x = 0x55;
    check("in-place change after open", fd >= 0 && pwrite(fd, &x, 1, 3 << 20) == 1);
    check("every later read refused (changed file)", rd(m, 8192, 4096, buf) <= 0 && rd(m, 0, 512, buf) <= 0);
    close(fd);
    root_close(m);

    put(a, va);
    m = root_open(a, pin);
    check("fresh open of the restored volume", m != NULL);
    check("truncate after open", truncate(a, SIZE / 2) == 0);
    check("reads refused after truncation", rd(m, 0, 512, buf) <= 0 && rd(m, SIZE - 4096, 4096, buf) <= 0);
    root_close(m);

    put(a, va);
    unlink(c);
    check("symlink to the medium", symlink(a, c) == 0);
    check("symlinked path refused (O_NOFOLLOW)", root_open(c, pin) == NULL && errno == ELOOP);
    check("wrong pin refused", root_open(a, pinb) == NULL && errno == EBADMSG);
    printf("%s: %d failure(s)\n", fails ? "FAIL" : "PASS", fails);
    return fails != 0;
}
