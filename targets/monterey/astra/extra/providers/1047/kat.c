#include <libkern/crypto/register_crypto.h>
#include <libkern/crypto/rsa.h>
#include <corecrypto/cc_error.h>
#include <string.h>
#include "vectors.h"
extern const struct ccmode_cbc xnul_aes_cbc_enc,xnul_aes_cbc_dec;
extern size_t xnul_cts3_encrypt(const struct ccmode_cbc*,cccbc_ctx*,cccbc_iv*,size_t,const void*,void*);
extern size_t xnul_cts3_decrypt(const struct ccmode_cbc*,cccbc_ctx*,cccbc_iv*,size_t,const void*,void*);
extern const struct ccchacha20poly1305_fns xnul_cp_fns;
extern struct ccrng_state *xnul_ccrng(int*);
extern int xnul_rsa_make_pub(ccrsa_pub_ctx_t,size_t,const uint8_t*,size_t,const uint8_t*);
extern int xnul_rsa_verify(ccrsa_pub_ctx_t,const uint8_t*,size_t,const uint8_t*,size_t,const uint8_t*,bool*);
#define CHECK(x) do{if(!(x))return -__LINE__;count++;}while(0)
#define EQ(a,b,n) (!memcmp(a,b,n))
__attribute__((noinline)) int xnul_cts_kat(void){
 int count=0;cccbc_ctx_decl(248,e);cccbc_ctx_decl(248,d);
 unsigned char out[66],iv[16];
 CHECK(!cccbc_init(&xnul_aes_cbc_enc,e,32,v_key)&&!cccbc_init(&xnul_aes_cbc_dec,d,32,v_key));
 for(size_t j=0;j<sizeof(cts_vectors)/sizeof(cts_vectors[0]);j++){
  size_t n=cts_vectors[j].n;memset(out,0xa5,sizeof(out));memcpy(iv,v_iv,16);memcpy(out+1,v_msg,n);
  CHECK(xnul_cts3_encrypt(&xnul_aes_cbc_enc,e,(void*)iv,n,out+1,out+1)==n&&EQ(out+1,cts_vectors[j].ct,n));
  CHECK(out[0]==0xa5&&out[n+1]==0xa5);
  memcpy(iv,v_iv,16);
  CHECK(xnul_cts3_decrypt(&xnul_aes_cbc_dec,d,(void*)iv,n,out+1,out+1)==n&&EQ(out+1,v_msg,n));
  CHECK(out[0]==0xa5&&out[n+1]==0xa5);
 }
 CHECK(xnul_cts3_encrypt(&xnul_aes_cbc_enc,e,(void*)iv,16,v_msg,out)==0);
 CHECK(xnul_cts3_decrypt(&xnul_aes_cbc_dec,d,(void*)iv,17,out,out+1)==0);
 cc_clear(248,e);cc_clear(248,d);return count;
}
__attribute__((noinline)) int xnul_cp_kat(void){
 int count=0;struct {uint64_t pre;ccchacha20poly1305_ctx c;uint64_t post;} g={.pre=0x11223344,.post=0x55667788};
 ccchacha20poly1305_ctx *c=&g.c;const struct ccchacha20poly1305_fns *f=&xnul_cp_fns;const struct ccchacha20poly1305_info *i=f->info();
 unsigned char out[66],tag[16],nonce[12],ff[12];memset(out,0xa5,sizeof(out));
 CHECK(!f->init(i,c,v_key));
 CHECK(f->encrypt(i,c,1,v_msg,out)==CCERR_PARAMETER);
 CHECK(!f->setnonce(i,c,v_nonce));
 CHECK(!f->aad(i,c,3,v_aad)&&!f->aad(i,c,sizeof(v_aad)-3,v_aad+3));
 CHECK(!f->encrypt(i,c,7,v_msg,out+1)&&!f->encrypt(i,c,57,v_msg+7,out+8)&&EQ(out+1,v_chacha,64));
 CHECK(f->decrypt(i,c,1,v_msg,out)==CCERR_PARAMETER);
 CHECK(f->aad(i,c,1,v_aad)==CCERR_PARAMETER);
 CHECK(!f->finalize(i,c,tag)&&EQ(tag,v_chacha_tag,16));
 CHECK(f->finalize(i,c,tag)==CCERR_PARAMETER);
 CHECK(!f->reset(i,c)&&!f->setnonce(i,c,v_nonce)&&!f->aad(i,c,sizeof(v_aad),v_aad));
 CHECK(!f->decrypt(i,c,31,out+1,out+1)&&!f->decrypt(i,c,33,out+32,out+32)&&EQ(out+1,v_msg,64));
 CHECK(!f->verify(i,c,v_chacha_tag));
 CHECK(!f->reset(i,c)&&!f->setnonce(i,c,v_nonce)&&!f->aad(i,c,sizeof(v_aad),v_aad));
 CHECK(!f->decrypt(i,c,64,v_chacha,out+1));memcpy(tag,v_chacha_tag,16);tag[0]^=1;
 CHECK(f->verify(i,c,tag)==CCERR_INTEGRITY);
 CHECK(f->verify(i,c,v_chacha_tag)==CCERR_PARAMETER);
 CHECK(!f->reset(i,c)&&!f->incnonce(i,c,nonce));memcpy(ff,v_nonce,12);ff[11]++;
 CHECK(EQ(nonce,ff,12));
 CHECK(f->encrypt(i,c,CCCHACHA20POLY1305_TEXT_MAX_NBYTES+1,v_msg,out)==CCERR_PARAMETER);
 memset(ff,255,12);CHECK(!f->reset(i,c)&&!f->setnonce(i,c,ff)&&!f->reset(i,c));
 CHECK(f->incnonce(i,c,nonce)==CCERR_OVERFLOW);
 CHECK(g.pre==0x11223344&&g.post==0x55667788&&out[0]==0xa5&&out[65]==0xa5);
 cc_clear(sizeof(g),&g);return count;
}
__attribute__((noinline)) int xnul_rng_kat(void){
 int count=0,err=-1;struct ccrng_state *r=xnul_ccrng(&err);
 unsigned char a[514],b[514];memset(a,0xa5,sizeof(a));memset(b,0xa5,sizeof(b));
 CHECK(r&&err==0&&r==xnul_ccrng(NULL));
 CHECK(!ccrng_generate(r,512,a+1));CHECK(!ccrng_generate(r,512,b+1));
 CHECK(!EQ(a+1,b+1,512));CHECK(a[0]==0xa5&&a[513]==0xa5&&b[0]==0xa5&&b[513]==0xa5);
 CHECK(!ccrng_generate(r,0,NULL));CHECK(ccrng_generate(r,1,NULL)==CCERR_PARAMETER);
 cc_clear(sizeof(a),a);cc_clear(sizeof(b),b);return count;
}
__attribute__((noinline)) int xnul_rsa_kat(void){
 int count=0;struct {uint64_t pre;rsa_pub_ctx pub;uint64_t post;} g={.pre=0x1234,.post=0x5678};
 ccrsa_pub_ctx_t k=g.pub.key;unsigned char exp[]={0,1,0,1},sig[512],digest[32],mod[512];bool valid=false;
 const unsigned char *ms[]={rsa_mod2048,rsa_mod4096},*ss[]={rsa_sig2048,rsa_sig4096};
 for(unsigned i=0;i<2;i++){
  size_t n=i?512:256;ccrsa_ctx_n(k)=ccn_nof(RSA_MAX_KEY_BITSIZE);
  CHECK(!xnul_rsa_make_pub(k,sizeof(exp),exp,n,ms[i]));
  CHECK(k->pb_bitlen==8*n&&ccrsa_ctx_n(k)==n/sizeof(cc_unit));
  CHECK(!xnul_rsa_verify(k,CC_DIGEST_OID_SHA256,32,rsa_digest,n,ss[i],&valid)&&valid);
  memcpy(sig,ss[i],n);sig[n-1]^=1;
  CHECK(!xnul_rsa_verify(k,CC_DIGEST_OID_SHA256,32,rsa_digest,n,sig,&valid)&&!valid);
  memcpy(digest,rsa_digest,32);digest[0]^=1;
  CHECK(!xnul_rsa_verify(k,CC_DIGEST_OID_SHA256,32,digest,n,ss[i],&valid)&&!valid);
  CHECK(xnul_rsa_verify(k,CC_DIGEST_OID_SHA256,32,rsa_digest,n-1,ss[i],&valid)!=0&&!valid);
  CHECK(xnul_rsa_verify(k,CC_DIGEST_OID_SHA1,32,rsa_digest,n,ss[i],&valid)!=0&&!valid);
  CHECK(!xnul_rsa_verify(k,CC_DIGEST_OID_SHA256,32,rsa_digest,n,ms[i],&valid)&&!valid);
  memcpy(mod,ms[i],n);mod[n-1]&=254;ccrsa_ctx_n(k)=ccn_nof(RSA_MAX_KEY_BITSIZE);
  CHECK(xnul_rsa_make_pub(k,sizeof(exp),exp,n,mod)!=0);
  CHECK(xnul_rsa_verify(k,CC_DIGEST_OID_SHA256,32,rsa_digest,n,ss[i],&valid)!=0&&!valid);
  CHECK(g.pre==0x1234&&g.post==0x5678);
 }
 return count;
}
