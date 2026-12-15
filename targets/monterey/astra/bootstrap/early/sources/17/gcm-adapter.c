/* Diagnostic GCM state machine over BearSSL ct64 AES and ctmul64 GHASH.
 * No new cryptographic primitive, no provider registration in this lane. */
#include <corecrypto/ccmode.h>
#include <corecrypto/cc_error.h>
#include "inner.h"

extern const struct ccmode_ecb xnul_aes_ecb_enc;
extern const struct ccmode_gcm xnul_gcm_enc,xnul_gcm_dec;
enum { GCM_EMPTY, GCM_IV, GCM_AAD, GCM_TEXT, GCM_FINAL };
struct gcm_state {
 _Alignas(16) unsigned char key[256];
 unsigned char h[16],managed_iv[12];
 unsigned direction,managed,phase;
 unsigned char y[16],j0[16],counter[16],pad[16],partial[16];
 uint64_t aad_len,text_len;
 unsigned used,pad_used;
};
_Static_assert(_Alignof(struct gcm_state)<=_Alignof(ccgcm_ctx),"GCM alignment");
static int valid(const struct gcm_state *s){
 return s && (s->direction==CCMODE_GCM_ENCRYPTOR||s->direction==CCMODE_GCM_DECRYPTOR)
  && s->phase>=GCM_IV && s->phase<=GCM_FINAL && s->used<16 && s->pad_used<=16
  && s->aad_len<=UINT64_MAX/8 && s->text_len<=CCGCM_TEXT_MAX_NBYTES;
}
static int span(const void *p,size_t n){return !n||(p&&n<=UINTPTR_MAX-(uintptr_t)p);}
static int buffers(const void *in,void *out,size_t n){
 if(!span(in,n)||!span(out,n))return 0;
 uintptr_t a=(uintptr_t)in,b=(uintptr_t)out;
 return !n||a==b||a+n<=b||b+n<=a;
}
static int aes(const struct gcm_state *s,const void *in,void *out){
 return xnul_aes_ecb_enc.ecb((const void*)s->key,1,in,out);
}
static void hash_block(struct gcm_state *s,const void *p){br_ghash_ctmul64(s->y,s->h,p,16);}
static void absorb(struct gcm_state *s,const unsigned char *p,size_t n){
 if(s->used&&n){
  size_t k=16-s->used;if(k>n)k=n;
  memcpy(s->partial+s->used,p,k);s->used+=(unsigned)k;p+=k;n-=k;
  if(s->used==16){hash_block(s,s->partial);s->used=0;}
 }
 size_t whole=n&~(size_t)15;
 if(whole){br_ghash_ctmul64(s->y,s->h,p,whole);p+=whole;n-=whole;}
 if(n){memcpy(s->partial,p,n);s->used=(unsigned)n;}
}
static void flush(struct gcm_state *s){
 if(s->used){memset(s->partial+s->used,0,16-s->used);hash_block(s,s->partial);s->used=0;}
 cc_clear(sizeof(s->partial),s->partial);
}
static int init(const struct ccmode_gcm *m,ccgcm_ctx *c,size_t n,const void *k){
 struct gcm_state *s=(void*)c;
 if(!s)return CCERR_PARAMETER;
 cc_clear(sizeof(*s),s);
 if((m!=&xnul_gcm_enc&&m!=&xnul_gcm_dec)||xnul_aes_ecb_enc.size>sizeof(s->key))return CCERR_PARAMETER;
 int rc=xnul_aes_ecb_enc.init(&xnul_aes_ecb_enc,(void*)s->key,n,k);
 if(rc)return rc;
 unsigned char zero[16]={0};
 rc=aes(s,zero,s->h);if(rc){cc_clear(sizeof(*s),s);return rc;}
 s->direction=m->encdec;s->phase=GCM_IV;s->pad_used=16;return 0;
}
static int apply_iv(struct gcm_state *s,size_t n,const void *iv){
 if(!valid(s)||s->phase!=GCM_IV||!n||n>UINT64_MAX/8||!span(iv,n))return CCERR_PARAMETER;
 unsigned char j[16]={0};
 if(n==12){memcpy(j,iv,12);j[15]=1;}
 else {
  br_ghash_ctmul64(j,s->h,iv,n);
  unsigned char length[16]={0};br_enc64be(length+8,(uint64_t)n*8);
  br_ghash_ctmul64(j,s->h,length,16);
 }
 memcpy(s->j0,j,16);memcpy(s->counter,j,16);cc_clear(sizeof(j),j);
 s->phase=GCM_AAD;return 0;
}
static int set_iv(ccgcm_ctx *c,size_t n,const void *iv){
 struct gcm_state *s=(void*)c;
 if(!valid(s)||s->managed)return CCERR_PARAMETER;
 return apply_iv(s,n,iv);
}
static int aad(ccgcm_ctx *c,size_t n,const void *p){
 struct gcm_state *s=(void*)c;
 if(!valid(s)||s->phase!=GCM_AAD||n>UINT64_MAX/8-s->aad_len||!span(p,n))return CCERR_PARAMETER;
 absorb(s,p,n);s->aad_len+=n;return 0;
}
static void inc32(unsigned char *p){
 unsigned carry=1;for(int i=15;i>=12;i--){unsigned v=p[i]+carry;p[i]=(unsigned char)v;carry=v>>8;}
}
static int update(ccgcm_ctx *c,size_t n,const void *in,void *out){
 struct gcm_state *s=(void*)c;
 if(!valid(s)||(s->phase!=GCM_AAD&&s->phase!=GCM_TEXT)||n>CCGCM_TEXT_MAX_NBYTES-s->text_len||!buffers(in,out,n))return CCERR_PARAMETER;
 if(!n)return 0;
 if(s->phase==GCM_AAD){flush(s);s->phase=GCM_TEXT;}
 const unsigned char *a=in;unsigned char *b=out;
 while(n){
  if(s->pad_used==16){inc32(s->counter);int rc=aes(s,s->counter,s->pad);if(rc)return rc;s->pad_used=0;}
  size_t k=16-s->pad_used;if(k>n)k=n;
  if(s->direction==CCMODE_GCM_DECRYPTOR)absorb(s,a,k);
  for(size_t i=0;i<k;i++)b[i]=a[i]^s->pad[s->pad_used+i];
  if(s->direction==CCMODE_GCM_ENCRYPTOR)absorb(s,b,k);
  s->pad_used+=(unsigned)k;s->text_len+=k;a+=k;b+=k;n-=k;
 }
 return 0;
}
/* NIST tag sizes only; legacy nonstandard truncations require explicit audit. */
static int finalize(ccgcm_ctx *c,size_t n,void *tag){
 struct gcm_state *s=(void*)c;
 if(!valid(s)||(s->phase!=GCM_AAD&&s->phase!=GCM_TEXT)||!(n==4||n==8||(n>=12&&n<=16))||!span(tag,n))return CCERR_PARAMETER;
 flush(s);unsigned char len[16],t[16];
 br_enc64be(len,s->aad_len*8);br_enc64be(len+8,s->text_len*8);hash_block(s,len);
 int rc=aes(s,s->j0,t);
 if(!rc){
  for(unsigned i=0;i<16;i++)t[i]^=s->y[i];
  if(s->direction==CCMODE_GCM_DECRYPTOR && cc_cmp_safe(n,t,tag))rc=CCERR_INTEGRITY;
  /* Required by the original XNU ABI, even on tag mismatch. */
  memcpy(tag,t,n);
 }
 cc_clear(sizeof(t),t);cc_clear(sizeof(len),len);
 s->phase=GCM_FINAL;return rc;
}
static int reset(ccgcm_ctx *c){
 struct gcm_state *s=(void*)c;if(!valid(s))return CCERR_PARAMETER;
 cc_clear(sizeof(*s)-offsetof(struct gcm_state,y),s->y);
 s->phase=GCM_IV;s->pad_used=16;return 0;
}
#define MODE(d) {.size=sizeof(struct gcm_state),.encdec=d,.block_size=1,.init=init,.set_iv=set_iv,.gmac=aad,.gcm=update,.finalize=finalize,.reset=reset}
const struct ccmode_gcm xnul_gcm_enc=MODE(CCMODE_GCM_ENCRYPTOR);
const struct ccmode_gcm xnul_gcm_dec=MODE(CCMODE_GCM_DECRYPTOR);
int xnul_gcm_init_with_iv(const struct ccmode_gcm *m,ccgcm_ctx *c,size_t n,const void *k,const void *iv){
 if(!iv)return CCERR_PARAMETER;
 int rc=init(m,c,n,k);if(rc)return rc;
 struct gcm_state *s=(void*)c;
 rc=apply_iv(s,12,iv);if(rc){cc_clear(sizeof(*s),s);return rc;}
 memcpy(s->managed_iv,iv,12);s->managed=1;return 0;
}
int xnul_gcm_inc_iv(const struct ccmode_gcm *m,ccgcm_ctx *c,void *iv){
 struct gcm_state *s=(void*)c;
 if(!valid(s)||!s->managed||s->phase!=GCM_IV||!iv||
  (m!=&xnul_gcm_enc&&m!=&xnul_gcm_dec)||m->encdec!=s->direction)return CCERR_PARAMETER;
 unsigned char next[12];memcpy(next,s->managed_iv,12);
 unsigned carry=1;for(int i=11;i>=4;i--){unsigned v=next[i]+carry;next[i]=(unsigned char)v;carry=v>>8;}
 if(carry)return CCERR_OVERFLOW;
 int rc=apply_iv(s,12,next);if(rc)return rc;
 memcpy(s->managed_iv,next,12);memcpy(iv,next,12);cc_clear(sizeof(next),next);return 0;
}
