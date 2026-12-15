/* SPDX-License-Identifier: APSL-2.0 */
/* XNULINUX 2026-12-11. Offline x86_64 little-endian loan-plan format.
 * No pointers, register values, authority tokens or CPU page-table encodings.
 * Integers use the x86_64 data model. Copy from potentially unaligned input.
 * A reader needs authentic loan references, EFI output and a checked image
 * independently of this data. The image digest identifies bytes, not authority.
 */
#pragma once

#define XNU_LOAN_PLAN_VERSION 1U
#define XNU_LOAN_PLAN_MAX_REGIONS 256U
#define XNU_LOAN_PLAN_WB 8U /* same numeric value as the target EFI_MEMORY_WB */
enum xnu_loan_phase { XNU_LOAN_STAGING = 1, XNU_LOAN_EARLY = 2 };
enum xnu_loan_role {
	XNU_LOAN_STAGE_IMAGE = 1, XNU_LOAN_STAGE_BOOT, XNU_LOAN_SEGMENT,
	XNU_LOAN_HIB_PREFIX, XNU_LOAN_HIB_TEXT, XNU_LOAN_HIB_SUFFIX,
	XNU_LOAN_BOOT_ARGS, XNU_LOAN_EFI, XNU_LOAN_DT, XNU_LOAN_BOOT_TABLES,
	XNU_LOAN_EARLY_TABLES, XNU_LOAN_STACK
};

/* Followed by grants sorted by physical base, then region records in stage,
 * load-command, boot-object and stack order. v1 grants are exclusively
 * Linux-owned WB RAM loaned to XNU until acknowledged recall and teardown.
 * Staging permits the Linux writer until publication. Early permissions apply
 * after writers have relinquished their aliases. They confer no host mappings.
 */
struct xnu_loan_plan_header {
	unsigned char magic[4]; /* XNLP */
	unsigned short version, header_bytes, grant_bytes, region_bytes;
	unsigned short grant_count, region_count;
	unsigned char kernel_sha256[32];
	unsigned long long entry_pa, stack_start, stack_end;
};
struct xnu_loan_plan_grant { unsigned long long pa, size; };
struct xnu_loan_plan_region {
	unsigned long long pa, size; /* exact byte extent; permission compatibility is page-wide */
	char segname[16]; /* Mach-O name for SEGMENT; all other roles use zeros */
	unsigned char role, phase, permissions, cache; /* R=1, W=2, X=4 */
	unsigned short grant_index, reserved;
};

_Static_assert(sizeof(struct xnu_loan_plan_header) == 72, "loan plan header");
_Static_assert(sizeof(struct xnu_loan_plan_grant) == 16, "loan plan grant");
_Static_assert(sizeof(struct xnu_loan_plan_region) == 40, "loan plan region");
_Static_assert(__builtin_offsetof(struct xnu_loan_plan_region, role) == 32, "loan plan fields");
