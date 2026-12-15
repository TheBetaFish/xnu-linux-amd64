/* SPDX-License-Identifier: BSD-2-Clause */
#ifndef XNUL_PATCH_REPORT_H
#define XNUL_PATCH_REPORT_H
#include <stdint.h>
enum xnul_patch_origin { XNUL_PATCH_TCG_MODEL=1, XNUL_PATCH_LINUX_NATIVE_REPORT, XNUL_PATCH_LINUX_VIRTUAL_REPORT };
enum xnul_patch_status { XNUL_PATCH_OK, XNUL_PATCH_INVALID };
struct xnul_patch_report {
 uint32_t origin,raw_low,raw_high,revision,valid,host_owned,hardware_qualified;
};
enum xnul_patch_status xnul_amd_patch_report(uint64_t,enum xnul_patch_origin,struct xnul_patch_report *);
#endif
