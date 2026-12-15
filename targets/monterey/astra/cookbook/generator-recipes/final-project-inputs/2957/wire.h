/* XNU 8020 x86_64 wire-layout research; no production ABI change. */
#ifndef XNULINUX_WIRE_PROBE_H
#define XNULINUX_WIRE_PROBE_H
#include <DriverKit/IORPC.h>
#include <stddef.h>

struct XnuWireView {
    IORPCMessage header;
    size_t contentOffset;
    size_t wireSize;
    uint32_t descriptorCount;
};
static_assert(sizeof(IORPCMessageMach)==36 && sizeof(IORPCMessage)==24, "Monterey kernel ABI");
static_assert(sizeof(mach_msg_port_descriptor_t)==16 && sizeof(mach_msg_ool_descriptor_t)==16, "kernel descriptor widths");

/* Read bytes only, even if base is deliberately misaligned. No typed view of
 * the incoming storage escapes. Capacity is the caller's accessible extent.
 * expectedTypes is optional and must have expectedCount entries when supplied.
 * Disposition validation is a method/transport concern, not a generic rule. */
static inline bool xnu_wire_read(const void *bytes, size_t capacity, bool reply,
    const unsigned char *expectedTypes, uint32_t expectedCount, XnuWireView &out)
{
    if (!bytes || capacity < sizeof(IORPCMessageMach) + sizeof(IORPCMessage)) return false;
    const auto *base = static_cast<const unsigned char *>(bytes);
    IORPCMessageMach mach;
    __builtin_memcpy(&mach, base, sizeof(mach));
    const size_t n = mach.msgh.msgh_size;
    const uint32_t count = mach.msgh_body.msgh_descriptor_count;
    if (n > capacity || n < sizeof(mach) + sizeof(IORPCMessage)) return false;
    if (mach.msgh.msgh_id != (reply ? kIORPCVersion190615Reply : kIORPCVersion190615)) return false;
    if (count > (n - sizeof(mach) - sizeof(IORPCMessage)) / sizeof(mach_msg_port_descriptor_t)) return false;
    if (expectedTypes && count != expectedCount) return false;
    size_t off = sizeof(mach);
    for (uint32_t i=0; i<count; ++i) {
        mach_msg_port_descriptor_t desc;
        __builtin_memcpy(&desc, base+off, sizeof(desc));
        if (desc.type != MACH_MSG_PORT_DESCRIPTOR && desc.type != MACH_MSG_OOL_DESCRIPTOR) return false;
        if (expectedTypes && desc.type != expectedTypes[i]) return false;
        off += sizeof(desc);
    }
    IORPCMessage h;
    __builtin_memcpy(&h, base+off, sizeof(h));
    if (h.objectRefs > count || h.objectRefs > (n-off-sizeof(h))/sizeof(OSObjectRef)) return false;
    out.header = h;
    out.contentOffset = off;
    out.wireSize = n;
    out.descriptorCount = count;
    return true;
}
#endif
