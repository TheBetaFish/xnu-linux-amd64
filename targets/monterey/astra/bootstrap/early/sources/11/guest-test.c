#include "port.h"
#include "nist_hash_drbg.h"
int xnul_netbsd_guest_kat(void)
{
    struct nist_hash_drbg d;
    uint8_t e[32]={1}, nonce[16]={2}, out[256], saved[256];
    if (nist_hash_drbg_initialize()) return 1;
    if (nist_hash_drbg_instantiate(&d,e,sizeof(e),nonce,sizeof(nonce),0,0)) return 2;
    if (nist_hash_drbg_generate(&d,out,sizeof(out),0,0)) return 3;
    memcpy(saved,out,sizeof(out));
    d.reseed_counter=NIST_HASH_DRBG_RESEED_INTERVAL+1u;
    if(nist_hash_drbg_generate(&d,out,sizeof(out),0,0)!=1 || memcmp(out,saved,sizeof(out))) return 4;
    if(nist_hash_drbg_reseed(&d,e,sizeof(e),0,0) || d.reseed_counter!=1) return 5;
    if(nist_hash_drbg_generate(&d,out,sizeof(out),0,0) || !memcmp(out,saved,sizeof(out))) return 6;
    memcpy(saved,out,sizeof(out));
    if(nist_hash_drbg_destroy(&d)) return 7;
    if(nist_hash_drbg_generate(&d,out,sizeof(out),0,0)!=1 || memcmp(out,saved,sizeof(out))) return 8;
    return 32;
}
