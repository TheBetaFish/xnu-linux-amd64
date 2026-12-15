/* Diagnostic legacy DES/TDES ABI, pinned BearSSL bitslice implementation. */
#include <corecrypto/ccmode.h>
#include <corecrypto/cc_error.h>
#include <libkern/crypto/des.h>
#include <kern/debug.h>
#include "inner.h"
struct des_key {uint32_t sk[32];unsigned valid;};
struct tdes_key {uint32_t sk[96];unsigned valid;};
_Static_assert(sizeof(struct des_key)<=sizeof(((des_ecb_key_schedule*)0)->enc),"DES storage");
_Static_assert(sizeof(struct tdes_key)<=sizeof(((des3_ecb_key_schedule*)0)->enc),"TDES storage");
_Static_assert(_Alignof(struct tdes_key)<=_Alignof(ccecb_ctx),"ECB align");
_Static_assert(_Alignof(struct tdes_key)<=_Alignof(cccbc_ctx),"CBC align");
static int setup(void *c,size_t n,const void *key,unsigned rounds,int dec){
 if(!c)return CCERR_PARAMETER;
 size_t bytes=rounds==1?sizeof(struct des_key):sizeof(struct tdes_key);
 cc_clear(bytes,c);
 if(!key||(rounds==1?n!=8:(n!=16&&n!=24)))return CCERR_PARAMETER;
 uint32_t *sk=c;
 if(br_des_ct_keysched(sk,key,n)!=rounds)return CCERR_INTERNAL;
 if(dec){
  for(unsigned i=0,j=rounds*32-2;i<j;i+=2,j-=2){
   uint32_t a=sk[i],b=sk[i+1];sk[i]=sk[j];sk[i+1]=sk[j+1];sk[j]=a;sk[j+1]=b;
  }
 }
 sk[rounds*32]=rounds;return 0;
}
static int run(const void *c,void *iv,size_t n,const void *in,void *out,unsigned rounds,int dec,int cbc){
 const uint32_t *sk=c;
 if(!sk||sk[rounds*32]!=rounds||n>SIZE_MAX/8||(cbc&&!iv))return CCERR_PARAMETER;
 if(!n)return 0;
 size_t len=n*8;uintptr_t a=(uintptr_t)in,b=(uintptr_t)out;
 if(!a||!b||len>UINTPTR_MAX-a||len>UINTPTR_MAX-b||(a!=b&&a+len>b&&b+len>a))return CCERR_PARAMETER;
 uint32_t exp[288];unsigned char t[8],save[8];unsigned char *v=iv;
 br_des_ct_skey_expand(exp,rounds,sk);
 const unsigned char *p=in;unsigned char *q=out;
 for(size_t i=0;i<n;i++,p+=8,q+=8){
  memcpy(t,p,8);
  if(cbc&&!dec)for(unsigned j=0;j<8;j++)t[j]^=v[j];
  if(cbc&&dec)memcpy(save,t,8);
  br_des_ct_process_block(rounds,exp,t);
  if(cbc&&dec){for(unsigned j=0;j<8;j++)t[j]^=v[j];memcpy(v,save,8);}
  if(cbc&&!dec)memcpy(v,t,8);
  memcpy(q,t,8);
 }
 cc_clear(sizeof(exp),exp);cc_clear(sizeof(t),t);cc_clear(sizeof(save),save);
 return 0;
}
#define MODES(name,st,r,dir,dec) \
static int name##_einit_##dir(const struct ccmode_ecb *m,ccecb_ctx *c,size_t n,const void *k){(void)m;return setup(c,n,k,r,dec);} \
static int name##_ecb_##dir(const ccecb_ctx*c,size_t n,const void*i,void*o){return run(c,NULL,n,i,o,r,dec,0);} \
const struct ccmode_ecb xnul_##name##_ecb_##dir={.size=sizeof(st),.block_size=8,.init=name##_einit_##dir,.ecb=name##_ecb_##dir}; \
static int name##_cinit_##dir(const struct ccmode_cbc *m,cccbc_ctx *c,size_t n,const void *k){(void)m;return setup(c,n,k,r,dec);} \
static int name##_cbc_##dir(const cccbc_ctx*c,cccbc_iv*v,size_t n,const void*i,void*o){return run(c,v,n,i,o,r,dec,1);} \
const struct ccmode_cbc xnul_##name##_cbc_##dir={.size=sizeof(st),.block_size=8,.init=name##_cinit_##dir,.cbc=name##_cbc_##dir};
MODES(des,struct des_key,1,enc,0)
MODES(des,struct des_key,1,dec,1)
MODES(tdes,struct tdes_key,3,enc,0)
MODES(tdes,struct tdes_key,3,dec,1)
static const uint64_t weak[]={
 0x0101010101010101ULL,0xfefefefefefefefeULL,0x1f1f1f1f0e0e0e0eULL,0xe0e0e0e0f1f1f1f1ULL,
 0x011f011f010e010eULL,0x1f011f010e010e01ULL,0x01e001e001f101f1ULL,0xe001e001f101f101ULL,
 0x01fe01fe01fe01feULL,0xfe01fe01fe01fe01ULL,0x1fe01fe00ef10ef1ULL,0xe01fe01ff10ef10eULL,
 0x1ffe1ffe0efe0efeULL,0xfe1ffe1ffe0efe0eULL,0xe0fee0fef1fef1feULL,0xfee0fee0fef1fef1ULL
};
static unsigned eq64(uint64_t a,uint64_t b){
 uint64_t d=a^b;return (unsigned)(1^((d|(0-d))>>63));
}
/* Candidate policy: four weak and twelve semi-weak effective DES keys;
 * ignore parity. TDES adjacent equal effective keys collapse to single DES.
 * K1==K3 alone is the historical two-key variant, not that collapse. */
int xnul_des_key_is_weak(void *key,unsigned long n){
 if(!key||(n!=8&&n!=16&&n!=24))return 1;
 unsigned char *p=key;uint64_t k[3]={0};unsigned bad=0;
 for(unsigned i=0;i<n/8;i++){
  k[i]=br_dec64be(p+8*i)&0xfefefefefefefefeULL;
  for(unsigned j=0;j<sizeof(weak)/sizeof(weak[0]);j++)bad|=eq64(k[i],weak[j]&0xfefefefefefefefeULL);
 }
 if(n>=16)bad|=eq64(k[0],k[1]);
 if(n==24)bad|=eq64(k[1],k[2]);
 cc_clear(sizeof(k),k);return (int)bad;
}
void xnul_des_key_set_odd_parity(void *key,unsigned long n){
 if(!n)return;
 if(!key||n>UINTPTR_MAX-(uintptr_t)key)panic("DES parity invalid buffer");
 unsigned char *p=key;
 for(size_t i=0;i<n;i++){
  unsigned v=p[i]&254,q=v;q^=q>>4;q^=q>>2;q^=q>>1;
  p[i]=(unsigned char)(v|((q&1)^1));
 }
}
