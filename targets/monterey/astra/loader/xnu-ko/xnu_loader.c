// SPDX-License-Identifier: APSL-2.0
/* XNULINUX modification, 2026-12-12. Use Linux inputs before synchronous Fusion submission.
 * XNULINUX modification, 2026-12-12. Pin this interval package to its
 * firmware before staging and register before explicit submission.
 * XNULINUX modification, 2026-12-12. Release the firmware at the last image consumer.
 * XNULINUX modification, 2026-12-12. Keep legacy service lifetimes in their callback backend.
 * XNULINUX modification, 2026-12-11. Validate boot placement before allocation and omit an unmeasured bus clock.
 * xnu.ko for x86_64 Monterey: one loader for Hosted (an existing Linux) and XNU Fusion (the dedicated Linux), using FKI for RAM and execution.
 *
 * The AFK loader's order (AFK-surf/xnulinux 583b9a1e xnu-ko/xnu_main.c: xnu_init, xnu_cleanup): FKI's version, the
 * configuration, Linux's random generator seeded, the host services and their files (linux64_services.c, P1), the
 * kernel payload from the firmware path, checked to be the kernel this module serves (xnu_payload.c); then XNU's
 * physical memory as its booter leaves it (xnu_boot.c): RAM from FKI (fki_contig_alloc; first the kernel's range,
 * sized for all RAM in interval mode, additional pieces only for legacy), the kernel staged into the kernel's range and slid to its
 * base with its local relocations, and the boot environment after it (boot_args, memory map, device tree, bootstrap
 * page tables); then the host services, which reach XNU's requests only through those ranges; then the run. Every
 * failure undoes what was done, in reverse; unloading does the same, and XNU's RAM is cleared before Linux gets it
 * back.
 *
 * Interval mode uses a synchronous, generation-bound submission. The loader
 * may stay resident across runs. No legacy callback owns a guest pointer.
 * Linux owns firmware and entropy. Allocation pins provider services until
 * detach and v2 holds its own reference through join. Only the worker dispatches a landed BSP request.
 * The legacy run is on fki.ko's execution backend (Beringia's world switch, fki-ko/x86_64/exec/; xnu_machine.c): the host
 * entry written to linux64_hook and beringia_hook, the host's PDPT entries in the bootstrap tables, the hosted
 * machine state (beringia_shared), and CPU 0 entering vstart with boot_entry in a thread of its own; init returns
 * while XNU runs. Unloading stops every hosted CPU and joins its thread before XNU's RAM goes back.
 * Owner authorization of 2026-12-10: candidate only; not loaded, not activated, not qualified.
 */
#include <linux/module.h>
#if defined(CONFIG_X86_FKI_INTERVAL) || defined(XNULINUX_HOSTED_V2)
#include <crypto/sha2.h>
#include "xnu_owned_input.h"
#include "xnu_vector_input.h"
#include "xnu_linux_input.h"
#else
typedef void *xnu_firmware_t;
#define xnu_image_get fki_blob_get
#define xnu_image_put fki_blob_put
#define xnu_random_wait fki_random_wait
#define xnu_random fki_random
#define xnu_log fki_log
#endif
/* XNULINUX modification, 2026-12-12. Limit the Fusion consumer to its FKI contract. */
#include "xnu_fki.h"
#include "xrt.h"
#include "linux64_services.h"
/* xnu_boot.h includes the payload declarations. */
#include "xnu_boot.h"
#include "xnu_machine.h"
#include <beringia/abi.h>
#include "../fki-ko/x86_64/fki_x86_exec_api.h"
#include <beringia/host.h>

#define L_EINVAL 22
#define L_EPROTO 71
#define L_EOPNOTSUPP 95

static char *image = "xnu/kernel-x86_64.macho";	/* under the firmware search path (/lib/firmware) */
module_param(image, charp, 0444);
MODULE_PARM_DESC(image, "The XNU kernel (x86_64 MH_EXECUTE), a name under the firmware search path");
static char *bootargs;
module_param(bootargs, charp, 0444);
MODULE_PARM_DESC(bootargs, "Complete XNU boot command line");
/* XNULINUX 2026-12-11. Only ram[0] has a generation and a lease. */
#if defined(CONFIG_X86_FKI_INTERVAL) || defined(XNULINUX_HOSTED_V2)
static int ram_mb = 256;
#else
static int ram_mb = 2048;
#endif
module_param(ram_mb, int, 0444);
MODULE_PARM_DESC(ram_mb, "XNU RAM in MiB (one exact loan on the interval provider)");
static int quiet_console = 1;
module_param(quiet_console, int, 0444);
MODULE_PARM_DESC(quiet_console, "Suppress repetitive ordinary linux64 log lines. Does not filter early BSP messages");
static char *hostdisk;
module_param(hostdisk, charp, 0444);
MODULE_PARM_DESC(hostdisk, "Host file behind XNU's md0 (memdev host mode), the early root");
static int hostdisk_rw;
module_param(hostdisk_rw, int, 0444);
static char *disk;
module_param(disk, charp, 0444);
MODULE_PARM_DESC(disk, "Host file behind XnuDisk, the system disk (read-write)");
static char *keystore;
module_param(keystore, charp, 0444);
static char *input_in;
module_param(input_in, charp, 0444);

static struct xnu_payload payload;
static struct xnu_boot_layout boot;
static struct xnu_boot_entry boot_entry;
/* XNU's RAM: ram[0] the kernel's range, then the pieces in the order they came; each at ram[i].va for the host */
static struct fki_region ram[XNU_BOOT_MAX_RANGES];
static unsigned int nram;
static xnu_firmware_t blob;
#if !defined(CONFIG_X86_FKI_INTERVAL) && !defined(XNULINUX_HOSTED_V2)
static struct linux64_mem mem[XNU_BOOT_MAX_RANGES];	/* the same, ascending, for the services */
static int services_open;
#else
/* Expose a live state attribute before the first synchronous submission.
 * Preserve explicit autostart=1 for existing callers. */
static int autostart;
module_param(autostart, int, 0444);
MODULE_PARM_DESC(autostart, "0 registers for explicit starts (default), 1 submits at load");
#endif

static void logs(const char *s) { xnu_log(s, x_strlen(s)); }

static void logkv(const char *k, u64_t v)
{
	char m[128];
	unsigned long n = 0;
	int digits = 0;

	while (k[n] && n < sizeof(m) - 20) {
		m[n] = k[n];
		n++;
	}
	m[n++] = ' ';
	m[n++] = '0';
	m[n++] = 'x';
	for (int i = 0; i < 16; i++) {
		unsigned c = (unsigned)((v >> (60 - 4 * i)) & 15);

		if (c || digits || i == 15) {
			m[n++] = "0123456789abcdef"[c];
			digits = 1;
		}
	}
	m[n] = 0;
	logs(m);
}

#if defined(CONFIG_X86_FKI_INTERVAL) || defined(XNULINUX_HOSTED_V2)
/* Use the selected build input. Hash the request_firmware bytes the
 * parser and stager consume. This digest identifies an input. The provider
 * must independently validate the final grant and authorize execution. */
static int owned_image_check(const void *data, unsigned long size)
{
	static const u8 paired[SHA256_DIGEST_SIZE] = XNU_VECTOR_DIGEST;
	u8 got[SHA256_DIGEST_SIZE];

	if (!data || size != XNU_OWNED_SIZE)
		return -L_EPROTO;
	sha256(data, size, got);
	for (unsigned int i = 0; i < sizeof(got); i++)
		if (got[i] != owned_digest[i] || got[i] != paired[i])
			return -L_EPROTO;
	return 0;
}
#endif

#if defined(CONFIG_X86_FKI_INTERVAL) || defined(XNULINUX_HOSTED_V2)
/* XNULINUX 2026-12-12. IOFindBSDRoot attempts mdevadd_host once.
 * Reject ambiguous md0 and volatile options before taking a loan.
 * Use PE's space/tab separators. Preserve ordinary system roots. */
static int owned_root_check(const char *line)
{
	const char *p = line;
	unsigned int roots = 0, md = 0, mode = 0;

	while (p && *p) {
		const char *word;
		unsigned long len, key;

		while (*p == ' ' || *p == '\t')
			p++;
		word = p;
		while (*p && *p != ' ' && *p != '\t')
			p++;
		len = p - word;
		if (len >= 3 && !x_strncmp(word, "rd=", 3))
			key = 3;
		else if (len >= 8 && !x_strncmp(word, "rootdev=", 8))
			key = 8;
		else {
			if (len >= 6 && !x_strncmp(word, "xnucow", 6) && (len == 6 || word[6] == '=')) {
				if (++mode > 1 || len != 8 || (word[7] != '0' && word[7] != '1'))
					return -L_EINVAL;
			}
			continue;
		}
		roots++;
		if (len == key + 3 && !x_strncmp(word + key, "md0", 3))
			md++;
	}
	return (mode || md) && (md != 1 || roots != 1) ? -L_EINVAL : 0;
}
#endif

/* The configuration's own checks, before anything is opened. */
static int config_check(void)
{
	/* (the provider checks its exact limit against the window it gives XNU) */
	if (ram_mb <= 0 || ram_mb > 65536) {
		logs("xnu: ram_mb must be 1 to 65536");
		return -L_EINVAL;
	}
#if defined(CONFIG_X86_FKI_INTERVAL) || defined(XNULINUX_HOSTED_V2)
	/* Only the staged worker may touch RAM. The ordinary file services
	 * still require persistent guest pointers, so refuse these options. */
	if (autostart != 0 && autostart != 1)
		return -L_EINVAL;
	if (hostdisk || hostdisk_rw || disk || keystore || input_in) {
		logs("xnu: the interval worker has no staged file transport");
		return -L_EOPNOTSUPP;
	}
	if (ram_mb > 4096 || (ram_mb & 1) ||
	    (!IS_ENABLED(CONFIG_DMA_CMA) && (ram_mb & (ram_mb - 1)))) {
		logs("xnu: one exact low RAM grant required, check size and allocator alignment");
		return -L_EINVAL;
	}
#endif
	if (bootargs && x_strlen(bootargs) >= XNU_BOOT_LINE) {
		logs("xnu: bootargs do not fit in XNU's boot command line (1023 characters)");
		return -L_EINVAL;
	}
#if defined(CONFIG_X86_FKI_INTERVAL) || defined(XNULINUX_HOSTED_V2)
	if (owned_root_check(bootargs)) {
		logs("xnu: select one md0 root with optional xnucow=0 or xnucow=1");
		return -L_EINVAL;
	}
#endif
	if (hostdisk_rw && !hostdisk) {
		logs("xnu: hostdisk_rw without hostdisk");
		return -L_EINVAL;
	}
	return 0;
}

#define PIECE_MIN (2ULL << 20)
#define PIECE_MAX (1ULL << 30)

/* The largest power of two at or below v (v > 0) */
static u64_t pow2_floor(u64_t v)
{
	return 1ULL << (63 - __builtin_clzll(v));
}

/*
 * XNU's RAM, ram_mb in all: the kernel's range first (xnu_boot_kernel_range: the kernel, its boot data and its first
 * page tables, which must be XNU's lowest RAM and below its bootstrap reach), then the rest in pieces of powers of two,
 * halving when Linux cannot give one that large. A piece below the kernel's range would never be XNU's (i386_vm_init
 * keeps all RAM under the kernel's end as allocated): it goes back and no more are asked for. XNU gets what Linux gave;
 * less than ram_mb is logged, not an error.
 */
static int ram_take(void)
{
	struct xnu_boot_ram first;
	u64_t first_size = xnu_boot_kernel_range(&payload.img);
	u64_t want = (u64_t)ram_mb << 20, have, piece;
	int err;

	if (!first_size || first_size > want)
		return -L_EINVAL;
	err = fki_contig_alloc((IS_ENABLED(CONFIG_X86_FKI_INTERVAL) || IS_ENABLED(XNULINUX_HOSTED_V2)) ? want : first_size, &ram[0]);
	if (err) {
		logkv("xnu: no RAM for the kernel's range (contiguous, below 4 GiB), err", (u64_t)(long)err);
		ram[0] = (struct fki_region){ 0 };
		return err;
	}
	nram = 1;
	/* Later loans cannot move the kernel or extend its first range. */
	first = (struct xnu_boot_ram){ ram[0].pa, ram[0].size };
	err = xnu_boot_layout(&boot, &payload.img, &first, 1);
	if (err) {
		logkv("xnu: first RAM range is unusable for the kernel and boot data, pa", first.pa);
		return err;
	}
	have = ram[0].size;
	if ((IS_ENABLED(CONFIG_X86_FKI_INTERVAL) || IS_ENABLED(XNULINUX_HOSTED_V2)))
		return have == want ? 0 : -L_EINVAL;
	/* The fallback may round the first allocation up to a power of two. */
	if (have > want) {
		logkv("xnu: first RAM loan exceeds the configured byte limit", have);
		return -L_EINVAL;
	}
	piece = want > have ? pow2_floor(want - have) : 0;
	if (piece > PIECE_MAX)
		piece = PIECE_MAX;
	while (piece >= PIECE_MIN && piece <= want - have && nram < XNU_BOOT_MAX_RANGES) {
		struct fki_region *r = &ram[nram];

		if (fki_contig_alloc(piece, r)) {
			*r = (struct fki_region){ 0 };
			piece >>= 1;
			continue;
		}
		if (r->size != piece) {
			/* Additional requests are exact aligned powers of two on both providers. */
			fki_contig_free(r);
			return -L_EINVAL;
		}
		if (r->pa < ram[0].pa) {
			logkv("xnu: RAM below the kernel's range is not usable by XNU, returned:", r->pa);
			fki_contig_free(r);
			break;
		}
		nram++;
		have += r->size;
		while (piece > PIECE_MIN && piece > want - have)
			piece >>= 1;
	}
	if (have < want)
		logkv("xnu: XNU's RAM is less than ram_mb, bytes:", have);
	return 0;
}

static void ram_give_back(void)
{
	while (nram) {
		struct fki_region *r = &ram[--nram];

		/* A generation-matched stop may already have detached this slot. */
		if (r->va)
			fki_contig_free(r);
	}
}

/* XNU's physical memory as its booter leaves it: RAM, the kernel slid into it, the boot environment after it. */
static int boot_prepare(void)
{
	struct xnu_boot_ram r[XNU_BOOT_MAX_RANGES];
	unsigned char seed[XNU_BOOT_SEED], system_id[16];
	unsigned char *va;
	int err, have_uuid;

	err = ram_take();
	if (err)
		return err;
	for (unsigned int i = 0; i < nram; i++)
		r[i] = (struct xnu_boot_ram){ ram[i].pa, ram[i].size };
	err = xnu_boot_layout(&boot, &payload.img, r, nram);
	if (err) {
		logkv("xnu: XNU's RAM cannot hold the kernel and its boot data below its bootstrap reach, pa", ram[0].pa);
		return err;
	}
#if !defined(CONFIG_X86_FKI_INTERVAL) && !defined(XNULINUX_HOSTED_V2)
	/* the services' view: the same ranges, ascending (boot.ranges), each with its host address */
	for (unsigned int i = 0; i < boot.nranges; i++)
		for (unsigned int j = 0; j < nram; j++)
			if (ram[j].pa == boot.ranges[i].pa)
				mem[i] = (struct linux64_mem){ ram[j].pa, ram[j].size, ram[j].va };
#endif
	va = ram[0].va;
	err = macho_x86_stage(&payload.img, va + (boot.kaddr - ram[0].pa), boot.args - boot.kaddr);
	if (!err)
		err = macho_x86_slide(&payload, va + (boot.kaddr - ram[0].pa), boot.args - boot.kaddr, boot.slide);
	if (err) {
		logkv("xnu: cannot place the kernel, err", (u64_t)(long)err);
		return err;
	}
	xnu_random(seed, sizeof(seed));
	have_uuid = !fki_platform_uuid(system_id);
	if (!have_uuid)
		logs("xnu: the firmware gives no SMBIOS system UUID: XNU gets no system-id (no IOPlatformUUID)");
	/* The bound worker supplies the TSC pair in the EFI page after
	 * validation. Only the legacy callback uses beringia_shared. */
	err = xnu_boot_build(va + (boot.args - ram[0].pa), ram[0].size - (boot.args - ram[0].pa), &boot, &payload, bootargs, seed,
			     0, have_uuid ? system_id : 0, &boot_entry);
	for (unsigned int i = 0; i < sizeof(seed); i++)
		((volatile unsigned char *)seed)[i] = 0;
	if (err) {
		logkv("xnu: cannot build the boot environment, err", (u64_t)(long)err);
		return err;
	}
	logkv("xnu: RAM ranges", boot.nranges);
	logkv("xnu: RAM bytes", boot.ram);
	logkv("xnu: kernel slide", boot.slide);
	logkv("xnu: boot_args", boot.args);
	logkv("xnu: ksize", boot.top - boot.kaddr);
	logkv("xnu: vstart", boot_entry.rip);
	return 0;
}

#if defined(CONFIG_X86_FKI_INTERVAL) || defined(XNULINUX_HOSTED_V2)
/* XNULINUX modification, 2026-12-12. Verify the immutable N_SECT names
 * before releasing firmware. The paired manifest generator checks unique
 * external symbols and section ordinals. The worker verifies slid pages
 * independently in the acquired loan before deriving any vector. */
static int owned_vector_check(const struct fki_first_start *s)
{
	static const struct {
		const char *name;
		u64_t offset;
	} symbols[] = {
		{ "_xnufusion_page_receipt", XNU_VECTOR_PAGE_RECEIPT },
		{ "_xnufusion_high_receipt", XNU_VECTOR_HIGH_RECEIPT },
		{ "_ks_dispatch_user", XNU_VECTOR_KS_DISPATCH_USER },
		{ "_ks_dispatch_kernel_with_pop_rax", XNU_VECTOR_KS_DISPATCH_USER_END },
		{ "__intr_0xec", XNU_VECTOR_TIMER },
		{ "_idt64_page_fault", XNU_VECTOR_PF },
		{ "_idt64_gen_prot", XNU_VECTOR_GP },
		{ "_idt64_invop", XNU_VECTOR_UD },
		{ "_idt64_int3", XNU_VECTOR_BP },
		{ "_scdatas", XNU_VECTOR_CPU_DATA },
		{ "_master_ktss64", XNU_VECTOR_KTSS64 },
		{ "_scfstks", XNU_VECTOR_SCFSTKS },
		{ "_xnufusion_vstart_v1", XNU_VECTOR_DIRECT },
	};
	const struct sect64 *text = payload.hib_text;

	if (!text || text->addr != XNU_BOOT_PHYSMAP + XNU_VECTOR_HIB ||
	    text->size != XNU_VECTOR_HIB_BYTES || boot.slide != s->grant_pa ||
	    s->entry_offset != XNU_VECTOR_DIRECT || s->args_offset != XNU_VECTOR_LIMIT ||
	    s->args_offset > s->grant_bytes)
		return -L_EPROTO;
	for (unsigned int i = 0; i < sizeof(symbols) / sizeof(symbols[0]); i++) {
		u64_t at = symbols[i].offset;
		u64_t va = macho_x86_sym(&payload.img, symbols[i].name);

		if (at >= s->args_offset || va != XNU_BOOT_PHYSMAP + at ||
		    va > ~0ULL - boot.slide || va < payload.img.vmlow ||
		    va - payload.img.vmlow + (boot.kaddr - s->grant_pa) != at)
			return -L_EPROTO;
	}
	return 0;
}
#endif

/* img.file, symbol and section views (including hib_text) borrow the
 * immutable firmware. Once the entry has been checked, only the grant,
 * copied entry values and allocator-owned pin survive until detach.
 * A synchronous run may last until shutdown. Never retain the firmware
 * for that duration. Failures before this point use the same cleanup.
 */
static void image_release(void)
{
	payload = (struct xnu_payload){ 0 };
	if (blob) {
		xnu_firmware_t old = blob;

		blob = 0;
		xnu_image_put(old);
	}
}

/* The host's address of the staged kernel's datum at unslid va (inside the kernel's range, ram[0]). */
static void *staged(u64_t va)
{
	return (unsigned char *)ram[0].va + (boot.kaddr - ram[0].pa) + (va - payload.img.vmlow);
}

/*
 * One RAM grant and a typed request for the interval worker. Only the
 * ordinary callback path maps the host PDPT slots and installs hooks.
 */
static int xnu_run(void)
{
#if !defined(CONFIG_X86_FKI_INTERVAL) && !defined(XNULINUX_HOSTED_V2)
	struct xnu_machine_image x;
#endif
	int err;

	if (!nram)
		return -L_EINVAL;
#if defined(CONFIG_X86_FKI_INTERVAL) || defined(XNULINUX_HOSTED_V2)
	/* Do not insert legacy host mappings or callback addresses before the
	 * in-tree provider has assessed this first grant on its Linux worker. */
	{
		struct fki_first_start start;
		unsigned int entry_kind;
		u64_t linux_hook, machine_hook;
		const struct beringia_shared *shared;
		const u64_t *pdpt;

		if (nram != 1 || boot.nranges != 1 || boot.ram != ram[0].size)
			return -L_EINVAL;
		err = xnu_boot_owned_first_start(&start, &boot_entry, &boot, &payload,
					   (struct xnu_boot_ram){ ram[0].pa, ram[0].size },
					   (unsigned long)ram[0].handle, &entry_kind);
		if (err)
			return err;
		shared = staged(payload.beringia_shared);
		pdpt = (const void *)((const unsigned char *)ram[0].va + start.tables_begin + 2 * XNU_BOOT_PAGE);
		x_memcpy(&linux_hook, staged(payload.linux64_hook), sizeof(linux_hook));
		x_memcpy(&machine_hook, staged(payload.beringia_hook), sizeof(machine_hook));
		if (linux_hook || machine_hook ||
		    shared->linux_pdpt_510 || shared->linux_pdpt_511 || pdpt[510] || pdpt[511])
			return -L_EINVAL;
		if (entry_kind == FKI_FIRST_DIRECT_V1) {
			err = owned_vector_check(&start);
			if (err)
				return err;
		}
		image_release();
		return xnu_machine_first_start(&ram[0], &start, entry_kind);
	}
#else
	err = xnu_boot_check_entry(&boot_entry, &boot, &payload,
				   (struct xnu_boot_ram){ ram[0].pa, ram[0].size });
	if (err) {
		logs("xnu: boot entry disagrees with the staged layout or first RAM loan");
		return err;
	}
	x = (struct xnu_machine_image){
		.shared = staged(payload.beringia_shared),
		.beringia_hook = staged(payload.beringia_hook),
		.linux64_hook = staged(payload.linux64_hook),
		.kernel_pdpt = (unsigned long long *)((unsigned char *)ram[0].va + (boot.pml4 + 2 * XNU_BOOT_PAGE -
			       ram[0].pa)),
	};
	err = xnu_machine_prepare(&x, mem, boot.nranges);

	if (err) {
		logkv("xnu: cannot prepare the hosted machine state, err", (u64_t)(long)err);
		return err;
	}
	image_release();
	err = xnu_machine_start(&boot_entry);
	if (err)
		logkv("xnu: cannot start XNU's CPU 0, err", (u64_t)(long)err);
	return err;
#endif
}

static void xnu_cleanup(void)
{
#if !defined(CONFIG_X86_FKI_INTERVAL) && !defined(XNULINUX_HOSTED_V2)
	if (services_open && !linux64_services_stopping())
		linux64_services_stop();
	xnu_machine_stop();
	if (services_open) {
		linux64_services_close();
		services_open = 0;
	}
	/* 2026-12-11. All CPU callbacks have joined. Drop borrowed aliases
	 * before returning either backing store, including failed init. */
	for (unsigned int i = 0; i < XNU_BOOT_MAX_RANGES; i++)
		mem[i] = (struct linux64_mem){ 0 };
#endif
	/* The interval submitter has joined or admission failed. */
	boot_entry = (struct xnu_boot_entry){ 0 };
	boot = (struct xnu_boot_layout){ 0 };
	image_release();
	ram_give_back();
}

#if defined(CONFIG_X86_FKI_INTERVAL) || defined(XNULINUX_HOSTED_V2)
/* Called with the module parameter mutex. Only the synchronous provider
 * call drops it, after publishing the exact submitted grant. */
int xnu_loader_run(void)
#else
static int __init xnu_init(void)
#endif
{
#if !defined(CONFIG_X86_FKI_INTERVAL) && !defined(XNULINUX_HOSTED_V2)
	struct linux64_services_cfg cfg = {
		.hostdisk = hostdisk, .hostdisk_rw = hostdisk_rw, .disk = disk, .keystore = keystore,
		.input = input_in, .quiet_console = quiet_console,
	};
#endif
	const void *data;
	unsigned long size;
	int err;

	if (fki_version() != FKI_VERSION) {
		logkv("xnu: FKI version is not this module's, FKI", (u64_t)fki_version());
		return -L_EINVAL;
	}
	err = config_check();
	if (err)
		return err;
	/* every random number XNU takes comes from Linux's generator (LINUX64_CALL_RANDOM): seeded first */
	err = xnu_random_wait();
	if (err) {
		logkv("xnu: Linux's random number generator is not seeded, err", (u64_t)(long)err);
		return err;
	}
	err = xnu_image_get(image, &data, &size, &blob);
	if (err) {
		logkv("xnu: cannot read the kernel image, err", (u64_t)(long)err);
		blob = 0;
		goto fail;
	}
#if defined(CONFIG_X86_FKI_INTERVAL) || defined(XNULINUX_HOSTED_V2)
	err = owned_image_check(data, size);
	if (err) {
		logs("xnu: kernel firmware does not match this interval package");
		goto fail;
	}
#endif
	err = xnu_payload_check(&payload, data, size);
	if (err) {
		logkv(err == -L_EPROTO ? "xnu: not the kernel this module serves (xnu-8020.140.41, 21.6.0, linux64 P1), err" :
				   "xnu: not an x86_64 kernel image, err", (u64_t)(long)err);
		goto fail;
	}
	logs(payload.version);
	logkv("xnu: image vmlow", payload.img.vmlow);
	logkv("xnu: image size", payload.img.vmhigh - payload.img.vmlow);
	logkv("xnu: entry", payload.img.entry);
	logkv("xnu: local relocations", payload.nlocrel);
	err = boot_prepare();
	if (err)
		goto fail;
#if !defined(CONFIG_X86_FKI_INTERVAL) && !defined(XNULINUX_HOSTED_V2)
	cfg.mem = mem;
	cfg.nmem = boot.nranges;
	err = linux64_services_open(&cfg);
	if (err)
		goto fail;
	services_open = 1;
#endif
	err = xnu_run();
#if !defined(CONFIG_X86_FKI_INTERVAL) && !defined(XNULINUX_HOSTED_V2)
	if (!err)
		return 0;
#endif
fail:
	xnu_cleanup();
#if defined(CONFIG_X86_FKI_INTERVAL) || defined(XNULINUX_HOSTED_V2)
	if (err > 0)
		return -L_EPROTO;
#endif
	return err;
}

#if defined(CONFIG_X86_FKI_INTERVAL) || defined(XNULINUX_HOSTED_V2)
static int __init xnu_init(void)
{
	int err;

	if (fki_version() != FKI_VERSION)
		return -L_EINVAL;
	err = config_check();
	if (err || !autostart)
		return err;
	kernel_param_lock(THIS_MODULE);
	err = xnu_loader_run();
	kernel_param_unlock(THIS_MODULE);
	return err;
}
#endif

static void __exit xnu_exit(void)
{
	xnu_cleanup();
}

module_init(xnu_init);
module_exit(xnu_exit);
MODULE_LICENSE("Proprietary");	/* APSL-2.0 side: not GPL-compatible (as AFK's xnu.ko) */
MODULE_DESCRIPTION("XNU on Linux, x86_64 Monterey (Hosted and XNU Fusion)");
