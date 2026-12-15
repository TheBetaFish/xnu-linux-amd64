// SPDX-License-Identifier: GPL-2.0-only
/*
 * XNULINUX 2026-12-12, Linux userspace. HFS+ with optional RAM overlay on AFK ABI 9
 * call 830. No foreign pointers, guest paths, writable inputs or ioctls.
 * AFK-surf/xnulinux 583b9a1e, fki-ko/fki_hostcall.c and gpu/xnu-drm/
 * xnudrmd.c supply the outer u64 sequence protocol. Only one reader.
 */
#define _GNU_SOURCE
#include "root_hostcall.h"
#include <endian.h>
#include <errno.h>
#include <fcntl.h>
#include <openssl/evp.h>
#include <openssl/rand.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#include <zlib.h>

#if __BYTE_ORDER != __LITTLE_ENDIAN
#error x86_64 little-endian wire format required
#endif
#define ROOM (16384u - 64u)
#define REQUEST 56u
#define CHUNK (1u << 20)
#define ZLIB_RUN 0x80000005u
#define MAP_BYTES (8 + 2210 * 12)
#define DMG_BYTES 653691436u
#define HFS_BYTES UINT64_C(2874204160)
#define DMG_SHA "79314d33b881c896c1afbcff929ff798b33489c6c4362dc1b20aaed1b6831119"
#define MAP_SHA "8e39259835c3101b786f5360e4279b566e06666ad8f7494ade89db65ac863654"
#define HFS_SHA "2e797aad0dc9f0d75092aa6da5c9678fabc2fce9e620f59f26004401c7f4a970"

struct extent {
    uint64_t logical, source;
    uint32_t kind, length, packed;
    unsigned char digest[32];
};
struct cache {
    /* Local to one pinned open and its sole reader. The overlay is never cached here. */
    const struct extent *current, *recent[7];
    unsigned char *data, *slots[7], *secondary, base[CHUNK], input[CHUNK];
};
struct root_medium {
    struct overlay *cow;
    int fd;
    struct stat opened;
    uint64_t size;
    unsigned char digest[32];
    struct extent *runs;
    size_t count;
    struct cache *cache;
};

static uint32_t word(const unsigned char *p)
{
    uint32_t u;
    memcpy(&u, p, 4);
    return u;
}

static int exact_read(int fd, uint64_t off, unsigned char *buf, size_t n)
{
    while (n) {
        ssize_t got = pread(fd, buf, n, (off_t)off);
        if (got < 0 && errno == EINTR) continue;
        if (got <= 0) return 0;
        n -= (size_t)got;
        off += (size_t)got;
        buf += got;
    }
    return 1;
}

static int unchanged(const struct root_medium *m)
{
    struct stat s;
    const struct stat *o = &m->opened;
    return !fstat(m->fd, &s) && s.st_size == o->st_size &&
        s.st_ctim.tv_sec == o->st_ctim.tv_sec && s.st_ctim.tv_nsec == o->st_ctim.tv_nsec &&
        s.st_mtim.tv_sec == o->st_mtim.tv_sec && s.st_mtim.tv_nsec == o->st_mtim.tv_nsec;
}

static int matches(const unsigned char *digest, const char *hex)
{
    const char *alphabet = "0123456789abcdef";
    if (!hex || strlen(hex) != 64) return 0;
    for (unsigned i = 0; i < 32; i++)
        if (alphabet[digest[i] >> 4] != hex[2*i] ||
            alphabet[digest[i] & 15] != hex[2*i+1]) return 0;
    return 1;
}

static int digest_of(const unsigned char *buf, size_t n, unsigned char out[32])
{
    return EVP_Digest(buf, n, out, NULL, EVP_sha256(), NULL) == 1;
}

static int approved_container(const struct root_medium *m)
{
    if (m->opened.st_size != DMG_BYTES) return 0;
    unsigned char hash[32];
    EVP_MD_CTX *ctx = EVP_MD_CTX_new();
    int ok = ctx && EVP_DigestInit_ex(ctx, EVP_sha256(), NULL);
    for (size_t p = 0; ok && p < DMG_BYTES; p += CHUNK) {
        size_t n = DMG_BYTES - p < CHUNK ? DMG_BYTES - p : CHUNK;
        ok = exact_read(m->fd, p, m->cache->input, n) &&
             EVP_DigestUpdate(ctx, m->cache->input, n);
    }
    ok = ok && EVP_DigestFinal_ex(ctx, hash, NULL) && matches(hash, DMG_SHA);
    EVP_MD_CTX_free(ctx);
    return ok;
}

/* Project only the independently pinned 21G83 HFS+ partition. The map is
 * derived from the signed input by recovery_map.py. Zero runs can span
 * more than 1 MiB and are split before entering the common read path. */
static int geometry(struct root_medium *m, const char *map)
{
    unsigned char raw[MAP_BYTES], hash[32];
    size_t lines = 0;
    if (map) {
        struct stat st;
        int fd = open(map, O_RDONLY | O_CLOEXEC | O_NOFOLLOW | O_NONBLOCK);
        if (fd < 0) return 0;
        int ok = !fstat(fd, &st) && S_ISREG(st.st_mode) && st.st_size == MAP_BYTES &&
                 exact_read(fd, 0, raw, MAP_BYTES) && digest_of(raw, MAP_BYTES, hash) &&
                 matches(hash, MAP_SHA) && !memcmp(raw, "XNUMAP01", 8);
        close(fd);
        if (!ok || !approved_container(m)) return 0;
        lines = (MAP_BYTES - 8) / 12;
    }
    m->size = map ? HFS_BYTES : (uint64_t)m->opened.st_size;
    if (m->size < 4096 || m->size % 4096 || (m->size >> 12) > UINT32_MAX) return 0;
    size_t pieces = (m->size + CHUNK - 1) / CHUNK;
    m->runs = calloc(pieces + lines, sizeof(*m->runs));
    if (!m->runs) return 0;
    uint64_t source = map ? 208369 : 0, logical = 0;
    for (size_t i = 0; i < (map ? lines : pieces); ++i) {
        uint32_t kind = 1, bytes = (m->size-logical < CHUNK) ? m->size-logical : CHUNK;
        uint32_t packed = bytes;
        if (map) {
            const unsigned char *p = raw + 8 + 12*i;
            kind = word(p);
            bytes = word(p + 4);
            packed = word(p + 8);
        }
        if (!bytes || bytes > m->size-logical || packed > CHUNK ||
            source + packed > (uint64_t)m->opened.st_size) return 0;
        switch (kind) {
        case 1: if (packed != bytes) return 0; break;
        case 2: if (packed) return 0; break;
        case ZLIB_RUN: if (bytes > CHUNK || !packed) return 0; break;
        default: return 0;
        }
        while (bytes) {
            uint32_t part = bytes > CHUNK ? CHUNK : bytes;
            if (m->count == pieces + lines) return 0;
            m->runs[m->count++] = (struct extent){
                .logical = logical, .source = source, .kind = kind, .length = part, .packed = packed
            };
            logical += part;
            source += packed;
            bytes -= part;
        }
    }
    return logical == m->size && source == (map ? 653535626 : m->size);
}

static int load(const struct root_medium *m, const struct extent *e)
{
    struct cache *c = m->cache;
    c->current = NULL;
    if (e->kind == 2) memset(c->data, 0, e->length);
    else if (e->kind == 1) return exact_read(m->fd, e->source, c->data, e->length);
    else {
        uLongf n = e->length;
        uLong packed = e->packed;
        return exact_read(m->fd, e->source, c->input, e->packed) &&
               uncompress2(c->data, &n, c->input, &packed) == Z_OK &&
               n == e->length && packed == e->packed;
    }
    return 1;
}

/* Match the file-backed checks in the selected resident hfs_vfsops.c.
 * Keep the filesystem's own publication and mount checks unchanged. */
static int header(const unsigned char *data, uint64_t size)
{
    const unsigned char *p = data + 1024;
    uint32_t attributes = be32toh(word(p+4)), block = be32toh(word(p+40));
    return !memcmp(p, "H+\0\4", 4) && (attributes & 0x100u) &&
           !(attributes & 0x40006800u) && block >= 512 && !(block & (block-1)) &&
           (uint64_t)block * be32toh(word(p+44)) == size;
}

/* Pages are local to one explicitly opted-in instance. The single reader
 * serializes requests. No write or writable mapping of the base is used. */
#define PAGE_BYTES 4096u
#define BUCKETS 4096u
#define MAX_DIRTY 16384u
#define WRITE_BYTES (ROOM - REQUEST - 8u)
#define SPAN (1u + (WRITE_BYTES + PAGE_BYTES - 2u) / PAGE_BYTES)
struct dirty {
    uint64_t index;
    struct dirty *next;
    unsigned char bytes[PAGE_BYTES];
};
struct overlay {
    unsigned char id[32];
    size_t count;
    struct dirty *buckets[BUCKETS];
};
struct transaction {
    struct overlay *cow;
    size_t n;
    struct dirty *page[SPAN];
};
static void release_page(struct dirty *d)
{
    explicit_bzero(d, sizeof(*d));
    free(d);
}
static void destroy_overlay(struct overlay *cow)
{
    if (!cow) return;
    for (unsigned i = 0; i < BUCKETS; i++) {
        struct dirty *d = cow->buckets[i];
        while (d) {
            struct dirty *next = d->next;
            release_page(d);
            d = next;
        }
    }
    free(cow);
}

void root_close(struct root_medium *m)
{
    if (!m) return;
    if (m->fd >= 0) close(m->fd);
    destroy_overlay(m->cow);
    if (m->cache) free(m->cache->secondary);
    free(m->cache);
    free(m->runs);
    free(m);
}

static struct root_medium *prepare(const char *path, const char *pin, const char *map)
{
    if (!path || !pin || strlen(pin) != 64) { errno = EINVAL; return NULL; }
    struct root_medium *m = calloc(1, sizeof(*m));
    if (!m) return NULL;
    m->fd = open(path, O_RDONLY | O_CLOEXEC | O_NOFOLLOW | O_NONBLOCK);
    if (m->fd < 0) { free(m); return NULL; }
    m->cache = malloc(sizeof(*m->cache));
    if (m->cache) {
        memset(m->cache->recent, 0, sizeof(m->cache->recent));
        m->cache->data = m->cache->base;
        m->cache->secondary = map ? malloc(7u * CHUNK) : NULL;
        if (m->cache->secondary)
            for (size_t i=0; i<7; ++i)
                m->cache->slots[i] = m->cache->secondary + i * CHUNK;
    }
    EVP_MD_CTX *ctx = EVP_MD_CTX_new();
    int ok = m->cache && ctx && !fstat(m->fd, &m->opened) && S_ISREG(m->opened.st_mode) &&
             geometry(m, map) && EVP_DigestInit_ex(ctx, EVP_sha256(), NULL);
    for (size_t i = 0; ok && i < m->count; i++) {
        struct extent *e = m->runs + i;
        ok = load(m, e) && (i || (e->length >= 2048 && header(m->cache->data, m->size))) &&
             digest_of(m->cache->data, e->length, e->digest) &&
             EVP_DigestUpdate(ctx, m->cache->data, e->length);
    }
    ok = ok && EVP_DigestFinal_ex(ctx, m->digest, NULL) && matches(m->digest, pin) && unchanged(m);
    EVP_MD_CTX_free(ctx);
    if (!ok) { root_close(m); errno = EBADMSG; return NULL; }
    return m;
}

struct root_medium *root_open(const char *path, const char *sha256hex)
{
    return prepare(path, sha256hex, NULL);
}

struct root_medium *root_open_recovery(const char *dmg, const char *map)
{
    if (!map) { errno = EINVAL; return NULL; }
    return prepare(dmg, HFS_SHA, map);
}

static int copy_read(const struct root_medium *m, uint64_t off, unsigned char *out, size_t n)
{
    /* Digest each refill before releasing bytes. A replacement path can
     * never retarget the fd and a changed run never enters the cache. */
    size_t lo = 0, hi = m->count;
    while (lo + 1 < hi) {
        size_t mid = lo + (hi-lo)/2;
        if (m->runs[mid].logical <= off) lo = mid;
        else hi = mid;
    }
    struct cache *c = m->cache;
    while (n) {
        const struct extent *e = &m->runs[lo++];
        size_t within = off - e->logical, part = e->length - within;
        /* Catalog/data alternation otherwise reinflates the same compressed
         * extent on almost every lookup. Swap pointers only. Keep validating
         * every refill. No second allocation is required for correctness. */
        if (c->secondary && c->current != e) {
            size_t k=0;
            while (k<6 && c->recent[k]!=e) ++k;
            unsigned char *next=c->slots[k];
            const struct extent *found=c->recent[k];
            for (; k; --k) {
                c->recent[k]=c->recent[k-1];
                c->slots[k]=c->slots[k-1];
            }
            c->slots[0]=c->data;
            c->recent[0]=c->current;
            c->data=next;
            c->current=found;
        }
        if (c->current != e) {
            unsigned char hash[32];
            if (!load(m, e) || !digest_of(c->data, e->length, hash) ||
                memcmp(e->digest, hash, 32)) return 0;
            c->current = e;
        }
        if (part > n) part = n;
        memcpy(out, c->data + within, part);
        off += part;
        out += part;
        n -= part;
    }
    return unchanged(m);
}

/* The base digest stays private to this instance. A fresh session ID
 * binds frames to this base and this otherwise empty overlay. Possession
 * of the ID is not authorization. Only the owner selects the COW API. */
static struct root_medium *enable_overlay(struct root_medium *m)
{
    if (!m) return NULL;
    unsigned char seed[64];
    memcpy(seed, m->digest, 32);
    m->cow = calloc(1, sizeof(*m->cow));
    if (!m->cow || RAND_bytes(seed+32, 32) != 1 ||
        !digest_of(seed, sizeof(seed), m->cow->id) ||
        !memcmp(m->cow->id, m->digest, 32)) {
        root_close(m);
        errno = EIO;
        return NULL;
    }
    return m;
}

struct root_medium *root_open_cow(const char *path, const char *sha256hex)
{
    return enable_overlay(root_open(path, sha256hex));
}

struct root_medium *root_open_recovery_cow(const char *dmg, const char *map)
{
    return enable_overlay(root_open_recovery(dmg, map));
}

static struct dirty **find_page(struct overlay *cow, uint64_t index)
{
    struct dirty **link = &cow->buckets[index % BUCKETS];
    while (*link && (*link)->index != index) link = &(*link)->next;
    return link;
}

static int read_view(const struct root_medium *m, uint64_t off, unsigned char *out, size_t n)
{
    if (!m->cow) return copy_read(m, off, out, n);
    while (n) {
        size_t pos = off % PAGE_BYTES, part = PAGE_BYTES - pos;
        if (part > n) part = n;
        struct dirty *d = *find_page(m->cow, off / PAGE_BYTES);
        if (d) memcpy(out, d->bytes + pos, part);
        else if (!copy_read(m, off, out, part)) return 0;
        off += part;
        out += part;
        n -= part;
    }
    return unchanged(m);
}

/* Reserve and populate all pages before replying to any write, including
 * overwrites. Allocation, media checks and a stale transport can fail
 * without changing one byte of the visible overlay. */
static int stage(const struct root_medium *m, uint64_t off, const unsigned char *data,
                 size_t n, struct transaction *tx)
{
    tx->cow = m->cow;
    size_t fresh = 0;
    while (n) {
        uint64_t index = off / PAGE_BYTES;
        size_t pos = off % PAGE_BYTES, part = PAGE_BYTES - pos;
        if (part > n) part = n;
        struct dirty *old = *find_page(m->cow, index);
        if (!old && m->cow->count + ++fresh > MAX_DIRTY) return 0;
        if (tx->n == SPAN) return 0;
        struct dirty *d = malloc(sizeof(*d));
        if (!d) return 0;
        tx->page[tx->n++] = d;
        d->index = index;
        if (old) memcpy(d->bytes, old->bytes, PAGE_BYTES);
        else if (!copy_read(m, index * PAGE_BYTES, d->bytes, PAGE_BYTES)) return 0;
        memcpy(d->bytes + pos, data, part);
        off += part;
        data += part;
        n -= part;
    }
    return unchanged(m);
}

static void finish(struct transaction *tx, int success)
{
    while (tx->n) {
        struct dirty *d = tx->page[--tx->n];
        if (!success) {
            release_page(d);
            continue;
        }
        struct dirty **link = find_page(tx->cow, d->index);
        struct dirty *old = *link;
        d->next = old ? old->next : NULL;
        *link = d;
        if (old) release_page(old);
        else tx->cow->count++;
    }
}

static long process(const struct root_medium *m, const void *req, size_t len,
                    void *reply, size_t cap, struct transaction *tx)
{
    const unsigned char *in = req;
    unsigned char *out = reply;
    if (!m || !req || !reply || len < REQUEST || len > ROOM ||
        memcmp(in, "XNUMD001", 8) || !unchanged(m)) return 0;
    uint32_t op = word(in+8), n = word(in+12);
    uint64_t off;
    memcpy(&off, in+16, 8);
    const unsigned char *id = m->cow ? m->cow->id : m->digest;
    if (op == (m->cow ? 3u : 1u)) {
        static const unsigned char empty[32] = {0};
        if (len != REQUEST || cap < 48 || off || n || memcmp(in+24, empty, 32)) return 0;
        memcpy(out, "XNUMD001", 8);
        memcpy(out+8, &m->size, 8);
        memcpy(out+16, id, 32);
        return 48;
    }
    if (!n || off > m->size || n > m->size - off || memcmp(in+24, id, 32)) return 0;
    if (op == 2 && len == REQUEST && n <= ROOM - REQUEST && n <= cap)
        return read_view(m, off, out, n) ? (long)n : 0;
    if (op == 4 && m->cow && cap >= 8 && n <= WRITE_BYTES && len == REQUEST + n &&
        stage(m, off, in+REQUEST, n, tx)) {
        uint64_t count = n;
        memcpy(out, &count, sizeof(count));
        return sizeof(count);
    }
    return 0;
}

long root_request(const struct root_medium *m, const void *req, size_t len,
                  void *reply, size_t cap)
{
    struct transaction tx = {0};
    long result = process(m, req, len, reply, cap, &tx);
    finish(&tx, result > 0);
    return result;
}

int root_exchange_complete(int fd, const struct root_medium *m, root_fallback_fn fallback,
                           void *priv, root_complete_fn complete)
{
    unsigned char in[8 + ROOM], out[8 + ROOM] = {0};
    ssize_t n = read(fd, in, sizeof(in));
    if (n < 0) {
        if (errno == ESTALE) return 1;
        return (errno == ESHUTDOWN || errno == EINTR) ? 0 : -1;
    }
    if (!n) return 0;
    uint64_t seq = 0;
    if (n >= 8) memcpy(&seq, in, 8);
    if (!seq) { errno = EPROTO; return -1; }
    size_t len = (size_t)n-8, cap = ROOM-len;
    struct transaction tx = {0};
    long result = 0;
    root_complete_fn done = NULL;
    if (len >= 8 && !memcmp(in+8, "XNUMD001", 8))
        result = process(m, in+8, len, out+8, cap, &tx);
    else if (fallback) {
        done = complete;
        result = fallback(priv, in+8, len, out+8, cap);
    }
    /* hc_write treats a sequence-only reply as a successful transport
     * of zero bytes. The md0 consumer rejects every short response. */
    size_t send = 8 + (result > 0 && (size_t)result <= cap ? (size_t)result : 0);
    memcpy(out, in, 8);
    ssize_t w = write(fd, out, send);
    int saved = errno;
    finish(&tx, result == 8 && send == 16 && w == 16);
    if (done) done(priv, send > 8 && w == (ssize_t)send);
    errno = saved;
    if (w < 0) {
        if (errno == ESTALE) return 1;
        return errno == ESHUTDOWN ? 0 : -1;
    }
    if ((size_t)w != send) { errno = EIO; return -1; }
    return 1;
}

int root_exchange(int fd, const struct root_medium *m, root_fallback_fn fallback, void *priv)
{
    return root_exchange_complete(fd, m, fallback, priv, NULL);
}

int root_serve(int fd, const struct root_medium *m, root_fallback_fn fn, void *priv)
{
    int rc;
    while ((rc = root_exchange(fd, m, fn, priv)) > 0) {}
    return rc;
}
