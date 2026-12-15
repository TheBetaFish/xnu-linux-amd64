#ifndef XNULINUX_REPLY_REUSE_PROBE_H
#define XNULINUX_REPLY_REUSE_PROBE_H
#include "wire.h"
struct XnuReplyWork {
    IORPC next;
    OSObjectRef object;
};
/* A successful INVOKEREPLY is an ordinary request stored in the reply area.
 * No version conversion, object ownership transfer, or dispatch in this helper. */
static inline bool xnu_reply_work(const IORPC &rpc, XnuReplyWork &out)
{
    XnuWireView view = {};
    if (!rpc.reply || reinterpret_cast<uintptr_t>(rpc.reply)%4 ||
        !xnu_wire_read(rpc.reply,rpc.replySize,false,nullptr,0,view) ||
        !view.descriptorCount || !view.header.objectRefs ||
        !(view.header.flags & kIORPCMessageOneway) ||
        (view.header.flags & kIORPCMessageError)) return false;
    const auto *base=static_cast<const unsigned char *>(static_cast<const void *>(rpc.reply));
    mach_msg_port_descriptor_t first;
    __builtin_memcpy(&first,base+sizeof(IORPCMessageMach),sizeof(first));
    if (first.type != MACH_MSG_PORT_DESCRIPTOR) return false;
    OSObjectRef object;
    __builtin_memcpy(&object,base+view.contentOffset+sizeof(IORPCMessage),sizeof(object));
    if (!object) return false;
    out.next={rpc.reply,nullptr,static_cast<uint32_t>(view.wireSize),0};
    out.object=object;
    return true;
}
#endif
