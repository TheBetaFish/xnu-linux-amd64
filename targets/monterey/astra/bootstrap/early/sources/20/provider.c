/* Standalone UP research provider. Not a production crypto implementation.
 * No hosted use or external kext ABI qualification. */
#include <libkern/crypto/register_crypto.h>
#include <libkern/crypto/crypto_internal.h>
#include <libkern/crypto/aes.h>
#include <libkern/crypto/aesxts.h>
#include <corecrypto/cc_error.h>
#include <corecrypto/ccsha2.h>
#include <kern/debug.h>
#include <string.h>
extern const struct ccdigest_info xnul_md5_di,xnul_sha1_di,xnul_sha384_di,xnul_sha512_di;
extern void xnul_ccdigest_final(const struct ccdigest_info*,ccdigest_ctx_t,void*);
extern void xnul_ccdigest(const struct ccdigest_info*,size_t,const void*,void*);
#define DECL(n) extern const struct ccmode_ecb xnul_##n##_ecb_enc,xnul_##n##_ecb_dec;extern const struct ccmode_cbc xnul_##n##_cbc_enc,xnul_##n##_cbc_dec;
DECL(aes)
DECL(des)
DECL(tdes)
extern const struct ccmode_ctr xnul_aes_ctr;
extern const struct ccmode_xts xnul_aes_xts_enc,xnul_aes_xts_dec;
extern const struct ccmode_gcm xnul_gcm_enc,xnul_gcm_dec;
extern int xnul_gcm_init_with_iv(const struct ccmode_gcm*,ccgcm_ctx*,size_t,const void*,const void*);
extern int xnul_gcm_inc_iv(const struct ccmode_gcm*,ccgcm_ctx*,void*);
extern const struct ccchacha20poly1305_fns xnul_cp_fns;
extern int xnul_des_key_is_weak(void*,unsigned long);
extern void xnul_des_key_set_odd_parity(void*,unsigned long);
extern size_t xnul_cts3_encrypt(const struct ccmode_cbc*,cccbc_ctx*,cccbc_iv*,size_t,const void*,void*);
extern size_t xnul_cts3_decrypt(const struct ccmode_cbc*,cccbc_ctx*,cccbc_iv*,size_t,const void*,void*);
extern struct ccrng_state *xnul_ccrng(int*);
extern int xnul_rsa_make_pub(ccrsa_pub_ctx_t,size_t,const uint8_t*,size_t,const uint8_t*);
extern int xnul_rsa_verify(ccrsa_pub_ctx_t,const uint8_t*,size_t,const uint8_t*,size_t,const uint8_t*,bool*);
/* Exact original 40-slot structure. The original registration ABI is nonconst;
 * SECURITY_READ_ONLY_LATE protects the table after lockdown. */
#include <libkern/section_keywords.h>
SECURITY_READ_ONLY_LATE(struct crypto_functions) xnul_crypto_table={
 .ccdigest_init_fn=ccdigest_init,.ccdigest_update_fn=ccdigest_update,.ccdigest_final_fn=xnul_ccdigest_final,.ccdigest_fn=xnul_ccdigest,
 .ccmd5_di=&xnul_md5_di,.ccsha1_di=&xnul_sha1_di,.ccsha256_di=&ccsha256_ltc_di,.ccsha384_di=&xnul_sha384_di,.ccsha512_di=&xnul_sha512_di,
 .cchmac_init_fn=cchmac_init,.cchmac_update_fn=cchmac_update,.cchmac_final_fn=cchmac_final,.cchmac_fn=cchmac,
 .ccaes_ecb_encrypt=&xnul_aes_ecb_enc,.ccaes_ecb_decrypt=&xnul_aes_ecb_dec,.ccaes_cbc_encrypt=&xnul_aes_cbc_enc,.ccaes_cbc_decrypt=&xnul_aes_cbc_dec,
 .ccaes_ctr_crypt=&xnul_aes_ctr,.ccaes_xts_encrypt=&xnul_aes_xts_enc,.ccaes_xts_decrypt=&xnul_aes_xts_dec,.ccaes_gcm_encrypt=&xnul_gcm_enc,.ccaes_gcm_decrypt=&xnul_gcm_dec,
 .ccgcm_init_with_iv_fn=xnul_gcm_init_with_iv,.ccgcm_inc_iv_fn=xnul_gcm_inc_iv,.ccchacha20poly1305_fns=&xnul_cp_fns,
 .ccdes_ecb_encrypt=&xnul_des_ecb_enc,.ccdes_ecb_decrypt=&xnul_des_ecb_dec,.ccdes_cbc_encrypt=&xnul_des_cbc_enc,.ccdes_cbc_decrypt=&xnul_des_cbc_dec,
 .cctdes_ecb_encrypt=&xnul_tdes_ecb_enc,.cctdes_ecb_decrypt=&xnul_tdes_ecb_dec,.cctdes_cbc_encrypt=&xnul_tdes_cbc_enc,.cctdes_cbc_decrypt=&xnul_tdes_cbc_dec,
 .ccdes_key_is_weak_fn=xnul_des_key_is_weak,.ccdes_key_set_odd_parity_fn=xnul_des_key_set_odd_parity,
 .ccpad_cts3_encrypt_fn=xnul_cts3_encrypt,.ccpad_cts3_decrypt_fn=xnul_cts3_decrypt,.ccrng_fn=xnul_ccrng,.ccrsa_make_pub_fn=xnul_rsa_make_pub,.ccrsa_verify_pkcs1v15_fn=xnul_rsa_verify
};
_Static_assert(sizeof(struct crypto_functions)==40*sizeof(void*),"crypto ABI");
extern int xnul_mbed_primitive_kat(void),xnul_digest_abi_kat(void),xnul_ct64_aes_abi_kat(void),xnul_gcm_abi_kat(void),xnul_des_abi_kat(void),xnul_cts_kat(void),xnul_cp_kat(void),xnul_rng_kat(void),xnul_rsa_kat(void);
/* Independent standard SHA256("abc") fixture, volatile read for reproducible
 * diagnostic debugger corruption of the expected byte only. */
const volatile unsigned char xnul_post_expected[32]={
 0xba,0x78,0x16,0xbf,0x8f,0x01,0xcf,0xea,0x41,0x41,0x40,0xde,0x5d,0xae,0x22,0x23,
 0xb0,0x03,0x61,0xa3,0x96,0x17,0x7a,0x9c,0xb4,0x10,0xff,0x61,0xf2,0x00,0x15,0xad};
__attribute__((noinline)) int xnul_crypto_post(void){
 if(g_crypto_funcs)return CCERR_PARAMETER;
 unsigned char hash[32],expect[32];
 for(unsigned i=0;i<32;i++)expect[i]=xnul_post_expected[i];
 xnul_crypto_table.ccdigest_fn(xnul_crypto_table.ccsha256_di,3,"abc",hash);
 int bad=cc_cmp_safe(32,hash,expect);cc_clear(32,hash);cc_clear(32,expect);
 if(bad)return CCERR_INTEGRITY;
 if(xnul_mbed_primitive_kat()!=14||xnul_digest_abi_kat()!=225||xnul_ct64_aes_abi_kat()!=117||
    xnul_gcm_abi_kat()!=994||xnul_des_abi_kat()!=113||xnul_cts_kat()!=43||xnul_cp_kat()!=22||
    xnul_rng_kat()!=7||xnul_rsa_kat()!=22)return CCERR_INTEGRITY;
 return 1558;
}
__attribute__((noinline)) void xnul_crypto_bootstrap(void){
 if(xnul_crypto_post()!=1558)panic("XNUL crypto POST rejected");
 if(register_crypto_functions(&xnul_crypto_table)!=0)panic("XNUL crypto register rejected");
}
/* Exercise legacy wrappers only after table publication. */
__attribute__((noinline)) int xnul_crypto_wrapper_kat(void){
 static const unsigned char key[16]={0},in[16]={0},expected[16]={0x66,0xe9,0x4b,0xd4,0xef,0x8a,0x2c,0x3b,0x88,0x4c,0xfa,0x59,0xca,0x34,0x2b,0x2e};
 unsigned char out[16],back[16],second[16]={1};
 aes_encrypt_ctx e; aes_decrypt_ctx d; symmetric_xts xts;
 int count=0;
 if(aes_encrypt_key128(key,&e)||aes_encrypt(in,out,&e)||memcmp(out,expected,16))return -1;count++;
 if(aes_decrypt_key128(key,&d)||aes_decrypt(out,back,&d)||memcmp(back,in,16))return -2;count++;
 if(xts_start(0,NULL,key,16,second,16,0,0,&xts))return -3;count++;
 if(xts_encrypt(in,16,out,key,&xts)||xts_decrypt(out,16,back,key,&xts)||memcmp(back,in,16))return -4;count++;
 if(!xts_encrypt(in,(1UL<<20)*16+16,out,key,&xts))return -5;count++;
 if(!xts_decrypt(in,(1UL<<20)*16+16,out,key,&xts))return -6;count++;
 xts_done(&xts);cc_clear(sizeof(e),&e);cc_clear(sizeof(d),&d);return count;
}
