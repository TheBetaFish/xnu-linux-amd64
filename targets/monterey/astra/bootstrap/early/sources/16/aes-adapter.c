/* XNU descriptor adapter, using pinned BearSSL scalar bitslice primitives.
 * Diagnostic candidate; no registration or production security claim. */
#include <corecrypto/ccmode.h>
#include <corecrypto/cc_error.h>
#include <libkern/crypto/aes.h>
#include <libkern/crypto/aesxts.h>
#include <kern/debug.h>
#include "inner.h"

struct aes_key { uint64_t sk[30]; unsigned rounds; };
struct ctr_key { struct aes_key key; unsigned char counter[16],pad[16]; unsigned used,exhausted; };
struct xts_key { struct aes_key data,tweak; };
struct xts_state { unsigned char value[16]; size_t blocks; };
_Static_assert(sizeof(struct aes_key)<=sizeof(aes_encrypt_ctx),"AES encrypt storage");
_Static_assert(sizeof(struct aes_key)<=sizeof(aes_decrypt_ctx),"AES decrypt storage");
_Static_assert(sizeof(struct xts_key)<=sizeof(((symmetric_xts*)0)->enc),"XTS storage");
_Static_assert(_Alignof(struct aes_key)<=_Alignof(cccbc_ctx),"CBC alignment");
_Static_assert(_Alignof(struct xts_key)<=_Alignof(ccxts_ctx),"XTS alignment");

static int key_ok(const struct aes_key *k) {return k&&(k->rounds==10||k->rounds==12||k->rounds==14);}
static int key_init(struct aes_key *k,size_t len,const void *key) {
 if(!k)return CCERR_PARAMETER;
 cc_clear(sizeof(*k),k);
 if(!key||(len!=16&&len!=24&&len!=32))return CCERR_PARAMETER;
 k->rounds=br_aes_ct64_keysched(k->sk,key,len);
 return key_ok(k)?0:CCERR_PARAMETER;
}
static int buffers(const void *in,void *out,size_t n) {
 if(!n)return 1;
 if(!in||!out)return 0;
 uintptr_t a=(uintptr_t)in,b=(uintptr_t)out;
 if(n>UINTPTR_MAX-a||n>UINTPTR_MAX-b)return 0;
 return a==b||a+n<=b||b+n<=a;
}
/* All four bitslice lanes initialized, even though we use just lane zero.
 * Expanded round keys live only in temporary stack storage. */
static void block(const struct aes_key *k,const uint64_t *sk,int dec,const void *in,void *out) {
 uint32_t w[4];uint64_t q[8]={0};
 br_range_dec32le(w,4,in);
 br_aes_ct64_interleave_in(&q[0],&q[4],w);
 br_aes_ct64_ortho(q);
 if(dec)br_aes_ct64_bitslice_decrypt(k->rounds,sk,q);
 else br_aes_ct64_bitslice_encrypt(k->rounds,sk,q);
 br_aes_ct64_ortho(q);
 br_aes_ct64_interleave_out(w,q[0],q[4]);br_range_enc32le(out,w,4);
 cc_clear(sizeof(w),w);cc_clear(sizeof(q),q);
}
static int ecb_init(const struct ccmode_ecb *m,ccecb_ctx *c,size_t n,const void *k){(void)m;return key_init((void*)c,n,k);}
static int ecb_run(const ccecb_ctx *c,size_t n,const void *in,void *out,int dec){
 const struct aes_key *k=(const void*)c;
 if(!key_ok(k)||n>SIZE_MAX/16||!buffers(in,out,n*16))return CCERR_PARAMETER;
 if(!n)return 0;
 uint64_t sk[120];br_aes_ct64_skey_expand(sk,k->rounds,k->sk);
 const unsigned char *a=in;unsigned char *b=out;
 for(size_t i=0;i<n;i++)block(k,sk,dec,a+16*i,b+16*i);
 cc_clear(sizeof(sk),sk);return 0;
}
static int ee(const ccecb_ctx *c,size_t n,const void *i,void *o){return ecb_run(c,n,i,o,0);}
static int ed(const ccecb_ctx *c,size_t n,const void *i,void *o){return ecb_run(c,n,i,o,1);}
const struct ccmode_ecb xnul_aes_ecb_enc={.size=sizeof(struct aes_key),.block_size=16,.init=ecb_init,.ecb=ee};
const struct ccmode_ecb xnul_aes_ecb_dec={.size=sizeof(struct aes_key),.block_size=16,.init=ecb_init,.ecb=ed};
static int cbc_init(const struct ccmode_cbc *m,cccbc_ctx *c,size_t n,const void *k){(void)m;return key_init((void*)c,n,k);}
static int cbc_run(const cccbc_ctx *c,cccbc_iv *v,size_t n,const void *in,void *out,int dec){
 const struct aes_key *k=(const void*)c;unsigned char *iv=(void*)v;
 if(!key_ok(k)||!iv||n>SIZE_MAX/16||!buffers(in,out,n*16))return CCERR_PARAMETER;
 if(!n)return 0;
 uint64_t sk[120];unsigned char t[16],save[16];br_aes_ct64_skey_expand(sk,k->rounds,k->sk);
 const unsigned char *a=in;unsigned char *b=out;
 for(size_t i=0;i<n;i++,a+=16,b+=16){
  if(dec){memcpy(save,a,16);block(k,sk,1,a,t);for(unsigned j=0;j<16;j++)b[j]=t[j]^iv[j];memcpy(iv,save,16);}
  else {for(unsigned j=0;j<16;j++)t[j]=a[j]^iv[j];block(k,sk,0,t,b);memcpy(iv,b,16);}
 }
 cc_clear(sizeof(sk),sk);cc_clear(sizeof(t),t);cc_clear(sizeof(save),save);return 0;
}
static int ce(const cccbc_ctx *c,cccbc_iv *v,size_t n,const void *i,void *o){return cbc_run(c,v,n,i,o,0);}
static int cd(const cccbc_ctx *c,cccbc_iv *v,size_t n,const void *i,void *o){return cbc_run(c,v,n,i,o,1);}
const struct ccmode_cbc xnul_aes_cbc_enc={.size=sizeof(struct aes_key),.block_size=16,.init=cbc_init,.cbc=ce};
const struct ccmode_cbc xnul_aes_cbc_dec={.size=sizeof(struct aes_key),.block_size=16,.init=cbc_init,.cbc=cd};
static int ctr_reset(const struct ccmode_ctr *m,ccctr_ctx *c,const void *iv){
 (void)m;struct ctr_key *s=(void*)c;if(!s||!key_ok(&s->key)||!iv)return CCERR_PARAMETER;
 memcpy(s->counter,iv,16);cc_clear(16,s->pad);s->used=16;s->exhausted=0;return 0;
}
static int ctr_init(const struct ccmode_ctr *m,ccctr_ctx *c,size_t n,const void *k,const void *iv){
 struct ctr_key *s=(void*)c;if(!s)return CCERR_PARAMETER;cc_clear(sizeof(*s),s);
 int rc=key_init(&s->key,n,k);if(rc)return rc;
 rc=ctr_reset(m,c,iv);if(rc)cc_clear(sizeof(*s),s);return rc;
}
/* Full 128-bit big-endian counter. Preflight the request before mutating. */
static int ctr_run(ccctr_ctx *c,size_t n,const void *in,void *out){
 struct ctr_key *s=(void*)c;
 if(!s||!key_ok(&s->key)||s->used>16||!buffers(in,out,n))return CCERR_PARAMETER;
 size_t rem=16-s->used,need=n>rem?n-rem:0,blocks=need/16+(need%16!=0);
 if(blocks){
  if(s->exhausted)return CCERR_OVERFLOW;
  size_t carry=blocks-1;
  for(int i=15;i>=0;i--){size_t v=(carry&255)+s->counter[i];carry=(carry>>8)+(v>>8);}
  if(carry)return CCERR_OVERFLOW;
 }
 if(!n)return 0;
 uint64_t sk[120];br_aes_ct64_skey_expand(sk,s->key.rounds,s->key.sk);
 const unsigned char *a=in;unsigned char *b=out;
 for(size_t i=0;i<n;i++){
  if(s->used==16){
   block(&s->key,sk,0,s->counter,s->pad);s->used=0;
   unsigned carry=1;for(int j=15;j>=0;j--){unsigned v=s->counter[j]+carry;s->counter[j]=(unsigned char)v;carry=v>>8;}
   s->exhausted=carry;
  }
  b[i]=a[i]^s->pad[s->used++];
 }
 cc_clear(sizeof(sk),sk);return 0;
}
const struct ccmode_ctr xnul_aes_ctr={.size=sizeof(struct ctr_key),.block_size=1,.ecb_block_size=16,.init=ctr_init,.setctr=ctr_reset,.ctr=ctr_run};
static int xts_init(const struct ccmode_xts *m,ccxts_ctx *c,size_t n,const void *a,const void *b){
 (void)m;struct xts_key *k=(void*)c;if(!k)return CCERR_PARAMETER;cc_clear(sizeof(*k),k);
 if(!a||!b||(n!=16&&n!=32)||!cc_cmp_safe(n,a,b))return CCERR_PARAMETER;
 int rc=key_init(&k->data,n,a);if(!rc)rc=key_init(&k->tweak,n,b);if(rc)cc_clear(sizeof(*k),k);return rc;
}
static void xts_sched(const struct ccmode_xts *m,ccxts_ctx *c,size_t n,const void *a,const void *b){
 if(xts_init(m,c,n,a,b))panic("invalid XTS key schedule");
}
static int tweak_init(const ccxts_ctx *c,ccxts_tweak *t,const void *iv){
 const struct xts_key *k=(const void*)c;struct xts_state *s=(void*)t;
 if(!k||!key_ok(&k->data)||!key_ok(&k->tweak)||!s||!iv)return CCERR_PARAMETER;
 uint64_t sk[120];br_aes_ct64_skey_expand(sk,k->tweak.rounds,k->tweak.sk);
 block(&k->tweak,sk,0,iv,s->value);s->blocks=0;cc_clear(sizeof(sk),sk);return 0;
}
static void *xts_run(const ccxts_ctx *c,ccxts_tweak *t,size_t n,const void *in,void *out,int dec){
 const struct xts_key *k=(const void*)c;struct xts_state *s=(void*)t;
 if(!k||!key_ok(&k->data)||!key_ok(&k->tweak)||!s||s->blocks>(1u<<20)||n>(1u<<20)-s->blocks||!buffers(in,out,n*16))return NULL;
 if(!n)return s->value;
 uint64_t sk[120];unsigned char tmp[16];br_aes_ct64_skey_expand(sk,k->data.rounds,k->data.sk);
 const unsigned char *a=in;unsigned char *b=out;
 for(size_t i=0;i<n;i++,a+=16,b+=16){
  for(unsigned j=0;j<16;j++)tmp[j]=a[j]^s->value[j];
  block(&k->data,sk,dec,tmp,tmp);
  for(unsigned j=0;j<16;j++)b[j]=tmp[j]^s->value[j];
  unsigned carry=0;for(unsigned j=0;j<16;j++){unsigned v=((unsigned)s->value[j]<<1)|carry;s->value[j]=(unsigned char)v;carry=v>>8;}
  s->value[0]^=(unsigned char)(0x87u&(0u-carry));
 }
 s->blocks+=n;cc_clear(sizeof(sk),sk);cc_clear(sizeof(tmp),tmp);return s->value;
}
static void *xe(const ccxts_ctx *c,ccxts_tweak *t,size_t n,const void *i,void *o){return xts_run(c,t,n,i,o,0);}
static void *xd(const ccxts_ctx *c,ccxts_tweak *t,size_t n,const void *i,void *o){return xts_run(c,t,n,i,o,1);}
const struct ccmode_xts xnul_aes_xts_enc={.size=sizeof(struct xts_key),.tweak_size=sizeof(struct xts_state),.block_size=16,.init=xts_init,.key_sched=xts_sched,.set_tweak=tweak_init,.xts=xe};
const struct ccmode_xts xnul_aes_xts_dec={.size=sizeof(struct xts_key),.tweak_size=sizeof(struct xts_state),.block_size=16,.init=xts_init,.key_sched=xts_sched,.set_tweak=tweak_init,.xts=xd};
