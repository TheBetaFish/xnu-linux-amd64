// SPDX-License-Identifier: APSL-2.0
/* XNULINUX modification, 2026-12-11. Specify the supported early-loan layout.
 * xnu.ko: the boot environment Monterey's x86_64 kernel takes from its booter, for Hosted and XNU Fusion alike, in
 * real physical memory: the kernel slid into the first (low) RAM range as Apple's booter does with KASLR, then
 * boot_args, the EFI memory map, the flattened device tree and the bootstrap page tables vstart is entered on. Layouts
 * are xnu-8020.140.41's (pexpert/pexpert/i386/boot.h, device_tree.h, osfmk/x86_64/boot_pt.c); the placement and the
 * entry follow Beringia 39980d4 loader/boot.c (APSL-2.0), which boots x86_64 XNU this way under Linux.
 *
 * Data only: what XNU's physical memory holds when its first CPU enters vstart. The execution provider supplies the
 * RAM ranges, copies the staged image and this block to their physical addresses, adds its own transition mappings to
 * the page tables, and enters with struct xnu_boot_entry. Nothing is mapped or entered here.
 *
 * Only what is real is filled in: the command line given, the RAM ranges XNU is given, the kernel's extent and slide,
 * 64 bytes from Linux's random generator, a bus frequency if known, and this PC's SMBIOS system UUID when its firmware
 * has one. Not invented: no model, serial, ACPI or EFI tables; flags and csrActiveConfig stay zero, so SIP keeps
 * macOS's default.
 */
#pragma once
#include "xnu_payload.h"

#define XNU_BOOT_PHYSMAP	0xffffff8000000000ULL	/* VM_MIN_KERNEL_ADDRESS: ml_static_ptovirt(pa) = pa + this */
#define XNU_BOOT_PAGE		4096ULL
#define XNU_BOOT_LINE		1024			/* BOOT_LINE_LENGTH */
#define XNU_BOOT_SEED		64			/* prng_random.c: fewer bootloader seed bytes panic */
#define XNU_BOOT_DT_MAX		(16 * 1024)		/* the device tree's room (/chosen/memory-map/DeviceTree) */
#define XNU_BOOT_PD_PAGES	4ULL			/* up to 4 GiB of first-loan physical addresses */
#define XNU_BOOT_PT_PAGES	(3 + XNU_BOOT_PD_PAGES)	/* root, separate PDPTs, shared PDs */
#define XNU_BOOT_BLOCK_FIXED	((2 + XNU_BOOT_PT_PAGES) * XNU_BOOT_PAGE + XNU_BOOT_DT_MAX)
/* Absolute allocation bound for offline callers. The loader uses top - args. */
#define XNU_BOOT_BLOCK_MAX	(XNU_BOOT_BLOCK_FIXED + (XNU_BOOT_KPT_REACH / XNU_BOOT_SLIDE_ALIGN) * XNU_BOOT_PAGE)
#define XNU_BOOT_SPLIT_IMAGE 1

/* EfiMemoryRange (boot.h). */
struct xnu_efi_range {
	u32_t Type, Pad;
	u64_t PhysicalStart, VirtualStart, NumberOfPages, Attribute;
};

struct xnu_boot_video_v1 { u32_t v_baseAddr, v_display, v_rowBytes, v_width, v_height, v_depth; };
struct xnu_boot_video {
	u32_t v_display, v_rowBytes, v_width, v_height, v_depth;
	unsigned char v_rotate, v_resv_byte[3];
	u32_t v_resv[6];
	u64_t v_baseAddr;
};

/* boot_args, Version 2 (boot.h), field for field. */
struct xnu_boot_args {
	unsigned short Revision, Version;
	unsigned char efiMode, debugMode;
	unsigned short flags;
	char CommandLine[XNU_BOOT_LINE];
	u32_t MemoryMap, MemoryMapSize, MemoryMapDescriptorSize, MemoryMapDescriptorVersion;
	struct xnu_boot_video_v1 VideoV1;
	u32_t deviceTreeP, deviceTreeLength;
	u32_t kaddr, ksize;
	u32_t efiRuntimeServicesPageStart, efiRuntimeServicesPageCount;
	u64_t efiRuntimeServicesVirtualPageStart;
	u32_t efiSystemTable, kslide;
	u32_t performanceDataStart, performanceDataSize;
	u32_t keyStoreDataStart, keyStoreDataSize;
	u64_t bootMemStart, bootMemSize, PhysicalMemorySize, FSBFrequency, pciConfigSpaceBaseAddress;
	u32_t pciConfigSpaceStartBusNumber, pciConfigSpaceEndBusNumber;
	u32_t csrActiveConfig, csrCapabilities, boot_SMC_plimit;
	unsigned short bootProgressMeterStart, bootProgressMeterEnd;
	struct xnu_boot_video Video;
	u32_t apfsDataStart, apfsDataSize;
	u64_t KC_hdrs_vaddr;
	u64_t arvRootHashStart, arvRootHashSize, arvManifestStart, arvManifestSize;
	u64_t bsARVRootHashStart, bsARVRootHashSize, bsARVManifestStart, bsARVManifestSize;
	u32_t __reserved4[692];
};
_Static_assert(sizeof(struct xnu_efi_range) == 40, "EfiMemoryRange");
_Static_assert(sizeof(struct xnu_boot_args) == 4096, "boot_args");
_Static_assert(__builtin_offsetof(struct xnu_boot_args, MemoryMap) == 1032, "boot_args.MemoryMap");
_Static_assert(__builtin_offsetof(struct xnu_boot_args, deviceTreeP) == 1072, "boot_args.deviceTreeP");
_Static_assert(__builtin_offsetof(struct xnu_boot_args, efiSystemTable) == 1104, "boot_args.efiSystemTable");
_Static_assert(__builtin_offsetof(struct xnu_boot_args, KC_hdrs_vaddr) == 1256, "boot_args.KC_hdrs_vaddr");

#define XNU_BOOT_MAX_RANGES	64			/* one page of EfiMemoryRange (102) is room enough */
#define XNU_BOOT_KPT_REACH	(500ULL << 21)		/* NKPT (osfmk/i386/pmap.h) 2 MiB page tables: Idle_PTs_init */
#define XNU_BOOT_TABLES		(16ULL << 20)		/* what Idle_PTs_init allocates after kaddr + ksize (Beringia) */
#define XNU_BOOT_SLIDE_ALIGN	(2ULL << 20)		/* KASLR slides by 2 MiB pages */
#define XNU_BOOT_PHYSMAP_EXTRA	(4ULL << 30)		/* physmap_init: PhysicalMemorySize + 4 GiB */

struct xnu_boot_ram { u64_t pa, size; };

/* The boot CPU's entry into vstart, as pstart makes it (osfmk/x86_64/start.s): 64-bit, paging on. */
struct xnu_boot_entry { u64_t rip, rsp, rdi, cr3; };

/*
 * XNU's physical layout. The kernel is at physical vmaddr - XNU_BOOT_PHYSMAP + slide in ranges[0], the low range,
 * which must lie below 4 GiB; the boot data follows the kernel inside ksize: vstart maps that far early and allocates
 * from physfree = kaddr + ksize, and Idle_PTs_init maps only up to XNU_BOOT_KPT_REACH.
 */
struct xnu_boot_layout {
	u64_t slide;		/* ranges[0].pa */
	u64_t kaddr, kend;	/* the slid kernel's physical extent, page aligned */
	u64_t args, map, dt;	/* boot_args (one page), the memory map (one page), the device tree (XNU_BOOT_DT_MAX) */
	u64_t pml4;		/* PML4, identity PDPT, kernel PDPT, then shared directories and image leaf tables */
	u64_t top;		/* physfree = kaddr + ksize: the end of the boot data */
	u64_t dt_len;
	u64_t ram;		/* the RAM given, in bytes */
	unsigned int nranges;
	struct xnu_boot_ram ranges[XNU_BOOT_MAX_RANGES];	/* ascending, as firmware gives them */
};

/*
 * The size of the kernel's range for this image: the slide gap, the kernel, the boot block and what Idle_PTs_init
 * allocates after it, in 2 MiB units. The range must also start low enough for XNU_BOOT_KPT_REACH.
 * Returns zero if no first loan can fit the image.
 */
u64_t xnu_boot_kernel_range(const struct xnu_image *img);
/*
 * From the checked payload and the provider's RAM ranges (ranges[0] holds the kernel): 0, or -EINVAL (22: a range not
 * 2 MiB aligned in base and size or overlapping another, ranges[0] not the lowest or not below 4 GiB, a range ending
 * past PhysicalMemorySize + 4 GiB, the first loan too small or the kernel and its boot data past the early reach).
 */
int xnu_boot_layout(struct xnu_boot_layout *l, const struct xnu_image *img, const struct xnu_boot_ram *ranges,
		    unsigned int nranges);
/* Verify the first CPU's exact entry fields against the accepted payload, layout
 * and independently held first RAM grant. CR3 must be the untagged table address.
 * Success says nothing about page-table contents or CPU interval ownership. */
#define XNU_BOOT_HAS_ENTRY_CHECK 1
int xnu_boot_check_entry(const struct xnu_boot_entry *e, const struct xnu_boot_layout *l,
			 const struct xnu_payload *p, struct xnu_boot_ram first);

struct fki_first_start;
int xnu_boot_first_start(struct fki_first_start *start, const struct xnu_boot_entry *e,
			 const struct xnu_boot_layout *l, const struct xnu_payload *p,
			 struct xnu_boot_ram first, u64_t grant_id);

int xnu_boot_owned_first_start(struct fki_first_start *start, const struct xnu_boot_entry *e,
			       const struct xnu_boot_layout *l, const struct xnu_payload *p,
			       struct xnu_boot_ram first, u64_t grant_id, unsigned int *entry_kind);

/*
 * Build the boot block, XNU's physical [l->args, l->top), into block: boot_args, memory map, device tree and page
 * tables. fsb_hz: a known bus frequency (FSBFrequency, /efi/platform), or 0 for none. system_id: this PC's SMBIOS
 * system UUID (16 bytes, /efi/platform/system-id, from which XNU derives IOPlatformUUID), or 0 for none. Sets
 * l->dt_len and fills e.
 * 0, -EINVAL (cmdline too long, seed all zero) or -ENOSPC (block too small).
 */
int xnu_boot_build(void *block, unsigned long cap, struct xnu_boot_layout *l, const struct xnu_payload *p,
		   const char *cmdline, const unsigned char seed[XNU_BOOT_SEED], u64_t fsb_hz,
		   const unsigned char *system_id, struct xnu_boot_entry *e);
