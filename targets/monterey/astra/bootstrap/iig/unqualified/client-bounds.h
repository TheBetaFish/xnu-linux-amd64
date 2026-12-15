#ifndef XNULINUX_CLIENT_BOUNDS_PROBE_H
#define XNULINUX_CLIENT_BOUNDS_PROBE_H
#include "wire.h"
static inline bool xnu_client_ranges(const IOAddressSegment *ranges,uint32_t count)
{
    if (!ranges || !count || count>32) return false;
    uint64_t total=0;
    for (uint32_t i=0;i<count;++i) {
        uint64_t end,next;
        if (__builtin_add_overflow(ranges[i].address,ranges[i].length,&end) ||
            __builtin_add_overflow(total,ranges[i].length,&next)) return false;
        total=next;
    }
    return true;
}
static inline bool xnu_client_scalar_count(uint32_t count) { return count<=16; }
static inline bool xnu_client_scalar_result(uint32_t capacity,uint32_t count)
{ return xnu_client_scalar_count(capacity) && count<=capacity; }
#endif
