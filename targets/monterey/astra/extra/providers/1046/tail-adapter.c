/* Diagnostic adapters for the final six crypto_functions slots. */
#include <libkern/crypto/register_crypto.h>
#include <corecrypto/cc_error.h>
#include <corecrypto/ccmode.h>
#include <libkern/crypto/rsa.h>
#include <sys/random.h>
#include "inner.h"
#include "mbedtls/chachapoly.h"

static int span(const void *p,size_t n){return !n||(p&&n<=UINTPTR_MAX-(uintptr_t)p);}
static int buffers(const void *a,void *b,size_t n){
 return span(a,n)&&span(b,n)&&(!n||a==b||(uintptr_t)a+n<=(uintptr_t)b||(uintptr_t)b+n<=(uintptr_t)a);
}
static size_t cts(const struct ccmode_cbc *m,cccbc_ctx *c,cccbc_iv *iv,size_t n,const void *in,void *out,int dec){
 if(!m||!c||!iv||!m->cbc||!buffers(in,out,n))return 0;
 size_t b=m->block_size;if((b!=8&&b!=16)||n<=b)return 0;
 size_t r=n%b;if(!r)r=b;
 size_t prefix=n-b-r;
 unsigned char a[16]={0},z[16]={0},t[16]={0},v[16]={0};
 const unsigned char *p=in;unsigned char *q=out;
 int rc=0;
 if(prefix)rc=m->cbc(c,iv,prefix/b,p,q);
 if(rc)goto done;
 p+=prefix;q+=prefix;
 if(!dec){
  memcpy(a,p,b);memcpy(z,p+b,r);
  rc=m->cbc(c,iv,1,a,t);if(rc)goto done;
  rc=m->cbc(c,iv,1,z,a);if(rc)goto done;
  memcpy(q,a,b);memcpy(q+b,t,r);
 }else{
  memcpy(a,p,b);memcpy(t,p+b,r);
  rc=m->cbc(c,(void*)v,1,a,z);if(rc)goto done;
  memcpy(t+r,z+r,b-r);
  for(size_t i=0;i<r;i++)z[i]^=t[i];
  rc=m->cbc(c,iv,1,t,v);if(rc)goto done;
  memcpy(q,v,b);memcpy(q+b,z,r);memcpy(iv,a,b);
 }
done:
 cc_clear(sizeof(a),a);cc_clear(sizeof(z),z);cc_clear(sizeof(t),t);cc_clear(sizeof(v),v);
 return rc?0:n;
}
size_t xnul_cts3_encrypt(const struct ccmode_cbc *m,cccbc_ctx *c,cccbc_iv *iv,size_t n,const void *in,void *out){return cts(m,c,iv,n,in,out,0);}
size_t xnul_cts3_decrypt(const struct ccmode_cbc *m,cccbc_ctx *c,cccbc_iv *iv,size_t n,const void *in,void *out){return cts(m,c,iv,n,in,out,1);}

/* The caller owns a fixed XNU context. Store a serialized private snapshot,
 * never alias it as a different C struct. No direct native field users found
 * in the pinned tree. External KEXT field access is not qualified. */
struct cp {mbedtls_chachapoly_context m;uint32_t phase,nonce_set;};
_Static_assert(sizeof(struct cp)<=sizeof(ccchacha20poly1305_ctx),"ChaCha ABI storage");
static const struct ccchacha20poly1305_info cp_info={};
static const struct ccchacha20poly1305_info *info(void){return &cp_info;}
static int load(const struct ccchacha20poly1305_info *i,ccchacha20poly1305_ctx *c,struct cp *s){
 if(i!=&cp_info||!c)return CCERR_PARAMETER;
 memcpy(s,c,sizeof(*s));
 if(s->phase<1||s->phase>5||s->nonce_set>1){cc_clear(sizeof(*s),s);return CCERR_PARAMETER;}
 return 0;
}
static int store(ccchacha20poly1305_ctx *c,struct cp *s,int r){
 if(!r){cc_clear(sizeof(*c),c);memcpy(c,s,sizeof(*s));}
 cc_clear(sizeof(*s),s);return r;
}
static int cp_init(const struct ccchacha20poly1305_info *i,ccchacha20poly1305_ctx *c,const uint8_t *k){
 if(i!=&cp_info||!c||!k)return CCERR_PARAMETER;
 struct cp s={0};mbedtls_chachapoly_init(&s.m);s.phase=1;
 return store(c,&s,mbedtls_chachapoly_setkey(&s.m,k));
}
static int cp_reset(const struct ccchacha20poly1305_info *i,ccchacha20poly1305_ctx *c){
 struct cp s;int r=load(i,c,&s);if(r)return r;
 mbedtls_poly1305_free(&s.m.MBEDTLS_PRIVATE(poly1305_ctx));
 cc_clear(64,s.m.MBEDTLS_PRIVATE(chacha20_ctx).MBEDTLS_PRIVATE(keystream8));
 s.m.MBEDTLS_PRIVATE(aad_len)=s.m.MBEDTLS_PRIVATE(ciphertext_len)=0;s.phase=1;
 return store(c,&s,0);
}
static int nonce_start(struct cp *s,const uint8_t *n){
 if(s->phase!=1||!n)return CCERR_PARAMETER;
 int r=mbedtls_chachapoly_starts(&s->m,n,MBEDTLS_CHACHAPOLY_ENCRYPT);
 if(!r){s->phase=2;s->nonce_set=1;}return r;
}
static int cp_nonce(const struct ccchacha20poly1305_info *i,ccchacha20poly1305_ctx *c,const uint8_t *n){
 struct cp s;int r=load(i,c,&s);if(r)return r;
 return store(c,&s,nonce_start(&s,n));
}
static int cp_inc(const struct ccchacha20poly1305_info *i,ccchacha20poly1305_ctx *c,uint8_t *n){
 struct cp s;int r=load(i,c,&s);if(r)return r;
 if(!n||s.phase!=1||!s.nonce_set)return store(c,&s,CCERR_PARAMETER);
 unsigned char v[12];br_range_enc32le(v,s.m.MBEDTLS_PRIVATE(chacha20_ctx).MBEDTLS_PRIVATE(state)+13,3);
 unsigned carry=1;for(int j=11;j>=0;j--){unsigned u=v[j]+carry;v[j]=(unsigned char)u;carry=u>>8;}
 r=carry?CCERR_OVERFLOW:nonce_start(&s,v);if(!r)memcpy(n,v,12);
 cc_clear(sizeof(v),v);return store(c,&s,r);
}
static int cp_aad(const struct ccchacha20poly1305_info *i,ccchacha20poly1305_ctx *c,size_t n,const void *a){
 struct cp s;int r=load(i,c,&s);if(r)return r;
 if(s.phase!=2||!span(a,n)||n>UINT64_MAX-s.m.MBEDTLS_PRIVATE(aad_len))return store(c,&s,CCERR_PARAMETER);
 return store(c,&s,n?mbedtls_chachapoly_update_aad(&s.m,a,n):0);
}
static int cp_text(const struct ccchacha20poly1305_info *i,ccchacha20poly1305_ctx *c,size_t n,const void *a,void *b,unsigned phase){
 struct cp s;int r=load(i,c,&s);if(r)return r;
 uint64_t len=s.m.MBEDTLS_PRIVATE(ciphertext_len);
 if((s.phase!=2&&s.phase!=phase)||!buffers(a,b,n)||len>CCCHACHA20POLY1305_TEXT_MAX_NBYTES||n>CCCHACHA20POLY1305_TEXT_MAX_NBYTES-len)return store(c,&s,CCERR_PARAMETER);
 if(!n)return store(c,&s,0);
 s.phase=phase;s.m.MBEDTLS_PRIVATE(mode)=phase==3?MBEDTLS_CHACHAPOLY_ENCRYPT:MBEDTLS_CHACHAPOLY_DECRYPT;
 return store(c,&s,mbedtls_chachapoly_update(&s.m,n,a,b));
}
static int cp_enc(const struct ccchacha20poly1305_info *i,ccchacha20poly1305_ctx *c,size_t n,const void *a,void *b){return cp_text(i,c,n,a,b,3);}
static int cp_dec(const struct ccchacha20poly1305_info *i,ccchacha20poly1305_ctx *c,size_t n,const void *a,void *b){return cp_text(i,c,n,a,b,4);}
static int cp_finish(const struct ccchacha20poly1305_info *i,ccchacha20poly1305_ctx *c,uint8_t *tag,const uint8_t *expected){
 struct cp s;int r=load(i,c,&s);if(r)return r;
 if((s.phase!=2&&s.phase!=(expected?4:3))||(!tag&&!expected))return store(c,&s,CCERR_PARAMETER);
 unsigned char t[16];r=mbedtls_chachapoly_finish(&s.m,t);
 if(r){cc_clear(16,t);return store(c,&s,r);}
 int bad=expected?cc_cmp_safe(16,t,expected):0;
 if(tag)memcpy(tag,t,16);cc_clear(16,t);
 s.phase=5;store(c,&s,0);return bad?CCERR_INTEGRITY:0;
}
static int cp_final(const struct ccchacha20poly1305_info *i,ccchacha20poly1305_ctx *c,uint8_t *tag){return cp_finish(i,c,tag,NULL);}
static int cp_verify(const struct ccchacha20poly1305_info *i,ccchacha20poly1305_ctx *c,const uint8_t *tag){return cp_finish(i,c,NULL,tag);}
const struct ccchacha20poly1305_fns xnul_cp_fns={info,cp_init,cp_reset,cp_nonce,cp_inc,cp_aad,cp_enc,cp_final,cp_dec,cp_verify};

extern int xnul_prng_is_ready(void);
static int rng_generate(struct ccrng_state *,size_t,void *);
static struct ccrng_state rng={.generate=rng_generate};
static int rng_generate(struct ccrng_state *s,size_t n,void *out){
 if(s!=&rng||!span(out,n))return CCERR_PARAMETER;
 if(!xnul_prng_is_ready())return CCERR_OUT_OF_ENTROPY;
 unsigned char *p=out;
 while(n){unsigned k=n>65536?65536:(unsigned)n;read_random(p,k);p+=k;n-=k;}
 return 0;
}
struct ccrng_state *xnul_ccrng(int *error){
 int r=xnul_prng_is_ready()?0:CCERR_OUT_OF_ENTROPY;if(error)*error=r;return r?NULL:&rng;
}

/* Restricted public-verification pair. cczp arithmetic is NOT implemented:
 * the native modulus/exponent slots are populated, reciprocal and funcs
 * stay empty. Only this paired verifier may consume these contexts. */
static void from_be(cc_unit *dst,size_t units,const uint8_t *p,size_t n){
 memset(dst,0,units*sizeof(*dst));
 for(size_t i=0;i<n;i++)dst[i/sizeof(cc_unit)]|=(cc_unit)p[n-1-i]<<((i%sizeof(cc_unit))*8);
}
static size_t to_be(uint8_t *p,const cc_unit *src,size_t units){
 size_t n=units*sizeof(cc_unit);
 for(size_t i=0;i<n;i++)p[n-1-i]=(uint8_t)(src[i/sizeof(cc_unit)]>>((i%sizeof(cc_unit))*8));
 return n;
}
int xnul_rsa_make_pub(ccrsa_pub_ctx_t k,size_t en,const uint8_t *e,size_t mn,const uint8_t *m){
 if(!k)return CCERR_PARAMETER;
 size_t cap=ccrsa_ctx_n(k);
 if(!cap||cap>ccn_nof(RSA_MAX_KEY_BITSIZE))return CCERR_PARAMETER;
 cc_clear(ccrsa_pub_ctx_size(cap*sizeof(cc_unit)),k);
 if(!span(e,en)||!span(m,mn)||!en||!mn||en>512||mn>512)return CCERR_PARAMETER;
 while(en&&!*e){e++;en--;}while(mn&&!*m){m++;mn--;}
 if(!en||!mn||mn>cap*sizeof(cc_unit)||en>mn||!(m[mn-1]&1)||!(e[en-1]&1)||(en==1&&e[0]<3)||(mn==1&&m[0]<3)||(en==mn&&memcmp(e,m,mn)>=0))return CCERR_PARAMETER;
 size_t units=(mn+sizeof(cc_unit)-1)/sizeof(cc_unit);ccrsa_ctx_n(k)=units;
 unsigned bits=8;while(!(m[0]&(1u<<(bits-1))))bits--;
 k->pb_bitlen=(mn-1)*8+bits;
 from_be(ccrsa_ctx_m(k),units,m,mn);from_be(ccrsa_ctx_e(k),units,e,en);
 return 0;
}
int xnul_rsa_verify(ccrsa_pub_ctx_t k,const uint8_t *oid,size_t dn,const uint8_t *digest,size_t sn,const uint8_t *sig,bool *valid){
 if(!valid)return CCERR_PARAMETER;*valid=false;
 if(!k||!digest||!sig||!dn||dn>64)return CCERR_PARAMETER;
 size_t n=ccrsa_ctx_n(k);if(!n||n>ccn_nof(RSA_MAX_KEY_BITSIZE)||k->pb_funcs)return CCERR_PARAMETER;
 size_t mn=(k->pb_bitlen+7)/8;if(!mn||mn>n*sizeof(cc_unit)||mn<= (n-1)*sizeof(cc_unit)||sn!=mn)return CCERR_PARAMETER;
 static const uint8_t *const oids[]={CC_DIGEST_OID_MD5,CC_DIGEST_OID_SHA1,CC_DIGEST_OID_SHA224,CC_DIGEST_OID_SHA256,CC_DIGEST_OID_SHA384,CC_DIGEST_OID_SHA512};
 static const size_t lens[]={16,20,28,32,48,64};
 const unsigned char *boid=NULL;
 if(oid){
  for(unsigned i=0;i<6;i++)if(dn==lens[i]&&oid[0]==6&&oid[1]==oids[i][1]&&!memcmp(oid,oids[i],2+oid[1])){boid=oids[i]+1;break;}
  if(!boid)return CCERR_PARAMETER;
 }else if(dn!=36)return CCERR_PARAMETER;
 uint8_t mod[512],exp[512],hash[64];
 size_t bytes=to_be(mod,ccrsa_ctx_m(k),n);to_be(exp,ccrsa_ctx_e(k),n);
 br_rsa_public_key pk={mod+bytes-mn,mn,exp,bytes};
 while(pk.elen&&!*pk.e){pk.e++;pk.elen--;}
 if(!pk.elen||!(pk.e[pk.elen-1]&1)||(pk.elen==1&&pk.e[0]<3)||!(pk.n[mn-1]&1))return CCERR_PARAMETER;
 uint32_t ok=br_rsa_i31_pkcs1_vrfy(sig,sn,boid,dn,&pk,hash);
 *valid=ok&&!cc_cmp_safe(dn,hash,digest);cc_clear(sizeof(hash),hash);
 return 0;
}
