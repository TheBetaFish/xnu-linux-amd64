/* Diagnostic native corecrypto digest descriptor adapters, Mbed TLS primitives. */
#include <corecrypto/ccdigest.h>
#include <corecrypto/cchmac.h>
#include <corecrypto/ccsha2.h>
#include <kern/debug.h>
#include <string.h>
#include "mbedtls/md5.h"
#include "mbedtls/sha1.h"
#include "mbedtls/sha512.h"
#include "vectors.h"

static const uint32_t md5_iv[]={0x67452301,0xefcdab89,0x98badcfe,0x10325476};
static const uint32_t sha1_iv[]={0x67452301,0xefcdab89,0x98badcfe,0x10325476,0xc3d2e1f0};
static const uint64_t sha384_iv[]={0xcbbb9d5dc1059ed8ULL,0x629a292a367cd507ULL,0x9159015a3070dd17ULL,0x152fecd8f70e5939ULL,0x67332667ffc00b31ULL,0x8eb44a8768581511ULL,0xdb0c2e0d64f98fa7ULL,0x47b5481dbefa4fa4ULL};
static const uint64_t sha512_iv[]={0x6a09e667f3bcc908ULL,0xbb67ae8584caa73bULL,0x3c6ef372fe94f82bULL,0xa54ff53a5f1d36f1ULL,0x510e527fade682d1ULL,0x9b05688c2b3e6c1fULL,0x1f83d9abfb41bd6bULL,0x5be0cd19137e2179ULL};

#define COMPRESS(name,block) \
static void name##_compress(ccdigest_state_t state,size_t n,const void *input) { \
 mbedtls_##name##_context c;mbedtls_##name##_init(&c); \
 memcpy(c.MBEDTLS_PRIVATE(state),state,sizeof(c.MBEDTLS_PRIVATE(state))); \
 const unsigned char *p=input; \
 while(n--) {if(mbedtls_internal_##name##_process(&c,p))panic("digest compression failed");p+=block;} \
 memcpy(state,c.MBEDTLS_PRIVATE(state),sizeof(c.MBEDTLS_PRIVATE(state)));mbedtls_##name##_free(&c); \
}
COMPRESS(md5,64)
COMPRESS(sha1,64)
COMPRESS(sha512,128)

/* Translate a snapshot of the original XNU streaming layout; never replace
 * ccdigest_ctx with the incompatible Mbed TLS layout. Finish handles padding.
 * XNU ABI stores a 64-bit bit count; reject corrupted state and overflow at final.
 */
static uint64_t total_bytes(const struct ccdigest_info *di,ccdigest_ctx_t ctx) {
 uint64_t bits=ccdigest_nbits(di,ctx);size_t used=ccdigest_num(di,ctx);
 if ((bits&7)||used>=di->block_size||((bits/8)%di->block_size)||bits>UINT64_MAX-used*8)
  panic("digest context invalid");
 return bits/8+used;
}
#define FINAL32(name) \
static void name##_final(const struct ccdigest_info *di,ccdigest_ctx_t ctx,unsigned char *out) { \
 mbedtls_##name##_context c;mbedtls_##name##_init(&c);uint64_t n=total_bytes(di,ctx); \
 c.MBEDTLS_PRIVATE(total)[0]=(uint32_t)n;c.MBEDTLS_PRIVATE(total)[1]=(uint32_t)(n>>32); \
 memcpy(c.MBEDTLS_PRIVATE(state),ccdigest_state(di,ctx),di->state_size); \
 memcpy(c.MBEDTLS_PRIVATE(buffer),ccdigest_data(di,ctx),ccdigest_num(di,ctx)); \
 if(mbedtls_##name##_finish(&c,out))panic("digest final failed");mbedtls_##name##_free(&c); \
}
FINAL32(md5)
FINAL32(sha1)
static void sha512_final(const struct ccdigest_info *di,ccdigest_ctx_t ctx,unsigned char *out) {
 mbedtls_sha512_context c;mbedtls_sha512_init(&c);
 c.MBEDTLS_PRIVATE(total)[0]=total_bytes(di,ctx);
 c.MBEDTLS_PRIVATE(is384)=di->output_size==48;
 memcpy(c.MBEDTLS_PRIVATE(state),ccdigest_state(di,ctx),di->state_size);
 memcpy(c.MBEDTLS_PRIVATE(buffer),ccdigest_data(di,ctx),ccdigest_num(di,ctx));
 if(mbedtls_sha512_finish(&c,out))panic("sha512 final failed");
 mbedtls_sha512_free(&c);
}
const struct ccdigest_info xnul_md5_di={16,16,64,10,CC_DIGEST_OID_MD5,md5_iv,md5_compress,md5_final};
const struct ccdigest_info xnul_sha1_di={20,20,64,7,CC_DIGEST_OID_SHA1,sha1_iv,sha1_compress,sha1_final};
const struct ccdigest_info xnul_sha384_di={48,64,128,11,CC_DIGEST_OID_SHA384,sha384_iv,sha512_compress,sha512_final};
const struct ccdigest_info xnul_sha512_di={64,64,128,11,CC_DIGEST_OID_SHA512,sha512_iv,sha512_compress,sha512_final};

void xnul_ccdigest_final(const struct ccdigest_info *di,ccdigest_ctx_t ctx,void *out){ccdigest_final(di,ctx,out);}
void xnul_ccdigest(const struct ccdigest_info *di,size_t len,const void *data,void *out){
 ccdigest_di_decl(di,ctx);ccdigest_init(di,ctx);ccdigest_update(di,ctx,len,data);ccdigest_final(di,ctx,out);ccdigest_di_clear(di,ctx);
}

#define CHECK(x) do { if (!(x)) return -__LINE__; } while(0)
__attribute__((noinline)) int xnul_digest_abi_kat(void) {
 const struct ccdigest_info *di[]={&xnul_md5_di,&xnul_sha1_di,&ccsha256_ltc_di,&xnul_sha384_di,&xnul_sha512_di};
 const unsigned char (*digests[])[64]={md5_digests,sha1_digests,sha256_digests,sha384_digests,sha512_digests};
 const unsigned char (*macs[])[64]={md5_macs,sha1_macs,sha256_macs,sha384_macs,sha512_macs};
 const size_t kl[]={0,16,160};
 unsigned char out[64];int count=0;
 for(unsigned a=0;a<5;a++){
  const struct ccdigest_info *d=di[a];
  for(unsigned i=0;i<sizeof(lens)/sizeof(lens[0]);i++){
   size_t n=lens[i];
   xnul_ccdigest(d,n,msg,out);CHECK(!memcmp(out,digests[a][i],d->output_size));count++;
   ccdigest_di_decl(d,c);ccdigest_init(d,c);
   for(size_t j=0;j<n;j++){ccdigest_update(d,c,1,msg+j);}
   ccdigest_final(d,c,out);CHECK(!memcmp(out,digests[a][i],d->output_size));count++;
   ccdigest_final(d,c,out);CHECK(!memcmp(out,digests[a][i],d->output_size));count++;
   ccdigest_di_clear(d,c);
  }
  for(unsigned i=0;i<3;i++){
   cchmac(d,kl[i],key,sizeof(msg),msg,out);CHECK(!memcmp(out,macs[a][i],d->output_size));count++;
   cchmac_di_decl(d,h);cchmac_init(d,h,kl[i],key);
   cchmac_update(d,h,17,msg);cchmac_update(d,h,sizeof(msg)-17,msg+17);cchmac_final(d,h,out);
   CHECK(!memcmp(out,macs[a][i],d->output_size));count++;cchmac_di_clear(d,h);
  }
 }
 return count;
}
