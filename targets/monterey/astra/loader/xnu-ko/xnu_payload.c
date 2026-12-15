// SPDX-License-Identifier: APSL-2.0
/* XNULINUX modification, 2026-12-12. Check the interval entry image before borrowing RAM.
 * XNULINUX modification, 2026-12-11. Validate the actual entry and full stack extent.
 * xnu.ko: the x86_64 Monterey kernel payload (xnu_payload.h).
 *
 * macho_x86_parse and macho_x86_stage are the retained DP361 staging adapter
 * (research/m2/hosted-dp361-kernel-image/xnu-ko/macho-x86_64.c, SHA-256 6d40bcfb…bef73, PASS_SCOPED byte-exact on the
 * DP361 kernel with four rejected negative controls), unchanged in what they accept and copy; written out in the AFK
 * loader's style (xnu-ko/macho.c). xnu_payload_check is new: the payload's identity against the kernel this xnu.ko
 * serves. Nothing here writes the file, maps memory or executes the payload.
 */
#include "xrt.h"
#include "xnu_payload.h"

#define ENOEXEC 8
#define EPROTO 71
#define EOPNOTSUPP 95
#define CPU_TYPE_X86_64 0x01000007U
#define MH_EXECUTE 2U
#define LC_DYSYMTAB 0xbU
#define MH_PIE 0x200000U
#define LC_UUID 0x1bU
#define X86_THREAD_STATE64 4U
#define X86_THREAD_STATE64_COUNT 42U	/* 21 64-bit registers; rip is the 17th */
#define VM_PROT_WRITE 2U
#define VM_PROT_EXECUTE 4U
#define XNU_BOOT_STACK_PAGE 4096ULL
#define XNU_BOOT_STACK_MIN (4 * XNU_BOOT_STACK_PAGE) /* mach/i386/vm_param.h: INTSTACK_SIZE */
#define N_STAB 0xe0U
#define N_TYPE 0x0eU
#define N_SECT 0x0eU

static int range(u64_t off, u64_t len, u64_t cap) { return off <= cap && len <= cap - off; }
static int segment(const struct lc *l) { return l->cmd == LC_SEGMENT_64 && l->cmdsize >= sizeof(struct seg64); }
static const struct mh64 *header(const struct xnu_image *img) { return (const void *)img->file; }
static u64_t cmds_end(const struct xnu_image *img) { return sizeof(struct mh64) + header(img)->sizeofcmds; }

/* Next load command at *off (already validated by macho_x86_parse), or 0 at the end. */
static const struct lc *next_lc(const struct xnu_image *img, u64_t *off)
{
	const struct lc *l;

	if (*off >= cmds_end(img))
		return 0;
	l = (const void *)(img->file + *off);
	*off += l->cmdsize;
	return l;
}

int macho_x86_parse(struct xnu_image *img, const void *file, unsigned long size)
{
	const struct mh64 *h = file;
	const unsigned char *b = file;
	struct xnu_image z = { 0 };
	unsigned entries = 0, entry_backed = 0;
	u64_t off, end;

	*img = z;
	if (size < sizeof(*h) || h->magic != MH_MAGIC_64 || h->cputype != CPU_TYPE_X86_64 || h->filetype != MH_EXECUTE ||
	    !range(sizeof(*h), h->sizeofcmds, size))
		return -ENOEXEC;
	img->file = b;
	img->file_size = size;
	img->filetype = h->filetype;
	img->vmlow = ~0ULL;
	off = sizeof(*h);
	end = off + h->sizeofcmds;
	for (u32_t i = 0; i < h->ncmds; i++) {
		const struct lc *l;

		if (!range(off, sizeof(*l), end))
			return -ENOEXEC;
		l = (const void *)(b + off);
		if (l->cmdsize < sizeof(*l) || l->cmdsize % 8 || !range(off, l->cmdsize, end))
			return -ENOEXEC;
		if (l->cmd == LC_SEGMENT_64) {
			const struct seg64 *s = (const void *)l;

			if (!segment(l) || s->nsects > (l->cmdsize - sizeof(*s)) / sizeof(struct sect64) ||
			    s->filesize > s->vmsize || !range(s->fileoff, s->filesize, size) || !range(s->vmaddr, s->vmsize, ~0ULL))
				return -ENOEXEC;
			if (s->vmsize && !x_strncmp(s->segname, "__PAGEZERO", 16))
				return -ENOEXEC;
			if (s->vmsize) {
				if (s->vmaddr < img->vmlow)
					img->vmlow = s->vmaddr;
				if (s->vmaddr + s->vmsize > img->vmhigh)
					img->vmhigh = s->vmaddr + s->vmsize;
			}
		} else if (l->cmd == LC_UNIXTHREAD) {
			const u32_t *t = (const void *)(l + 1);

			if (l->cmdsize != sizeof(*l) + 8 + X86_THREAD_STATE64_COUNT * 4 || t[0] != X86_THREAD_STATE64 ||
			    t[1] != X86_THREAD_STATE64_COUNT || ++entries != 1)
				return -ENOEXEC;
			x_memcpy(&img->entry, t + 2 + 32, 8);	/* rip */
		} else if (l->cmd == LC_SYMTAB) {
			const struct symtab_lc *s = (const void *)l;

			if (l->cmdsize != sizeof(struct symtab_lc) || img->symtab ||
			    !range(s->symoff, (u64_t)s->nsyms * sizeof(struct nlist64), size) || !range(s->stroff, s->strsize, size))
				return -ENOEXEC;
			img->symtab = s;
		}
		off += l->cmdsize;
	}
	if (off != end || entries != 1 || img->vmhigh <= img->vmlow)
		return -ENOEXEC;
	/* no two segments overlap, and exactly one backs the entry with file bytes */
	for (off = sizeof(*h); off < end;) {
		const struct lc *l = (const void *)(b + off);
		const struct seg64 *s = (const void *)l;

		off += l->cmdsize;
		if (!segment(l) || !s->vmsize)
			continue;
		if (img->entry >= s->vmaddr && img->entry - s->vmaddr < s->filesize)
			entry_backed++;
		for (u64_t j = off; j < end;) {
			const struct lc *k = (const void *)(b + j);
			const struct seg64 *t = (const void *)k;

			j += k->cmdsize;
			if (segment(k) && t->vmsize && s->vmaddr < t->vmaddr + t->vmsize && t->vmaddr < s->vmaddr + s->vmsize)
				return -ENOEXEC;
		}
	}
	return entry_backed == 1 ? 0 : -ENOEXEC;
}

int macho_x86_stage(struct xnu_image *img, void *dst, unsigned long cap)
{
	unsigned char *d = dst;
	const struct lc *l;
	u64_t off = sizeof(struct mh64);

	/* parse again before copying: the caller owns the immutable input and the separate staging memory */
	if (macho_x86_parse(img, img->file, img->file_size) || cap < img->vmhigh - img->vmlow)
		return -ENOEXEC;
	for (u64_t i = 0; i < img->vmhigh - img->vmlow; i++)
		d[i] = 0;
	while ((l = next_lc(img, &off))) {
		const struct seg64 *s = (const void *)l;

		if (segment(l) && s->filesize)
			x_memcpy(d + (s->vmaddr - img->vmlow), img->file + s->fileoff, s->filesize);
	}
	return 0;
}

u64_t macho_x86_sym(const struct xnu_image *img, const char *name)
{
	const struct symtab_lc *st = img->symtab;
	const struct nlist64 *nl;
	const char *strs;
	unsigned long n = x_strlen(name);

	if (!st)
		return 0;
	nl = (const void *)(img->file + st->symoff);
	strs = (const char *)img->file + st->stroff;
	for (u32_t i = 0; i < st->nsyms; i++) {
		struct nlist64 e;

		x_memcpy(&e, &nl[i], sizeof(e));	/* (the table's alignment is the file's) */
		if ((e.n_type & N_STAB) || (e.n_type & N_TYPE) != N_SECT || e.n_strx >= st->strsize ||
		    st->strsize - e.n_strx <= n)	/* the name and its NUL inside the string table */
			continue;
		if (!x_strncmp(strs + e.n_strx, name, n + 1))
			return e.n_value;
	}
	return 0;
}

/* The segment that backs [va, va + len) with file bytes; 0 when none does. */
static const struct seg64 *backing(const struct xnu_image *img, u64_t va, u64_t len)
{
	const struct lc *l;
	u64_t off = sizeof(struct mh64);

	while ((l = next_lc(img, &off))) {
		const struct seg64 *s = (const void *)l;

		if (segment(l) && va >= s->vmaddr && range(va - s->vmaddr, len, s->filesize))
			return s;
	}
	return 0;
}

/* A direct first-entry procedure in the checked, immutable Mach-O.
 * A symbol identifies code; the MM and interval guards still decide
 * whether the worker may actually enter an execution view. */
int xnu_payload_direct_entry(const struct xnu_payload *p, u64_t *va)
{
	static const char name[] = "_xnufusion_vstart_v1";
	const struct symtab_lc *st = p->img.symtab;
	const char *strs = (const char *)p->img.file + st->stroff;
	const struct nlist64 *list = (const void *)(p->img.file + st->symoff);
	struct nlist64 symbol = { 0 };
	u64_t off = sizeof(struct mh64);
	unsigned int section = 0;
	const struct lc *l;

	*va = 0;
	for (u32_t i = 0; i < st->nsyms; i++) {
		struct nlist64 e;

		x_memcpy(&e, &list[i], sizeof(e));
		if ((e.n_type & N_STAB) || e.n_strx >= st->strsize ||
		    st->strsize - e.n_strx < sizeof(name) ||
		    x_strncmp(strs + e.n_strx, name, sizeof(name)))
			continue;
		if (symbol.n_sect || (e.n_type & N_TYPE) != N_SECT || !e.n_sect ||
		    !e.n_value || e.n_value == p->vstart || e.n_value == p->img.entry)
			return -EPROTO;
		symbol = e;
	}
	if (!symbol.n_sect)
		return -EOPNOTSUPP;
	while ((l = next_lc(&p->img, &off))) {
		const struct seg64 *seg = (const void *)l;
		const struct sect64 *sec;

		if (!segment(l))
			continue;
		if (seg->nsects < symbol.n_sect - section) {
			section += seg->nsects;
			continue;
		}
		sec = (const struct sect64 *)(seg + 1) + (symbol.n_sect - section - 1);
#if defined(CONFIG_X86_FKI_INTERVAL) || defined(XNULINUX_HOSTED_V2)
		/* The single-loan worker locates the entry in the file-backed
		 * RX __TEXT that contains the Mach header and load commands.
		 * Reject a different contract while the firmware is still immutable.
		 * The provider must independently recheck the slid staging copy. */
		if (x_strncmp(seg->segname, "__TEXT", 16) || seg->fileoff ||
		    seg->maxprot != 5 || !(header(&p->img)->flags & MH_PIE) ||
		    cmds_end(&p->img) > seg->filesize || symbol.n_value < seg->vmaddr ||
		    symbol.n_value - seg->vmaddr < cmds_end(&p->img))
			return -EPROTO;
#endif
		if (seg->initprot != 5 || x_strncmp(sec->sectname, "__text", 16) ||
		    x_strncmp(sec->segname, seg->segname, 16) || (sec->flags & 0xff) ||
		    !(sec->flags & 0x80000000U) || sec->addr < seg->vmaddr ||
		    !range(sec->addr - seg->vmaddr, sec->size, seg->filesize) ||
		    sec->offset != seg->fileoff + (sec->addr - seg->vmaddr) ||
		    symbol.n_value < sec->addr || symbol.n_value - sec->addr >= sec->size)
			return -EPROTO;
		*va = symbol.n_value;
		return 0;
	}
	return -EPROTO;
}

/* The NUL-terminated string at unslid va (file bytes), at most cap - 1 characters, into out. 0 or -EPROTO. */
static int read_string(const struct xnu_image *img, u64_t va, char *out, unsigned long cap)
{
	const struct seg64 *s;

	for (unsigned long i = 0; i < cap; i++) {
		s = va ? backing(img, va + i, 1) : 0;
		if (!s)
			return -EPROTO;
		out[i] = (char)img->file[s->fileoff + (va + i - s->vmaddr)];
		if (!out[i])
			return 0;
	}
	return -EPROTO;
}

static int contains(const char *s, const char *needle)
{
	unsigned long n = x_strlen(needle);

	for (; *s; s++)
		if (!x_strncmp(s, needle, n))
			return 1;
	return 0;
}

/* The checked HIB text override covers whole pages, including tail padding.
 * Host hooks and the complete early stack must stay writable after publication. */
static int overlaps_hib_code(const struct xnu_payload *p, u64_t va, u64_t len)
{
	u64_t lo = p->hib_text->addr;
	u64_t hi = (lo + p->hib_text->size + XNU_BOOT_STACK_PAGE - 1) & ~(XNU_BOOT_STACK_PAGE - 1);

	return va < hi && (va >= lo || len > lo - va);
}

/* A writable, file-backed datum of len bytes at the symbol's unslid VA; 0 when there is none. */
static u64_t writable_datum(const struct xnu_payload *p, const char *name, u64_t len)
{
	u64_t va = macho_x86_sym(&p->img, name);
	const struct seg64 *s = va ? backing(&p->img, va, len) : 0;

	return s && (s->initprot & VM_PROT_WRITE) && !overlaps_hib_code(p, va, len) ? va : 0;
}

/* The complete range must belong to one writable segment, including zero-fill. */
static int writable_range(const struct xnu_payload *p, u64_t va, u64_t len)
{
	u64_t off = sizeof(struct mh64);
	const struct lc *l;

	if (!va || overlaps_hib_code(p, va, len))
		return 0;
	while ((l = next_lc(&p->img, &off))) {
		const struct seg64 *s = (const void *)l;

		if (segment(l) && va >= s->vmaddr && range(va - s->vmaddr, len, s->vmsize))
			return (s->initprot & VM_PROT_WRITE) != 0;
	}
	return 0;
}

static u64_t writable_var(const struct xnu_payload *p, const char *name, u64_t len)
{
	u64_t va = macho_x86_sym(&p->img, name);

	return writable_range(p, va, len) ? va : 0;
}

/*
 * Monterey doublemap_init() dereferences __HIB and __HIB,__text and makes
 * complete pages executable for that section. Verify the declared bytes and
 * that no other nonempty HIB section would share its executable pages.
 */
static int hib_layout_valid(const struct seg64 *seg, const struct sect64 **out)
{
	const struct sect64 *sections = (const void *)(seg + 1);
	const struct sect64 *text = 0;
	u64_t text_end;

	for (u32_t i = 0; i < seg->nsects; i++) {
		const struct sect64 *s = &sections[i];

		if (x_strncmp(s->segname, "__HIB", 16) || s->addr < seg->vmaddr ||
		    !range(s->addr - seg->vmaddr, s->size, seg->vmsize))
			return 0;
		if (!x_strncmp(s->sectname, "__text", 16)) {
			u64_t offset = s->addr - seg->vmaddr;

			if (text || !s->size || s->addr & (XNU_BOOT_STACK_PAGE - 1) ||
			    (s->flags & 0xff) || !range(offset, s->size, seg->filesize) ||
			    seg->fileoff + offset != s->offset)
				return 0;
			text = s;
		}
	}
	if (!text || text->addr + text->size > ~0ULL - (XNU_BOOT_STACK_PAGE - 1))
		return 0;
	text_end = (text->addr + text->size + XNU_BOOT_STACK_PAGE - 1) & ~(XNU_BOOT_STACK_PAGE - 1);
	if (text_end - seg->vmaddr > seg->vmsize)
		return 0;
	for (u32_t i = 0; i < seg->nsects; i++) {
		const struct sect64 *s = &sections[i];

		if (s != text && s->size && s->addr < text_end && text->addr < s->addr + s->size)
			return 0;
	}
	*out = text;
	return 1;
}

int xnu_payload_check(struct xnu_payload *p, const void *file, unsigned long size)
{
	struct xnu_payload z = { 0 };
	char release[16];
	const struct lc *l;
	const struct seg64 *entry;
	u64_t stack_bottom;
	unsigned dysymtabs = 0, uuids = 0, hib = 0;
	u32_t nextrel = 0;
	u64_t off = sizeof(struct mh64);
	int err;

	*p = z;
	err = macho_x86_parse(&p->img, file, size);
	if (err)
		return err;
	while ((l = next_lc(&p->img, &off))) {
		const struct seg64 *s = (const void *)l;

		if (l->cmd == LC_UUID) {
			if (l->cmdsize != sizeof(*l) + 16 || ++uuids != 1)
				return -ENOEXEC;
			x_memcpy(p->uuid, l + 1, 16);
		} else if (l->cmd == LC_DYSYMTAB) {
			const u32_t *w = (const void *)l;

			if (l->cmdsize != 80 || ++dysymtabs != 1)
				return -ENOEXEC;
			nextrel = w[17];
			p->locreloff = w[18];
			p->nlocrel = w[19];
		} else if (segment(l)) {
			if (s->vmsize && ((s->vmaddr & (XNU_BOOT_STACK_PAGE - 1)) ||
			    (s->initprot & ~s->maxprot) || (s->maxprot & ~7U) ||
			    (s->initprot & (VM_PROT_WRITE | VM_PROT_EXECUTE)) == (VM_PROT_WRITE | VM_PROT_EXECUTE)))
				return -ENOEXEC;
			if (!x_strncmp(s->segname, "__HIB", 16) && (++hib != 1 || !hib_layout_valid(s, &p->hib_text)))
				return -ENOEXEC;
			if (s->vmsize && (s->initprot & VM_PROT_WRITE) && !p->reloc_base)
				p->reloc_base = s->vmaddr;	/* ld64 local relocation base */
		}
	}
	/* a kernel: symbols, no external relocations, its local ones inside the file */
	if (hib != 1 || !p->img.symtab || uuids != 1 || dysymtabs != 1 || nextrel || !p->nlocrel || !p->reloc_base ||
	    !range(p->locreloff, (u64_t)p->nlocrel * 8, size))
		return -ENOEXEC;
	/* the kernel this xnu.ko serves: Monterey 12.5's xnu, with the P1 linux64 host devices */
	if (read_string(&p->img, macho_x86_sym(&p->img, "_version"), p->version, sizeof(p->version)) ||
	    !contains(p->version, XNU_PAYLOAD_XNU) ||
	    read_string(&p->img, macho_x86_sym(&p->img, "_osrelease"), release, sizeof(release)) ||
	    x_strcmp(release, XNU_PAYLOAD_OSRELEASE))
		return -EPROTO;
	p->linux64_hook = writable_datum(p, "_linux64_hook", 8);
	p->linux64_host_events = writable_datum(p, "_linux64_host_events", 4);
	if (!p->linux64_hook || !p->linux64_host_events)
		return -EPROTO;
	/* the hosted machine glue (xnu-patches/monterey/hosted/): its host entry and shared block */
	p->beringia_hook = writable_var(p, "_beringia_hook", 8);
	p->beringia_shared = writable_var(p, "_beringia_shared", XNU_PAYLOAD_SHARED_SIZE);
	if (!p->beringia_hook || !p->beringia_shared || p->beringia_shared & 4095)
		return -EPROTO;
	/* the boot CPU's 64-bit entry and early stack, as pstart hands them to vstart (osfmk/x86_64/start.s) */
	p->vstart = macho_x86_sym(&p->img, "_vstart");
	entry = backing(&p->img, p->vstart, 1);
	p->low_intstack = stack_bottom = macho_x86_sym(&p->img, "_low_intstack");
	p->low_eintstack = macho_x86_sym(&p->img, "_low_eintstack");
	if (!p->vstart || !entry || !(entry->initprot & VM_PROT_EXECUTE) ||
	    !stack_bottom || ((stack_bottom | p->low_eintstack) & (XNU_BOOT_STACK_PAGE - 1)) ||
	    p->low_eintstack <= stack_bottom || p->low_eintstack - stack_bottom < XNU_BOOT_STACK_MIN ||
	    !writable_range(p, stack_bottom, p->low_eintstack - stack_bottom))
		return -ENOEXEC;
#if defined(CONFIG_X86_FKI_INTERVAL) || defined(XNULINUX_HOSTED_V2)
	/* A native image without a direct symbol keeps its staging contract.
	 * Reject a malformed owned entry before allocation and relocation. */
	{
		u64_t direct;

		err = xnu_payload_direct_entry(p, &direct);
		if (err && err != -EOPNOTSUPP)
			return err;
	}
#endif
	return 0;
}

const struct seg64 *xnu_payload_next_segment(const struct xnu_image *img, u64_t *offset)
{
	const struct lc *l;

	while ((l = next_lc(img, offset))) {
		const struct seg64 *s = (const void *)l;

		if (segment(l) && s->vmsize)
			return s;
	}
	return 0;
}

/* Adapted from Beringia 39980d4 loader/macho.c (APSL-2.0), ldr_macho_load: header slide and local relocations. */
int macho_x86_slide(const struct xnu_payload *p, void *dst, unsigned long cap, u64_t slide)
{
	const struct xnu_image *img = &p->img;
	const struct mh64 *h = header(img);
	unsigned char *d = dst;
	u64_t span = img->vmhigh - img->vmlow, off = sizeof(struct mh64);
	const struct lc *l;

	u64_t entry;
	u32_t *local = 0;
	int direct_rc;

	if (cap < span || !p->nlocrel || !range(p->locreloff, (u64_t)p->nlocrel * 8, img->file_size))
		return -ENOEXEC;
	/* XNULINUX 2026-12-11. Finish the Monterey PIE header in staging.
	 * The native VM path would otherwise write through RX __TEXT. */
	direct_rc = xnu_payload_direct_entry(p, &entry);
	if (direct_rc && direct_rc != -EOPNOTSUPP)
		return direct_rc;
	if (!slide && direct_rc)
		return 0;
	/* the header as staged: inside the segment that maps file offset 0 (__TEXT) */
	while ((l = next_lc(img, &off))) {
		const struct seg64 *s = (const void *)l;
		u64_t at;

		if (!segment(l) || s->fileoff || !s->filesize)
			continue;
		at = s->vmaddr - img->vmlow;
		if (!range(at, sizeof(struct mh64) + h->sizeofcmds, span))
			return -ENOEXEC;
		for (u64_t c = at + sizeof(struct mh64), end = c + h->sizeofcmds; c < end;) {
			struct lc *hl = (void *)(d + c);

			if (hl->cmdsize < sizeof(*hl) || !range(c, hl->cmdsize, end))
				return -ENOEXEC;
			if (!direct_rc && hl->cmd == LC_DYSYMTAB) {
				if (hl->cmdsize != 80 || local)
					return -ENOEXEC;
				local = (u32_t *)hl + 18;
			}
			if (hl->cmd == LC_SEGMENT_64 && hl->cmdsize >= sizeof(struct seg64)) {
				struct seg64 *hs = (void *)hl;
				struct sect64 *sc = (void *)(hs + 1);

				if ((u64_t)hs->nsects * sizeof(*sc) > hl->cmdsize - sizeof(*hs))
					return -ENOEXEC;
				hs->vmaddr += slide;
				for (u32_t i = 0; i < hs->nsects; i++)
					sc[i].addr += slide;
			}
			c += hl->cmdsize;
		}
		break;
	}
	if (!direct_rc && (!(h->flags & MH_PIE) || !local))
		return -ENOEXEC;
	/* local relocations: r_address relative to the first writable segment (ld64, x86_64) */
	for (u32_t k = 0; k < p->nlocrel; k++) {
		const unsigned char *r = img->file + p->locreloff + 8 * (u64_t)k;
		int addr = (int)((u32_t)r[0] | (u32_t)r[1] << 8 | (u32_t)r[2] << 16 | (u32_t)r[3] << 24);
		u32_t info = (u32_t)r[4] | (u32_t)r[5] << 8 | (u32_t)r[6] << 16 | (u32_t)r[7] << 24;
		u32_t len = (info >> 25) & 3, pcrel = (info >> 24) & 1, ext = (info >> 27) & 1, type = info >> 28;
		u64_t va = p->reloc_base + (long long)addr;
		unsigned char *q;

		if (type || ext || pcrel || (len != 2 && len != 3) || va < img->vmlow ||
		    !range(va - img->vmlow, 1u << len, span))
			return -ENOEXEC;
		q = d + (va - img->vmlow);
		if (len == 3) {
			u64_t v;

			x_memcpy(&v, q, 8);
			v += slide;
			x_memcpy(q, &v, 8);
		} else {
			u32_t v;

			x_memcpy(&v, q, 4);
			v += (u32_t)slide;
			x_memcpy(q, &v, 4);
		}
	}
	/* The input file remains immutable. Even a zero slide needs this
	 * transition. Verify the original pair after all relocations. */
	if (!direct_rc) {
		if (local[0] != p->locreloff || local[1] != p->nlocrel)
			return -ENOEXEC;
		local[0] = local[1] = 0;
	}
	return 0;
}
