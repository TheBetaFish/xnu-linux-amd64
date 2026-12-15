/* SPDX-License-Identifier: MIT
 * XNULINUX, OpenAI Codex. Extension of the existing XNUFB001 protocol.
 * Explicit distinction between unmapped, mapped, and measured MSC.
 */
#ifndef RECOVERY_PRESENT_WIRE_H
#define RECOVERY_PRESENT_WIRE_H
#include "xnu/bsd/kern/xnufb.h"
enum { XFB_IOSTART=16, XFB_TIMING=17 };
struct xfb_timing {
    unsigned long long magic, session;
    unsigned ready, measured;
    unsigned long long msc, ust_us;
    unsigned refresh_16_16, reserved;
};
_Static_assert(sizeof(struct xfb_timing)==48, "XNUFB timing ABI");
#endif
