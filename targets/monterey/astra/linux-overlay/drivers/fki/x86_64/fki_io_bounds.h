/* SPDX-License-Identifier: GPL-2.0-only */
#ifndef FKI_IO_BOUNDS_H
#define FKI_IO_BOUNDS_H
#include "fki.h"
/* A byte count and the exclusive end must fit signed 64-bit Linux loff_t. */
static inline int fki_io_range_ok(fki_u64 off, fki_u64 len)
{
 const fki_u64 limit = 0x7fffffffffffffffULL;
 return off <= limit && len <= limit - off;
}
#endif
