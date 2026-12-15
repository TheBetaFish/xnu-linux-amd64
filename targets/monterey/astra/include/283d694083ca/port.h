#ifndef XNUL_NETBSD_DRBG_PORT_H
#define XNUL_NETBSD_DRBG_PORT_H
#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>
#include <limits.h>
#include <string.h>
#include "bearssl_hash.h"
#ifdef MIN
#undef MIN
#endif
#define MIN(a,b) ((a)<(b)?(a):(b))
#define CTASSERT(e) _Static_assert(e,#e)
#ifdef XNUL_GUEST
#include <corecrypto/cc.h>
#include <kern/debug.h>
#define ASSERT(e) do { if (!(e)) panic("NetBSD DRBG invariant: %s",#e); } while (0)
#define explicit_memset(p,v,n) do { CTASSERT((v)==0); cc_clear((n),(p)); } while (0)
#else
#include <assert.h>
#include <stdio.h>
#define ASSERT(e) assert(e)
static inline void explicit_memset(void *p,int v,size_t n)
{
    volatile unsigned char *q=p;
    while(n--) *q++=(unsigned char)v;
}
#endif
typedef br_sha256_context SHA256_CTX;
#define SHA256_DIGEST_LENGTH 32
#define SHA256_Init(c) br_sha256_init(c)
#define SHA256_Update(c,p,n) br_sha256_update(c,p,n)
#define SHA256_Final(p,c) br_sha256_out(c,p)
static inline void be32enc(void *p,uint32_t v)
{
    unsigned char *b=p;
    b[0]=(unsigned char)(v>>24);
    b[1]=(unsigned char)(v>>16);
    b[2]=(unsigned char)(v>>8);
    b[3]=(unsigned char)v;
}
#endif
