// SPDX-License-Identifier: APSL-2.0
/* XNULINUX modification, 2026-12-11. Validate the complete staged layout before producing EFI metadata.
 * xnu.ko: Monterey's x86_64 boot environment in real physical memory (xnu_boot.h). Written from xnu-8020.140.41's own
 * headers and consumers; the placement, the device tree's DeviceTree entry, the bootstrap page tables and the
 * vstart entry follow Beringia 39980d4 loader/boot.c (APSL-2.0, ldr_boot_build, build_dt, build_page_tables), which
 * boots x86_64 XNU this way under Linux. The device tree is written with AFK's writer (adt.c, 583b9a1, unchanged).
 *
 * Not taken from Beringia: its model "Beringia1,1", fixed /efi/platform system-id, csrActiveConfig 0x6f (SIP off) and
 * its own host-call boot argument; XNU on Linux keeps macOS's default SIP and reaches the host through linux64_hook.
 * Left for their contracts: the EFI system table and ACPI (none) and the boot framebuffer (Video). The system-id is
 * this PC's own SMBIOS UUID when the firmware gives one (fki_platform_uuid), never an invented one; the execution
 * backend's mappings in the kernel PDPT are added by xnu_machine.c.
 */
#include "xrt.h"
#include "adt.h"
#include "xnu_boot.h"
#include "../fki-ko/x86_64/fki_x86_exec_api.h"

#define L_EINVAL 22
#define L_ENOSPC 28
#define L_EOPNOTSUPP 95

#define EFI_CONVENTIONAL	7	/* kEfiConventionalMemory: every range, as Beringia gives them */
#define EFI_MEMORY_WB		0x8ULL
#define LOW_4G			0x100000000ULL
#define PTE_P			(1ULL << 0)
#define PTE_W			(1ULL << 1)
#define PTE_NX			(1ULL << 63)
#define PTE_PS			(1ULL << 7)
#define GIB			(1ULL << 30)

static u64_t page_up(u64_t v) { return (v + XNU_BOOT_PAGE - 1) & ~(XNU_BOOT_PAGE - 1); }

/* The first grant is 2 MiB aligned. Reserve one 4 KiB leaf table per large
 * slot from the first Mach-O byte through the separate EFI descriptor page.
 * xnu_boot_kernel_range checks reach before these offsets enter a layout. */
static u64_t image_slot_base(const struct xnu_image *img)
{
	return (img->vmlow - XNU_BOOT_PHYSMAP) & ~(XNU_BOOT_SLIDE_ALIGN - 1);
}

static u64_t boot_block_bytes(const struct xnu_image *img)
{
	u64_t end = page_up(img->vmhigh - XNU_BOOT_PHYSMAP) + 2 * XNU_BOOT_PAGE;
	u64_t slots = (end - image_slot_base(img) + XNU_BOOT_SLIDE_ALIGN - 1) / XNU_BOOT_SLIDE_ALIGN;

	return XNU_BOOT_BLOCK_FIXED + slots * XNU_BOOT_PAGE;
}

static void zero(void *p, unsigned long n)
{
	unsigned char *b = p;

	while (n--)
		*b++ = 0;
}

/* Check the physical plan before forming any pointer into the serialization buffer.
 * Callers keep this structure between allocation, placement and boot-block construction. */
static int layout_valid(const struct xnu_boot_layout *l, const struct xnu_image *img)
{
	const struct xnu_boot_ram *first = &l->ranges[0];
	u64_t total = 0, last_end = 0;

	if (!l->nranges || l->nranges > XNU_BOOT_MAX_RANGES || !xnu_boot_kernel_range(img))
		return 0;
	for (unsigned int i = 0; i < l->nranges; i++) {
		const struct xnu_boot_ram *r = &l->ranges[i];
		if (!r->size || ((r->pa | r->size) & (XNU_BOOT_SLIDE_ALIGN - 1)) ||
		    r->pa < last_end || r->size > ~0ULL - r->pa || r->size > ~0ULL - total)
			return 0;
		last_end = r->pa + r->size;
		total += r->size;
	}
	/* The first loan is low and the range above it is reachable by the later physmap. */
	if (first->pa + first->size > LOW_4G || l->slide != first->pa ||
	    l->ram != total || total > ~0ULL - XNU_BOOT_PHYSMAP_EXTRA ||
	    last_end > total + XNU_BOOT_PHYSMAP_EXTRA)
		return 0;
	/* Checks above bound the slide and image offsets before these additions. */
	return l->kaddr == img->vmlow - XNU_BOOT_PHYSMAP + l->slide &&
	       l->kend == page_up(img->vmhigh - XNU_BOOT_PHYSMAP + l->slide) &&
	       l->args == l->kend && l->map == l->args + XNU_BOOT_PAGE &&
	       l->dt == l->map + XNU_BOOT_PAGE && l->pml4 == l->dt + XNU_BOOT_DT_MAX &&
	       l->top == l->args + boot_block_bytes(img) &&
	       l->top + XNU_BOOT_TABLES <= first->pa + first->size &&
	       l->top + XNU_BOOT_TABLES <= XNU_BOOT_KPT_REACH;
}

/* Rebind the staged entry record to the checked image and the allocator's first
 * grant before preparing the machine. This compares ordinary data only. */
int xnu_boot_check_entry(const struct xnu_boot_entry *e, const struct xnu_boot_layout *l,
			 const struct xnu_payload *p, struct xnu_boot_ram first)
{
	if (!layout_valid(l, &p->img) || l->ranges[0].pa != first.pa || l->ranges[0].size != first.size)
		return -L_EINVAL;
	if (e->rdi != l->args || e->cr3 != l->pml4 ||
	    e->rip != p->vstart + l->slide || e->rsp != p->low_eintstack + l->slide)
		return -L_EINVAL;
	return 0;
}

/* The first-start product request contains offsets in the original loan.
 * No Linux or guest CPU register is accepted as an authority token. */
int xnu_boot_first_start(struct fki_first_start *s, const struct xnu_boot_entry *e,
			 const struct xnu_boot_layout *l, const struct xnu_payload *p,
			 struct xnu_boot_ram first, u64_t grant_id)
{
	int err;

	if (!s || !grant_id)
		return -L_EINVAL;
	err = xnu_boot_check_entry(e, l, p, first);
	if (err)
		return err;
	*s = (struct fki_first_start){
		.grant_id = grant_id, .grant_pa = first.pa, .grant_bytes = first.size,
		.entry_offset = e->rip - XNU_BOOT_PHYSMAP - first.pa,
		.stack_begin = p->low_intstack - XNU_BOOT_PHYSMAP,
		.stack_end = e->rsp - XNU_BOOT_PHYSMAP - first.pa,
		.args_offset = e->rdi - first.pa, .tables_begin = e->cr3 - first.pa,
		.tables_end = l->top - first.pa,
	};
	return 0;
}

/* Keep the original typed record and its ABI. A native BSP entry supplies
 * a staging geometry only. An owned entry has its own file-backed procedure
 * and still requires subsequent architecture admission on the Linux worker. */
int xnu_boot_owned_first_start(struct fki_first_start *s, const struct xnu_boot_entry *e,
			       const struct xnu_boot_layout *l, const struct xnu_payload *p,
			       struct xnu_boot_ram first, u64_t grant_id, unsigned int *entry_kind)
{
	u64_t direct, image;
	int err;

	if (!entry_kind)
		return -L_EINVAL;
	*entry_kind = FKI_FIRST_STAGE_ONLY;
	err = xnu_boot_first_start(s, e, l, p, first, grant_id);
	if (err)
		return err;
	err = xnu_payload_direct_entry(p, &direct);
	if (err == -L_EOPNOTSUPP)
		return 0;
	if (err)
		return err;
	image = l->kaddr - first.pa;
	if (direct < p->img.vmlow || image >= s->args_offset ||
	    direct - p->img.vmlow >= s->args_offset - image)
		return -L_EINVAL;
	s->entry_offset = image + (direct - p->img.vmlow);
	*entry_kind = FKI_FIRST_DIRECT_V1;
	return 0;
}

int xnu_boot_layout(struct xnu_boot_layout *l, const struct xnu_image *img, const struct xnu_boot_ram *ranges,
		    unsigned int nranges)
{
	zero(l, sizeof(*l));
	if (!nranges || nranges > XNU_BOOT_MAX_RANGES || !xnu_boot_kernel_range(img))
		return -L_EINVAL;
	for (unsigned int i = 0; i < nranges; i++) {
		unsigned int j = i;
		while (j && l->ranges[j - 1].pa > ranges[i].pa) {
			l->ranges[j] = l->ranges[j - 1];
			j--;
		}
		l->ranges[j] = ranges[i];
		l->ram += ranges[i].size;
	}
	l->nranges = nranges;
	l->slide = ranges[0].pa;
	l->kaddr = img->vmlow - XNU_BOOT_PHYSMAP + l->slide;
	l->kend = page_up(img->vmhigh - XNU_BOOT_PHYSMAP + l->slide);
	l->args = l->kend;
	l->map = l->args + XNU_BOOT_PAGE;
	l->dt = l->map + XNU_BOOT_PAGE;
	l->pml4 = l->dt + XNU_BOOT_DT_MAX;
	l->top = l->args + boot_block_bytes(img);
	return layout_valid(l, img) ? 0 : -L_EINVAL;
}

u64_t xnu_boot_kernel_range(const struct xnu_image *img)
{
	u64_t need;

	/* Even at slide zero, the image and all early allocations must fit. */
	if (img->vmlow < XNU_BOOT_PHYSMAP || (img->vmlow & (XNU_BOOT_PAGE - 1)) ||
	    img->vmhigh <= img->vmlow ||
	    img->vmhigh - XNU_BOOT_PHYSMAP > XNU_BOOT_KPT_REACH)
		return 0;
	need = page_up(img->vmhigh - XNU_BOOT_PHYSMAP) + boot_block_bytes(img) + XNU_BOOT_TABLES;
	if (need > XNU_BOOT_KPT_REACH)
		return 0;

	return (need + XNU_BOOT_SLIDE_ALIGN - 1) & ~(XNU_BOOT_SLIDE_ALIGN - 1);
}

/* XNULINUX 2026-12-13. No NVRAM bank or proxy is supplied on /chosen.
 * Omit /options so Monterey does not publish an unbacked IODTNVRAM. */
static int build_dt(void *buf, const struct xnu_boot_layout *l, const unsigned char seed[XNU_BOOT_SEED], u64_t fsb_hz,
		    const unsigned char *system_id, u64_t *len)
{
	/* IODeviceTreeAlloc copies the tree's property tables out of the boot data only when this names it */
	unsigned int dtmap[2] = { (unsigned int)l->dt, 0 };
	unsigned char *dtmap_end;
	struct adt a;

	adt_init(&a, buf, XNU_BOOT_DT_MAX);
	adt_node(&a, 1, fsb_hz || system_id ? 2 : 1);
	adt_prop_str(&a, "name", "device-tree");
	adt_node(&a, 2, 1);
	adt_prop_str(&a, "name", "chosen");
	adt_prop(&a, "random-seed", seed, XNU_BOOT_SEED);	/* PE_get_random_seed zeroes it once taken */
	adt_node(&a, 2, 0);
	adt_prop_str(&a, "name", "memory-map");
	adt_prop(&a, "DeviceTree", dtmap, sizeof(dtmap));
	dtmap_end = a.p;
	if (fsb_hz || system_id) {
		adt_node(&a, 1, 1);
		adt_prop_str(&a, "name", "efi");
		adt_node(&a, 1 + !!fsb_hz + !!system_id, 0);
		adt_prop_str(&a, "name", "platform");
		if (fsb_hz)
			adt_prop_u64(&a, "FSBFrequency", fsb_hz);	/* tsc_init (osfmk/i386/tsc.c) */
		if (system_id)	/* IOPlatformExpertDevice::generatePlatformUUID (iokit/Kernel/IOPlatformExpert.cpp) */
			adt_prop(&a, "system-id", system_id, 16);
	}
	if (a.err)
		return -L_ENOSPC;
	*len = adt_size(&a);
	/* Monterey DP108 consumes the serialized length, not the reserved capacity.
	 * The two-u32 property has no alignment padding; adt_prop copied it. */
	dtmap[1] = (unsigned int)*len;
	x_memcpy(dtmap_end - sizeof(dtmap), dtmap, sizeof(dtmap));
	return 0;
}

struct boot_leaf_window {
	u64_t *ptes;
	u64_t first_va, first_pa, count;
};

/* The image parser requires page-aligned segment starts and disjoint bytes.
 * Round each final partial page to its hardware granularity. A hardware PTE
 * cannot express write-only or execute-only supervisor memory here. */
static int protect_boot_range(const struct boot_leaf_window *w, u64_t va, u64_t bytes, unsigned int prot)
{
	u64_t page, pages, flags;

	if (!bytes || (va & (XNU_BOOT_PAGE - 1)) || va < w->first_va)
		return -L_EINVAL;
	page = (va - w->first_va) / XNU_BOOT_PAGE;
	pages = (bytes - 1) / XNU_BOOT_PAGE + 1;
	if (page >= w->count || pages > w->count - page)
		return -L_EINVAL;
	switch (prot) {
	case 0: flags = 0; break;
	case FKI_PROT_READ: flags = PTE_P | PTE_NX; break;
	case FKI_PROT_READ | FKI_PROT_WRITE: flags = PTE_P | PTE_W | PTE_NX; break;
	case FKI_PROT_READ | FKI_PROT_EXEC: flags = PTE_P; break;
	default: return -L_EINVAL;
	}
	for (u64_t i = page; i < page + pages; i++)
		w->ptes[i] = flags ? (w->first_pa + i * XNU_BOOT_PAGE) | flags : 0;
	return 0;
}

int xnu_boot_build(void *block, unsigned long cap, struct xnu_boot_layout *l, const struct xnu_payload *p,
		   const char *cmdline, const unsigned char seed[XNU_BOOT_SEED], u64_t fsb_hz,
		   const unsigned char *system_id, struct xnu_boot_entry *e)
{
	unsigned char *b = block;
	struct xnu_boot_args *ba = block;
	struct xnu_efi_range *mm;
	u64_t *pml4, *id, *k;
	unsigned long n = cmdline ? x_strlen(cmdline) : 0;
	unsigned int nonzero = 0;
	int err;

	if (n >= XNU_BOOT_LINE)
		return -L_EINVAL;
	for (int i = 0; i < XNU_BOOT_SEED; i++)
		nonzero |= seed[i];
	if (!nonzero)		/* XNU takes an all-zero seed for none, and panics */
		return -L_EINVAL;
	if (!p->img.file || !p->hib_text || !layout_valid(l, &p->img))
		return -L_EINVAL;
	if (cap < l->top - l->args)
		return -L_ENOSPC;
	mm = (void *)(b + (l->map - l->args));
	pml4 = (void *)(b + (l->pml4 - l->args));
	id = pml4 + 512;
	k = pml4 + 1024;
	zero(block, l->top - l->args);
	err = build_dt(b + (l->dt - l->args), l, seed, fsb_hz, system_id, &l->dt_len);
	if (err)
		return err;

	for (unsigned int i = 0; i < l->nranges; i++) {
		mm[i].Type = EFI_CONVENTIONAL;
		mm[i].PhysicalStart = l->ranges[i].pa;
		mm[i].NumberOfPages = l->ranges[i].size / XNU_BOOT_PAGE;
		mm[i].Attribute = EFI_MEMORY_WB;
	}

	/* Keep the provider's upper PDPT separate. Both aliases share every leaf,
	 * including the 4 KiB permissions in the image and EFI window. */
	u64_t pt_pa = l->pml4 + XNU_BOOT_PT_PAGES * XNU_BOOT_PAGE;
	u64_t pt_count = (l->top - pt_pa) / XNU_BOOT_PAGE;
	u64_t slot_base = image_slot_base(&p->img);
	struct boot_leaf_window window = {
		.ptes = (void *)(b + (pt_pa - l->args)),
		.first_va = XNU_BOOT_PHYSMAP + slot_base,
		.first_pa = l->slide + slot_base,
		.count = pt_count * 512,
	};
	pml4[0] = (l->pml4 + XNU_BOOT_PAGE) | PTE_P | PTE_W;
	pml4[511] = (l->pml4 + 2 * XNU_BOOT_PAGE) | PTE_P | PTE_W;
	u64_t first_end = l->ranges[0].pa + l->ranges[0].size;
	for (u64_t pa = l->ranges[0].pa; pa < first_end; pa += XNU_BOOT_SLIDE_ALIGN) {
		u64_t slot = pa / GIB;
		u64_t directory_pa = l->pml4 + (3 + slot) * XNU_BOOT_PAGE;
		u64_t *pd = (void *)(b + (directory_pa - l->args));

		id[slot] = k[slot] = directory_pa | PTE_P | PTE_W;
		u64_t *pde = &pd[(pa % GIB) / XNU_BOOT_SLIDE_ALIGN];
		if (pa >= window.first_pa && (pa - window.first_pa) / XNU_BOOT_SLIDE_ALIGN < pt_count) {
			u64_t slot_index = (pa - window.first_pa) / XNU_BOOT_SLIDE_ALIGN;

			*pde = (pt_pa + slot_index * XNU_BOOT_PAGE) | PTE_P | PTE_W;
			for (unsigned int i = 0; i < 512; i++)
				window.ptes[slot_index * 512 + i] = (pa + i * XNU_BOOT_PAGE) | PTE_P | PTE_W | PTE_NX;
		} else {
			*pde = pa | PTE_P | PTE_W | PTE_PS | PTE_NX;
		}
	}
	u64_t offset = sizeof(struct mh64);
	const struct seg64 *seg;
	while ((seg = xnu_payload_next_segment(&p->img, &offset))) {
		err = protect_boot_range(&window, seg->vmaddr, seg->vmsize, seg->initprot);
		if (err)
			return err;
	}
	err = protect_boot_range(&window, p->hib_text->addr, p->hib_text->size, FKI_PROT_READ | FKI_PROT_EXEC);
	if (!err)
		err = protect_boot_range(&window, XNU_BOOT_PHYSMAP + (l->map - l->slide), XNU_BOOT_PAGE, FKI_PROT_READ);
	if (err)
		return err;

	ba->Revision = 0;
	ba->Version = 2;
	ba->efiMode = 64;
	x_memcpy(ba->CommandLine, cmdline ? cmdline : "", n + 1);
	ba->MemoryMap = (u32_t)l->map;
	ba->MemoryMapSize = l->nranges * (u32_t)sizeof(*mm);
	ba->MemoryMapDescriptorSize = sizeof(*mm);
	ba->MemoryMapDescriptorVersion = 1;
	ba->deviceTreeP = (u32_t)l->dt;
	ba->deviceTreeLength = (u32_t)l->dt_len;
	ba->kaddr = (u32_t)l->kaddr;
	ba->ksize = (u32_t)(l->top - l->kaddr);
	ba->kslide = (u32_t)l->slide;
	ba->PhysicalMemorySize = l->ram;
	ba->FSBFrequency = fsb_hz;

	e->rip = p->vstart + l->slide;
	e->rsp = p->low_eintstack + l->slide;
	e->rdi = l->args;
	e->cr3 = l->pml4;
	return 0;
}
