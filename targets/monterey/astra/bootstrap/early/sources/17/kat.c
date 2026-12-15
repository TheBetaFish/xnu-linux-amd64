#include <corecrypto/ccmode.h>
#include <corecrypto/cc_error.h>
#include <string.h>
#include "vectors.h"
extern const struct ccmode_gcm xnul_gcm_enc,xnul_gcm_dec;
extern int xnul_gcm_init_with_iv(const struct ccmode_gcm*,ccgcm_ctx*,size_t,const void*,const void*);
extern int xnul_gcm_inc_iv(const struct ccmode_gcm*,ccgcm_ctx*,void*);
#define CHECK(x) do{if(!(x))return -__LINE__;count++;}while(0)
#define EQ(a,b,n) (!memcmp(a,b,n))
struct guarded {unsigned char before[16];_Alignas(16) unsigned char ctx[1024];unsigned char after[16];};
static int guard(const struct guarded *g,size_t size){
 for(size_t i=0;i<16;i++)if(g->before[i]!=0xa5||g->after[i]!=0xa5)return 0;
 for(size_t i=size;i<sizeof(g->ctx);i++)if(g->ctx[i]!=0xa5)return 0;
 return 1;
}
static int aad_split(const struct ccmode_gcm *m,ccgcm_ctx *s,size_t n){
 size_t a=n>3?3:n;
 int r=ccgcm_aad(m,s,a,v_aad);if(r)return r;
 return ccgcm_aad(m,s,n-a,v_aad+a);
}
static int text_split(const struct ccmode_gcm *m,ccgcm_ctx *s,size_t n,const unsigned char *a,unsigned char *b){
 size_t p=n>7?7:n;
 int r=ccgcm_update(m,s,p,a,b);if(r)return r;
 size_t q=n-p>13?13:n-p;
 r=ccgcm_update(m,s,q,a+p,b+p);if(r)return r;
 return ccgcm_update(m,s,n-p-q,a+p+q,b+p+q);
}
__attribute__((noinline)) int xnul_gcm_abi_kat(void){
 int count=0;struct guarded g;ccgcm_ctx *s=(void*)g.ctx;
 const struct ccmode_gcm *e=&xnul_gcm_enc,*d=&xnul_gcm_dec;
 unsigned char out[66],tag[16],iv[12],old[1024];
 CHECK(e->size==d->size&&e->size<=sizeof(g.ctx));
 for(size_t i=0;i<sizeof(cases)/sizeof(cases[0]);i++){
  const struct fixture *v=&cases[i];memset(&g,0xa5,sizeof(g));memset(out,0xa5,sizeof(out));
  CHECK(!ccgcm_init(e,s,v->key,v_key));
  CHECK(!ccgcm_set_iv(e,s,v->iv,v_iv));
  CHECK(!aad_split(e,s,v->aad));
  CHECK(!text_split(e,s,v->msg,v_msg,out+1)&&EQ(out+1,v->ct,v->msg));
  CHECK(!ccgcm_finalize(e,s,16,tag)&&EQ(tag,v->tag,16));
  CHECK(out[0]==0xa5&&out[v->msg+1]==0xa5&&guard(&g,e->size));
  CHECK(ccgcm_finalize(e,s,16,tag)==CCERR_PARAMETER);
  CHECK(!ccgcm_init(d,s,v->key,v_key));
  CHECK(!ccgcm_set_iv(d,s,v->iv,v_iv)&&!aad_split(d,s,v->aad));
  CHECK(!text_split(d,s,v->msg,out+1,out+1)&&EQ(out+1,v_msg,v->msg));
  memcpy(tag,v->tag,16);
  CHECK(!ccgcm_finalize(d,s,16,tag)&&EQ(tag,v->tag,16));
  CHECK(!ccgcm_reset(d,s)&&!ccgcm_set_iv(d,s,v->iv,v_iv)&&!aad_split(d,s,v->aad));
  CHECK(!text_split(d,s,v->msg,v->ct,out+1));
  memcpy(tag,v->tag,16);tag[0]^=1;
  CHECK(ccgcm_finalize(d,s,16,tag)==CCERR_INTEGRITY&&EQ(tag,v->tag,16));
  CHECK(ccgcm_update(d,s,1,v_msg,out)==CCERR_PARAMETER&&guard(&g,d->size));
 }
 memset(&g,0xa5,sizeof(g));memset(out,0xa5,sizeof(out));
 CHECK(!ccgcm_init(e,s,32,v_key));
 CHECK(ccgcm_aad(e,s,1,v_aad)==CCERR_PARAMETER);
 CHECK(ccgcm_update(e,s,1,v_msg,out)==CCERR_PARAMETER);
 CHECK(ccgcm_set_iv(e,s,0,NULL)==CCERR_PARAMETER);
 CHECK(xnul_gcm_inc_iv(e,s,iv)==CCERR_PARAMETER);
 CHECK(!ccgcm_set_iv(e,s,12,v_iv));
 memcpy(old,g.ctx,e->size);
 CHECK(ccgcm_set_iv(e,s,12,v_iv)==CCERR_PARAMETER&&EQ(old,g.ctx,e->size));
 CHECK(ccgcm_aad(e,s,UINT64_MAX/8+1,v_aad)==CCERR_PARAMETER&&EQ(old,g.ctx,e->size));
 CHECK(ccgcm_update(e,s,CCGCM_TEXT_MAX_NBYTES+1,v_msg,out)==CCERR_PARAMETER&&EQ(old,g.ctx,e->size));
 CHECK(ccgcm_update(e,s,16,out,out+1)==CCERR_PARAMETER&&EQ(old,g.ctx,e->size));
 CHECK(ccgcm_finalize(e,s,0,tag)==CCERR_PARAMETER&&EQ(old,g.ctx,e->size));
 CHECK(!ccgcm_update(e,s,1,v_msg,out));
 CHECK(ccgcm_aad(e,s,1,v_aad)==CCERR_PARAMETER);
 CHECK(!ccgcm_reset(e,s));
 CHECK(!xnul_gcm_init_with_iv(e,s,32,v_key,v_managed1));
 CHECK(ccgcm_set_iv(e,s,12,v_iv)==CCERR_PARAMETER);
 CHECK(xnul_gcm_inc_iv(e,s,iv)==CCERR_PARAMETER);
 CHECK(!aad_split(e,s,17)&&!text_split(e,s,31,v_msg,out)&&EQ(out,v_managed1_ct,31));
 CHECK(!ccgcm_finalize(e,s,16,tag)&&EQ(tag,v_managed1_tag,16));
 CHECK(xnul_gcm_inc_iv(e,s,iv)==CCERR_PARAMETER);
 CHECK(!ccgcm_reset(e,s)&&!xnul_gcm_inc_iv(e,s,iv)&&EQ(iv,v_managed2,12));
 CHECK(!aad_split(e,s,17)&&!text_split(e,s,31,v_msg,out)&&EQ(out,v_managed2_ct,31));
 CHECK(!ccgcm_finalize(e,s,16,tag)&&EQ(tag,v_managed2_tag,16));
 memset(iv,255,12);
 CHECK(!xnul_gcm_init_with_iv(e,s,32,v_key,iv)&&!ccgcm_reset(e,s));
 memcpy(old,g.ctx,e->size);memset(iv,0xa5,12);
 CHECK(xnul_gcm_inc_iv(e,s,iv)==CCERR_OVERFLOW&&EQ(old,g.ctx,e->size));
 CHECK(iv[0]==0xa5&&iv[11]==0xa5);
 const size_t tags[]={4,8,12,13,14,15,16};
 for(size_t j=0;j<sizeof(tags)/sizeof(tags[0]);j++){
  const struct fixture *v=&cases[62];size_t n=tags[j];
  CHECK(!ccgcm_init(e,s,v->key,v_key)&&!ccgcm_set_iv(e,s,v->iv,v_iv));
  CHECK(!aad_split(e,s,v->aad)&&!text_split(e,s,v->msg,v_msg,out+1));
  memset(tag,0xa5,16);
  CHECK(!ccgcm_finalize(e,s,n,tag)&&EQ(tag,v->tag,n)&&(n==16||tag[n]==0xa5));
 }
 CHECK(guard(&g,e->size));
 return count;
}
