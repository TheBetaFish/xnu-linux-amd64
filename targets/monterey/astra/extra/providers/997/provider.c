/* Experimental single-BSP provider. No production security or SMP claim. */
#include <kern/locks.h>
#include <kern/cpu_number.h>
#include <machine/machine_routines.h>
#include <pexpert/pexpert.h>
#include <pexpert/i386/boot.h>
#include <prng/random.h>
#include <corecrypto/cc.h>
#include <kern/debug.h>
#include "nist_hash_drbg.h"

extern unsigned int max_cpus_from_firmware;
struct xnul_prng {
    struct cckprng_ctx abi; /* Real ABI object, private state follows it. */
    struct nist_hash_drbg drbg;
    cckprng_getentropy entropy;
    void *entropy_arg;
    unsigned initialized, generator_ready;
    unsigned generation_calls, refresh_calls, trusted_reseeds, external_mixes;
};
static struct xnul_prng provider;
static struct xnul_prng *
state(struct cckprng_ctx *ctx)
{
    if (ctx != &provider.abi || cpu_number() != 0)
        panic("xnul PRNG: unsupported context or CPU");
    return &provider;
}

static void
init_legacy(struct cckprng_ctx *ctx, unsigned max_ngens,
    size_t eb_len, const void *eb, const uint32_t *samples,
    size_t seed_len, const void *seed, size_t nonce_len, const void *nonce)
{
    (void)ctx; (void)max_ngens; (void)eb_len; (void)eb; (void)samples;
    (void)seed_len; (void)seed; (void)nonce_len; (void)nonce;
    panic("xnul PRNG: legacy entropy-buffer API unsupported");
}

static void
init_with_entropy(struct cckprng_ctx *ctx, unsigned max_ngens,
    size_t seed_len, const void *seed, size_t nonce_len, const void *nonce,
    cckprng_getentropy getentropy, void *arg)
{
    struct xnul_prng *s=state(ctx);
    static const char personal[]="XNULINUX NetBSD Hash_DRBG BSP v1";
    if (s->initialized || !max_ngens || seed_len!=32 || !seed ||
        nonce_len!=8 || !nonce || !getentropy || ml_get_interrupts_enabled())
        panic("xnul PRNG: invalid initialization");
    const unsigned char *p=seed;
    unsigned nonzero=0;
    for (size_t i=0;i<seed_len;i++) nonzero|=p[i];
    if (!nonzero) panic("xnul PRNG: empty bootseed");
    if (nist_hash_drbg_instantiate(&s->drbg,seed,seed_len,nonce,nonce_len,
        personal,sizeof(personal)-1)) panic("xnul PRNG: instantiate");
    s->entropy=getentropy;
    s->entropy_arg=arg;
    s->initialized=1;
}

static void
initgen(struct cckprng_ctx *ctx,unsigned idx)
{
    struct xnul_prng *s=state(ctx);
    if (!s->initialized || s->generator_ready || idx!=0)
        panic("xnul PRNG: unsupported generator");
    s->generator_ready=1;
}

static void
generate(struct cckprng_ctx *ctx,unsigned idx,size_t len,void *out)
{
    struct xnul_prng *s=state(ctx);
    if (idx!=0 || !s->generator_ready || len>CCKPRNG_GENERATE_MAX_NBYTES ||
        (!out && len)) panic("xnul PRNG: invalid generate");
    if (!len) return;
    boolean_t old=ml_set_interrupts_enabled(FALSE);
    int rc=nist_hash_drbg_generate(&s->drbg,out,len,NULL,0);
    if (!rc) s->generation_calls++;
    ml_set_interrupts_enabled(old);
    if (rc) panic("xnul PRNG: trusted reseed required");
}

/* External input is mixed but does not renew the trusted reseed budget. */
static void
reseed(struct cckprng_ctx *ctx,size_t len,const void *seed)
{
    struct xnul_prng *s=state(ctx);
    if (!s->generator_ready || len!=32 || !seed)
        panic("xnul PRNG: invalid external mix");
    boolean_t old=ml_set_interrupts_enabled(FALSE);
    unsigned counter=s->drbg.reseed_counter;
    int rc=nist_hash_drbg_reseed(&s->drbg,seed,len,NULL,0);
    s->drbg.reseed_counter=counter;
    if (!rc) s->external_mixes++;
    ml_set_interrupts_enabled(old);
    if (rc) panic("xnul PRNG: external mix failed");
}

/* Entropy collection takes its own mutex. Never call it inside the
 * IRQ-masked state mutation region. UP only, no NMI caller support.
 */
static void
refresh(struct cckprng_ctx *ctx)
{
    struct xnul_prng *s=state(ctx);
    if (!s->generator_ready) panic("xnul PRNG: refresh before init");
    if (!ml_get_interrupts_enabled() || ml_at_interrupt_context()) return;
    unsigned char seed[32];
    size_t len=sizeof(seed);
    int32_t n=s->entropy(&len,seed,s->entropy_arg);
    if (n<0 || (n==0 && len!=0) || (n>0 && (n<256 || len!=sizeof(seed)))) {
        cc_clear(sizeof(seed),seed);
        panic("xnul PRNG: entropy health/contract failure");
    }
    boolean_t old=ml_set_interrupts_enabled(FALSE);
    s->refresh_calls++;
    int rc=0;
    if (n>0) {
        rc=nist_hash_drbg_reseed(&s->drbg,seed,len,NULL,0);
        if (!rc) s->trusted_reseeds++;
    }
    cc_clear(sizeof(seed),seed);
    ml_set_interrupts_enabled(old);
    if (rc) panic("xnul PRNG: trusted reseed failed");
}
static const struct cckprng_funcs callbacks={
    .init=init_legacy,.initgen=initgen,.reseed=reseed,.refresh=refresh,
    .generate=generate,.init_with_getentropy=init_with_entropy,
};
void
xnul_prng_bootstrap(void)
{
    const boot_args *args=PE_state.bootArgs;
    if (!args || (args->efiMode!=0 && args->efiMode!=64) || max_cpus_from_firmware!=1 ||
        cpu_number()!=0 || ml_get_interrupts_enabled())
        panic("xnul PRNG: unsupported bootstrap");
    if (nist_hash_drbg_initialize()) panic("xnul PRNG: Hash_DRBG KAT failed");
    register_and_init_prng(&provider.abi,&callbacks);
}
