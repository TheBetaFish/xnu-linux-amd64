/* SPDX-License-Identifier: GPL-2.0-only WITH Linux-syscall-note */
#ifndef FKI_FOREIGN_WIRE_H
#define FKI_FOREIGN_WIRE_H
#include <linux/types.h>
#include <linux/ioctl.h>
struct fki_foreign_range { __u64 pa, len, cookie; };
struct fki_foreign_request { __u64 ranges, count, generation; };
#define FKI_FOREIGN_EXPORT _IOW('X', 4, struct fki_foreign_request)
#define FKI_FOREIGN_HELD _IOW('X', 5, struct fki_foreign_request)
#endif
