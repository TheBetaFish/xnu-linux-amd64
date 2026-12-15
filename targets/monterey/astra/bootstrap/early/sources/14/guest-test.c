#include <string.h>
#include "mbedtls/aes.h"
#include "mbedtls/des.h"
#include "mbedtls/md5.h"
#include "mbedtls/sha1.h"
#include "mbedtls/sha256.h"
#include "mbedtls/sha512.h"
#include "mbedtls/gcm.h"
#include "mbedtls/chachapoly.h"
#include "vectors.h"
#ifdef XNUL_MBED_HOST
#include <stdio.h>
#else
#include <corecrypto/cc.h>
void mbedtls_platform_zeroize(void *p,size_t n) { cc_clear(n,p); }
#endif
#define CHECK(e) do { if (!(e)) return -__LINE__; } while(0)
#define EQ(a,b,n) (memcmp((a),(b),(n))==0)
__attribute__((noinline)) int xnul_mbed_primitive_kat(void)
{
 unsigned char out[64],back[64],iv[16],stream[16]={0},tag[16];
 mbedtls_aes_context aes;
 const unsigned char *ecb[]={v_ecb128,v_ecb192,v_ecb256};
 mbedtls_aes_init(&aes);
 for(unsigned k=0;k<3;k++) {
  unsigned bits=128+64*k;
  CHECK(!mbedtls_aes_setkey_enc(&aes,v_key,bits));
  for(unsigned i=0;i<64;i+=16)CHECK(!mbedtls_aes_crypt_ecb(&aes,MBEDTLS_AES_ENCRYPT,v_msg+i,out+i));
  CHECK(EQ(out,ecb[k],64));
  CHECK(!mbedtls_aes_setkey_dec(&aes,v_key,bits));
  for(unsigned i=0;i<64;i+=16)CHECK(!mbedtls_aes_crypt_ecb(&aes,MBEDTLS_AES_DECRYPT,out+i,back+i));
  CHECK(EQ(back,v_msg,64));
 }
 CHECK(mbedtls_aes_setkey_enc(&aes,v_key,129)!=0);
 CHECK(!mbedtls_aes_setkey_enc(&aes,v_key,256));memcpy(iv,v_iv,16);
 CHECK(!mbedtls_aes_crypt_cbc(&aes,MBEDTLS_AES_ENCRYPT,64,iv,v_msg,out));CHECK(EQ(out,v_cbc,64));CHECK(EQ(iv,out+48,16));
 CHECK(!mbedtls_aes_setkey_dec(&aes,v_key,256));memcpy(iv,v_iv,16);
 CHECK(!mbedtls_aes_crypt_cbc(&aes,MBEDTLS_AES_DECRYPT,64,iv,out,back));CHECK(EQ(back,v_msg,64));
 CHECK(mbedtls_aes_crypt_cbc(&aes,MBEDTLS_AES_DECRYPT,15,iv,out,back)!=0);
 CHECK(!mbedtls_aes_setkey_enc(&aes,v_key,256));memcpy(iv,v_iv,16);size_t off=0;
 CHECK(!mbedtls_aes_crypt_ctr(&aes,7,&off,iv,stream,v_msg,out));
 CHECK(!mbedtls_aes_crypt_ctr(&aes,57,&off,iv,stream,v_msg+7,out+7));CHECK(EQ(out,v_ctr,64));
 mbedtls_aes_free(&aes);
 mbedtls_aes_xts_context xts;mbedtls_aes_xts_init(&xts);
 CHECK(!mbedtls_aes_xts_setkey_enc(&xts,v_key,256));CHECK(!mbedtls_aes_crypt_xts(&xts,MBEDTLS_AES_ENCRYPT,64,v_iv,v_msg,out));CHECK(EQ(out,v_xts,64));
 CHECK(!mbedtls_aes_xts_setkey_dec(&xts,v_key,256));CHECK(!mbedtls_aes_crypt_xts(&xts,MBEDTLS_AES_DECRYPT,64,v_iv,out,back));CHECK(EQ(back,v_msg,64));mbedtls_aes_xts_free(&xts);
 mbedtls_des3_context des;mbedtls_des3_init(&des);memcpy(iv,v_iv,8);
 CHECK(!mbedtls_des3_set3key_enc(&des,v_key));CHECK(!mbedtls_des3_crypt_cbc(&des,MBEDTLS_DES_ENCRYPT,64,iv,v_msg,out));CHECK(EQ(out,v_des3,64));
 CHECK(!mbedtls_des3_set3key_dec(&des,v_key));memcpy(iv,v_iv,8);CHECK(!mbedtls_des3_crypt_cbc(&des,MBEDTLS_DES_DECRYPT,64,iv,out,back));CHECK(EQ(back,v_msg,64));mbedtls_des3_free(&des);
 CHECK(!mbedtls_md5(v_msg,64,out)&&EQ(out,v_md5,16));
 CHECK(!mbedtls_sha1(v_msg,64,out)&&EQ(out,v_sha1,20));
 CHECK(!mbedtls_sha256(v_msg,64,out,0)&&EQ(out,v_sha256,32));
 CHECK(!mbedtls_sha512(v_msg,64,out,1)&&EQ(out,v_sha384,48));
 CHECK(!mbedtls_sha512(v_msg,64,out,0)&&EQ(out,v_sha512,64));
 mbedtls_gcm_context gcm;mbedtls_gcm_init(&gcm);
 CHECK(!mbedtls_gcm_setkey(&gcm,MBEDTLS_CIPHER_ID_AES,v_key,256));
 CHECK(!mbedtls_gcm_crypt_and_tag(&gcm,MBEDTLS_GCM_ENCRYPT,64,v_nonce,12,v_aad,sizeof(v_aad),v_msg,out,16,tag));
 CHECK(EQ(out,v_gcm,64)&&EQ(tag,v_gcm_tag,16));
 CHECK(!mbedtls_gcm_auth_decrypt(&gcm,64,v_nonce,12,v_aad,sizeof(v_aad),tag,16,out,back));CHECK(EQ(back,v_msg,64));
 tag[0]^=1;CHECK(mbedtls_gcm_auth_decrypt(&gcm,64,v_nonce,12,v_aad,sizeof(v_aad),tag,16,out,back)==MBEDTLS_ERR_GCM_AUTH_FAILED);mbedtls_gcm_free(&gcm);
 mbedtls_chachapoly_context cp;mbedtls_chachapoly_init(&cp);CHECK(!mbedtls_chachapoly_setkey(&cp,v_key));
 CHECK(!mbedtls_chachapoly_encrypt_and_tag(&cp,64,v_nonce,v_aad,sizeof(v_aad),v_msg,out,tag));CHECK(EQ(out,v_chacha,64)&&EQ(tag,v_chacha_tag,16));
 CHECK(!mbedtls_chachapoly_auth_decrypt(&cp,64,v_nonce,v_aad,sizeof(v_aad),tag,out,back));CHECK(EQ(back,v_msg,64));
 tag[0]^=1;CHECK(mbedtls_chachapoly_auth_decrypt(&cp,64,v_nonce,v_aad,sizeof(v_aad),tag,out,back)==MBEDTLS_ERR_CHACHAPOLY_AUTH_FAILED);mbedtls_chachapoly_free(&cp);
 return 14;
}
#ifdef XNUL_MBED_HOST
int main(void){int r=xnul_mbed_primitive_kat();printf("KAT return %d\n",r);return r==14?0:1;}
#endif
