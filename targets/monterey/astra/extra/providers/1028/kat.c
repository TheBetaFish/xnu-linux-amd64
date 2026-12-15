#include <corecrypto/ccmode.h>
#include <corecrypto/cc_error.h>
#include <libkern/crypto/des.h>
#include <string.h>
#include "vectors.h"
#define DECL(n) extern const struct ccmode_ecb xnul_##n##_ecb_enc,xnul_##n##_ecb_dec;extern const struct ccmode_cbc xnul_##n##_cbc_enc,xnul_##n##_cbc_dec;
DECL(des)
DECL(tdes)
extern int xnul_des_key_is_weak(void*,unsigned long);
extern void xnul_des_key_set_odd_parity(void*,unsigned long);
#define CHECK(x) do{if(!(x))return -__LINE__;count++;}while(0)
#define EQ(a,b,n) (!memcmp(a,b,n))
struct guarded {unsigned char pre[16];_Alignas(16) unsigned char ctx[768];unsigned char post[16];};
static int guard(struct guarded *g,size_t n){
 for(size_t i=0;i<16;i++)if(g->pre[i]!=0xa5||g->post[i]!=0xa5)return 0;
 for(size_t i=n;i<sizeof(g->ctx);i++)if(g->ctx[i]!=0xa5)return 0;
 return 1;
}
__attribute__((noinline)) int xnul_des_abi_kat(void){
 int count=0;struct guarded g,h;unsigned char out[34],back[34],iv[8],key[24],parity[258];
 const unsigned char *ecb[]={v_ct8_ecb,v_ct16_ecb,v_ct24_ecb},*cbc[]={v_ct8_cbc,v_ct16_cbc,v_ct24_cbc};
 for(unsigned i=0;i<3;i++){
  size_t n=8+8*i;
  const struct ccmode_ecb *e=i?&xnul_tdes_ecb_enc:&xnul_des_ecb_enc,*d=i?&xnul_tdes_ecb_dec:&xnul_des_ecb_dec;
  const struct ccmode_cbc *ce=i?&xnul_tdes_cbc_enc:&xnul_des_cbc_enc,*cd=i?&xnul_tdes_cbc_dec:&xnul_des_cbc_dec;
  memset(&g,0xa5,sizeof(g));memset(&h,0xa5,sizeof(h));memset(out,0xa5,sizeof(out));memset(back,0xa5,sizeof(back));
  ccecb_ctx *a=(void*)g.ctx,*b=(void*)h.ctx;
  CHECK(!ccecb_init(e,a,n,v_key));CHECK(!ccecb_init(d,b,n,v_key));
  CHECK(!ccecb_update(e,a,4,v_msg,out+1)&&EQ(out+1,ecb[i],32));
  CHECK(!ccecb_update(d,b,4,out+1,back+1)&&EQ(back+1,v_msg,32));
  CHECK(out[0]==0xa5&&out[33]==0xa5&&back[0]==0xa5&&back[33]==0xa5);
  CHECK(!ccecb_update(e,a,4,back+1,back+1)&&EQ(back+1,ecb[i],32));
  CHECK(!ccecb_update(d,b,4,back+1,back+1)&&EQ(back+1,v_msg,32));
  CHECK(!ccecb_update(e,a,0,NULL,NULL));
  CHECK(ccecb_update(e,a,1,back,back+1)==CCERR_PARAMETER);
  CHECK(ccecb_update(e,a,SIZE_MAX/8+1,v_msg,out)==CCERR_PARAMETER);
  CHECK(guard(&g,e->size)&&guard(&h,d->size));
  CHECK(ccecb_init(e,a,7,v_key)==CCERR_PARAMETER);
  CHECK(ccecb_update(e,a,1,v_msg,out)==CCERR_PARAMETER);
  memset(&g,0xa5,sizeof(g));memset(&h,0xa5,sizeof(h));cccbc_ctx *c=(void*)g.ctx,*z=(void*)h.ctx;
  CHECK(!cccbc_init(ce,c,n,v_key)&&!cccbc_init(cd,z,n,v_key));
  memcpy(iv,v_iv,8);
  CHECK(!cccbc_update(ce,c,(void*)iv,1,v_msg,out+1));
  CHECK(!cccbc_update(ce,c,(void*)iv,3,v_msg+8,out+9)&&EQ(out+1,cbc[i],32));
  CHECK(EQ(iv,cbc[i]+24,8));
  memcpy(iv,v_iv,8);
  CHECK(!cccbc_update(cd,z,(void*)iv,2,out+1,out+1));
  CHECK(!cccbc_update(cd,z,(void*)iv,2,out+17,out+17)&&EQ(out+1,v_msg,32));
  CHECK(EQ(iv,cbc[i]+24,8));
  CHECK(!cccbc_update(ce,c,(void*)iv,0,NULL,NULL));
  CHECK(cccbc_update(ce,c,NULL,1,v_msg,out)==CCERR_PARAMETER);
  CHECK(guard(&g,ce->size)&&guard(&h,cd->size));
 }
 for(unsigned i=0;i<16;i++){
  memcpy(key,weak_vectors[i],8);CHECK(xnul_des_key_is_weak(key,8)==1);
  for(unsigned j=0;j<8;j++)key[j]^=1;
  CHECK(xnul_des_key_is_weak(key,8)==1);
 }
 memcpy(key,v_key,24);CHECK(xnul_des_key_is_weak(key,8)==0);
 CHECK(xnul_des_key_is_weak(key,16)==0);CHECK(xnul_des_key_is_weak(key,24)==0);
 memcpy(key+8,key,8);CHECK(xnul_des_key_is_weak(key,16)==1);CHECK(xnul_des_key_is_weak(key,24)==1);
 memcpy(key,v_key,24);memcpy(key+16,key+8,8);CHECK(xnul_des_key_is_weak(key,24)==1);
 memcpy(key,v_key,24);memcpy(key+16,key,8);CHECK(xnul_des_key_is_weak(key,24)==0);
 CHECK(xnul_des_key_is_weak(NULL,8)==1);CHECK(xnul_des_key_is_weak(key,7)==1);
 memset(parity,0xa5,sizeof(parity));for(unsigned i=0;i<256;i++)parity[i+1]=(unsigned char)i;
 xnul_des_key_set_odd_parity(parity+1,256);CHECK(EQ(parity+1,v_parity,256));CHECK(parity[0]==0xa5&&parity[257]==0xa5);
 xnul_des_key_set_odd_parity(NULL,0);CHECK(EQ(parity+1,v_parity,256));
 return count;
}
