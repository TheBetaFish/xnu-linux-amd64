#ifndef XNULINUX_ARRAY_BOUNDS_PROBE_H
#define XNULINUX_ARRAY_BOUNDS_PROBE_H
#include "wire.h"
static constexpr uint32_t xnu_array_max=32;
static inline bool xnu_array_count(uint32_t n) { return n>0 && n<=xnu_array_max; }
static inline bool xnu_array_result(uint32_t capacity,uint32_t count) {
    return xnu_array_count(capacity) && count<=capacity;
}
template<class T> static inline bool xnu_array_copy(T *dst,const T *src,uint32_t capacity,uint32_t count)
{
    if (!xnu_array_result(capacity,count) || (count && (!dst || !src))) return false;
    if (count) __builtin_memmove(dst,src,static_cast<size_t>(count)*sizeof(T));
    return true;
}
#endif
