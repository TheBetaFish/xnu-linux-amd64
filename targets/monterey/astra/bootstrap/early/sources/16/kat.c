#include <corecrypto/ccmode.h>
#include <corecrypto/cc_error.h>
#include <libkern/crypto/aes.h>
#include <libkern/crypto/aesxts.h>
#include <string.h>
#include "vectors.h"
extern const struct ccmode_ecb xnul_aes_ecb_enc,xnul_aes_ecb_dec;
extern const struct ccmode_cbc xnul_aes_cbc_enc,xnul_aes_cbc_dec;
extern const struct ccmode_ctr xnul_aes_ctr;
extern const struct ccmode_xts xnul_aes_xts_enc,xnul_aes_xts_dec;
#define CHECK(e) do{if(!(e))return -__LINE__;count++;}while(0)
#define EQ(a,b,n) (!memcmp(a,b,n))
struct guarded { unsigned char before[16]; _Alignas(16) unsigned char ctx[1152]; unsigned char after[16]; };
static void reset(struct guarded *g){memset(g,0xa5,sizeof(*g));}
static int guard(struct guarded *g,size_t n) {
 for(size_t i=0;i<16;i++)if(g->before[i]!=0xa5||g->after[i]!=0xa5)return 0;
 for(size_t i=n;i<sizeof(g->ctx);i++)if(g->ctx[i]!=0xa5)return 0;
 return 1;
}
__attribute__((noinline)) int xnul_ct64_aes_abi_kat(void){
 int count=0;struct guarded g,h;unsigned char out[66],back[66],iv[16],saved[1152],ff[16];
 const unsigned char *ecb[]={v_ecb128,v_ecb192,v_ecb256},*cbc[]={v_cbc128,v_cbc192,v_cbc256},*ctr[]={v_ctr128,v_ctr192,v_ctr256};
 CHECK(xnul_aes_cbc_enc.size<=sizeof(aes_encrypt_ctx)&&xnul_aes_cbc_dec.size<=sizeof(aes_decrypt_ctx));
 CHECK(xnul_aes_xts_enc.size<=sizeof(((symmetric_xts*)0)->enc));
 for(unsigned i=0;i<3;i++){
  size_t len=16+8*i;reset(&g);reset(&h);
  ccecb_ctx *e=(void*)g.ctx,*d=(void*)h.ctx;
  CHECK(!ccecb_init(&xnul_aes_ecb_enc,e,len,v_key));
  CHECK(!ccecb_init(&xnul_aes_ecb_dec,d,len,v_key));
  memset(out,0xa5,sizeof(out));memset(back,0xa5,sizeof(back));
  CHECK(!ccecb_update(&xnul_aes_ecb_enc,e,4,v_msg,out+1)&&EQ(out+1,ecb[i],64));
  CHECK(!ccecb_update(&xnul_aes_ecb_dec,d,4,out+1,back+1)&&EQ(back+1,v_msg,64));
  CHECK(out[0]==0xa5&&out[65]==0xa5&&back[0]==0xa5&&back[65]==0xa5);
  CHECK(!ccecb_update(&xnul_aes_ecb_enc,e,0,NULL,NULL));
  CHECK(!ccecb_update(&xnul_aes_ecb_enc,e,4,back+1,back+1)&&EQ(back+1,ecb[i],64));
  CHECK(!ccecb_update(&xnul_aes_ecb_dec,d,4,back+1,back+1)&&EQ(back+1,v_msg,64));
  CHECK(ccecb_update(&xnul_aes_ecb_enc,e,1,back,back+1)==CCERR_PARAMETER);
  CHECK(ccecb_update(&xnul_aes_ecb_enc,e,SIZE_MAX/16+1,v_msg,out)==CCERR_PARAMETER);
  CHECK(guard(&g,xnul_aes_ecb_enc.size)&&guard(&h,xnul_aes_ecb_dec.size));
  reset(&g);reset(&h);cccbc_ctx *ce=(void*)g.ctx,*cd=(void*)h.ctx;
  CHECK(!cccbc_init(&xnul_aes_cbc_enc,ce,len,v_key)&&!cccbc_init(&xnul_aes_cbc_dec,cd,len,v_key));
  memcpy(iv,v_iv,16);
  CHECK(!cccbc_update(&xnul_aes_cbc_enc,ce,(void*)iv,1,v_msg,out));
  CHECK(!cccbc_update(&xnul_aes_cbc_enc,ce,(void*)iv,3,v_msg+16,out+16)&&EQ(out,cbc[i],64));
  CHECK(EQ(iv,cbc[i]+48,16));
  memcpy(iv,v_iv,16);
  CHECK(!cccbc_update(&xnul_aes_cbc_dec,cd,(void*)iv,2,out,out));
  CHECK(!cccbc_update(&xnul_aes_cbc_dec,cd,(void*)iv,2,out+32,out+32)&&EQ(out,v_msg,64));
  CHECK(EQ(iv,cbc[i]+48,16));
  CHECK(guard(&g,xnul_aes_cbc_enc.size)&&guard(&h,xnul_aes_cbc_dec.size));
  reset(&g);ccctr_ctx *c=(void*)g.ctx;
  CHECK(!ccctr_init(&xnul_aes_ctr,c,len,v_key,v_iv));
  CHECK(!ccctr_update(&xnul_aes_ctr,c,1,v_msg,out));
  CHECK(!ccctr_update(&xnul_aes_ctr,c,15,v_msg+1,out+1));
  CHECK(!ccctr_update(&xnul_aes_ctr,c,17,v_msg+16,out+16));
  CHECK(!ccctr_update(&xnul_aes_ctr,c,31,v_msg+33,out+33)&&EQ(out,ctr[i],64));
  CHECK(!xnul_aes_ctr.setctr(&xnul_aes_ctr,c,v_iv));
  CHECK(!ccctr_update(&xnul_aes_ctr,c,64,out,out)&&EQ(out,v_msg,64));
  CHECK(guard(&g,xnul_aes_ctr.size));
 }
 reset(&g);ccecb_ctx *e=(void*)g.ctx;
 CHECK(ccecb_init(&xnul_aes_ecb_enc,e,17,v_key)==CCERR_PARAMETER);
 CHECK(ccecb_update(&xnul_aes_ecb_enc,e,1,v_msg,out)==CCERR_PARAMETER&&guard(&g,xnul_aes_ecb_enc.size));
 reset(&g);ccctr_ctx *c=(void*)g.ctx;memset(ff,255,16);memset(out,0xa5,sizeof(out));
 CHECK(!ccctr_init(&xnul_aes_ctr,c,32,v_key,ff));memcpy(saved,g.ctx,xnul_aes_ctr.size);
 CHECK(ccctr_update(&xnul_aes_ctr,c,17,v_msg,out)==CCERR_OVERFLOW&&EQ(saved,g.ctx,xnul_aes_ctr.size));
 CHECK(out[0]==0xa5&&out[16]==0xa5);
 CHECK(!ccctr_update(&xnul_aes_ctr,c,1,v_msg,out));
 CHECK(!ccctr_update(&xnul_aes_ctr,c,15,v_msg+1,out+1)&&EQ(out,v_ctr_last,16));
 CHECK(ccctr_update(&xnul_aes_ctr,c,1,v_msg,out+16)==CCERR_OVERFLOW&&out[16]==0xa5);
 memset(iv,0,16);iv[12]=iv[13]=iv[14]=255;iv[15]=254;
 CHECK(!xnul_aes_ctr.setctr(&xnul_aes_ctr,c,iv));
 CHECK(!ccctr_update(&xnul_aes_ctr,c,64,v_msg,out)&&EQ(out,v_ctr_carry,64));
 for(unsigned i=0;i<2;i++){
  size_t len=16+16*i;const unsigned char *key=i?v_key64:v_key,*expected=i?v_xts256:v_xts;
  reset(&g);reset(&h);ccxts_ctx *x=(void*)g.ctx;ccxts_tweak *t=(void*)h.ctx;
  CHECK(!ccxts_init(&xnul_aes_xts_enc,x,len,key,key+len));
  CHECK(!ccxts_set_tweak(&xnul_aes_xts_enc,x,t,v_iv));
  CHECK(ccxts_update(&xnul_aes_xts_enc,x,t,1,v_msg,out));
  CHECK(ccxts_update(&xnul_aes_xts_enc,x,t,3,v_msg+16,out+16)&&EQ(out,expected,64));
  CHECK(guard(&g,xnul_aes_xts_enc.size)&&guard(&h,xnul_aes_xts_enc.tweak_size));
  CHECK(!ccxts_init(&xnul_aes_xts_dec,x,len,key,key+len));
  CHECK(!ccxts_set_tweak(&xnul_aes_xts_dec,x,t,v_iv));
  CHECK(ccxts_update(&xnul_aes_xts_dec,x,t,2,out,out));
  CHECK(ccxts_update(&xnul_aes_xts_dec,x,t,2,out+32,out+32)&&EQ(out,v_msg,64));
  memcpy(saved,h.ctx,xnul_aes_xts_dec.tweak_size);
  CHECK(!ccxts_update(&xnul_aes_xts_dec,x,t,(1u<<20),v_msg,out)&&EQ(saved,h.ctx,xnul_aes_xts_dec.tweak_size));
  CHECK(ccxts_init(&xnul_aes_xts_enc,x,len,key,key)==CCERR_PARAMETER);
  CHECK(!ccxts_update(&xnul_aes_xts_enc,x,t,1,v_msg,out));
 }
 return count;
}
