/* iig(DriverKit-440 portable Jan  9 2026 10:49:41) generated from IOMemoryMap.iig */

#undef	IIG_IMPLEMENTATION
#define	IIG_IMPLEMENTATION 	IOMemoryMap.iig

#if KERNEL
#include <libkern/c++/OSString.h>
#else
#include <DriverKit/DriverKit.h>
#endif /* KERNEL */
#include <DriverKit/IOReturn.h>
#include <DriverKit/IOMemoryMap.h>



#if KERNEL
#include "wire.h"
#endif

#if __has_builtin(__builtin_load_member_function_pointer)
#define SimpleMemberFunctionCast(cfnty, self, func) (cfnty)__builtin_load_member_function_pointer(self, func)
#else
#define SimpleMemberFunctionCast(cfnty, self, func) ({ union { typeof(func) memfun; cfnty cfun; } pair; pair.memfun = func; pair.cfun; })
#endif


struct IOMemoryMap__CopyState_Msg_Content
{
    IORPCMessage __hdr;
    OSObjectRef  __object;
};
#pragma pack(4)
struct IOMemoryMap__CopyState_Msg
{
    IORPCMessageMach           mach;
    mach_msg_port_descriptor_t __object__descriptor;
};
struct IOMemoryMap__CopyState_Msg_With_Content
{
    IORPCMessageMach           mach;
    mach_msg_port_descriptor_t __object__descriptor;
    unsigned char content[sizeof(IOMemoryMap__CopyState_Msg_Content)];
};
#pragma pack()
#define IOMemoryMap__CopyState_Msg_ObjRefs (1)

struct IOMemoryMap__CopyState_Rpl_Content
{
    IORPCMessage __hdr;
    _IOMemoryMapPrivateState  state;
};
#pragma pack(4)
struct IOMemoryMap__CopyState_Rpl
{
    IORPCMessageMach           mach;
};
struct IOMemoryMap__CopyState_Rpl_With_Content
{
    IORPCMessageMach           mach;
    unsigned char content[sizeof(IOMemoryMap__CopyState_Rpl_Content)];
};
#pragma pack()
#define IOMemoryMap__CopyState_Rpl_ObjRefs (0)


typedef union
{
    const IORPC rpc;
    struct
    {
        const struct IOMemoryMap__CopyState_Msg_With_Content * message;
        struct IOMemoryMap__CopyState_Rpl_With_Content       * reply;
        uint32_t sendSize;
        uint32_t replySize;
    };
} IOMemoryMap__CopyState_Invocation;
#if !KERNEL
extern OSMetaClass * gOSContainerMetaClass;
extern OSMetaClass * gOSDataMetaClass;
extern OSMetaClass * gOSNumberMetaClass;
extern OSMetaClass * gOSStringMetaClass;
extern OSMetaClass * gOSBooleanMetaClass;
extern OSMetaClass * gOSDictionaryMetaClass;
extern OSMetaClass * gOSArrayMetaClass;
extern OSMetaClass * gOSSetMetaClass;
extern OSMetaClass * gOSOrderedSetMetaClass;
extern OSMetaClass * gIODispatchQueueMetaClass;
#endif /* !KERNEL */

#if !KERNEL

#define IOMemoryMap_QueueNames  ""

#define IOMemoryMap_MethodNames  ""

#define IOMemoryMapMetaClass_MethodNames  ""

struct OSClassDescription_IOMemoryMap_t
{
    OSClassDescription base;
    uint64_t           methodOptions[2 * 0];
    uint64_t           metaMethodOptions[2 * 0];
    char               queueNames[sizeof(IOMemoryMap_QueueNames)];
    char               methodNames[sizeof(IOMemoryMap_MethodNames)];
    char               metaMethodNames[sizeof(IOMemoryMapMetaClass_MethodNames)];
};

const struct OSClassDescription_IOMemoryMap_t
OSClassDescription_IOMemoryMap =
{
    .base =
    {
        .descriptionSize         = sizeof(OSClassDescription_IOMemoryMap_t),
        .name                    = "IOMemoryMap",
        .superName               = "OSObject",
        .methodOptionsSize       = 2 * sizeof(uint64_t) * 0,
        .methodOptionsOffset     = __builtin_offsetof(struct OSClassDescription_IOMemoryMap_t, methodOptions),
        .metaMethodOptionsSize   = 2 * sizeof(uint64_t) * 0,
        .metaMethodOptionsOffset = __builtin_offsetof(struct OSClassDescription_IOMemoryMap_t, metaMethodOptions),
        .queueNamesSize       = sizeof(IOMemoryMap_QueueNames),
        .queueNamesOffset     = __builtin_offsetof(struct OSClassDescription_IOMemoryMap_t, queueNames),
        .methodNamesSize         = sizeof(IOMemoryMap_MethodNames),
        .methodNamesOffset       = __builtin_offsetof(struct OSClassDescription_IOMemoryMap_t, methodNames),
        .metaMethodNamesSize     = sizeof(IOMemoryMapMetaClass_MethodNames),
        .metaMethodNamesOffset   = __builtin_offsetof(struct OSClassDescription_IOMemoryMap_t, metaMethodNames),
        .flags                   = 1*kOSClassCanRemote,
        .resv1                   = {0},
    },
    .methodOptions =
    {
    },
    .metaMethodOptions =
    {
    },
    .queueNames      = IOMemoryMap_QueueNames,
    .methodNames     = IOMemoryMap_MethodNames,
    .metaMethodNames = IOMemoryMapMetaClass_MethodNames,
};

OSMetaClass * gIOMemoryMapMetaClass;

static kern_return_t
IOMemoryMap_New(OSMetaClass * instance);

const OSClassLoadInformation
IOMemoryMap_Class = 
{
    .description       = &OSClassDescription_IOMemoryMap.base,
    .metaPointer       = &gIOMemoryMapMetaClass,
    .version           = 1,
    .instanceSize      = sizeof(IOMemoryMap),

    .resv2             = {0},

    .New               = &IOMemoryMap_New,
    .resv3             = {0},

};

extern const void * const
gIOMemoryMap_Declaration;
const void * const
gIOMemoryMap_Declaration
__attribute__((used,visibility("hidden"),section("__DATA_CONST,__osclassinfo,regular,no_dead_strip"),no_sanitize("address")))
    = &IOMemoryMap_Class;

static kern_return_t
IOMemoryMap_New(OSMetaClass * instance)
{
    if (!new(instance) IOMemoryMapMetaClass) return (kIOReturnNoMemory);
    return (kIOReturnSuccess);
}

kern_return_t
IOMemoryMapMetaClass::New(OSObject * instance)
{
    if (!new(instance) IOMemoryMap) return (kIOReturnNoMemory);
    return (kIOReturnSuccess);
}

#endif /* !KERNEL */

#if !KERNEL
#error Kernel-only experimental implementation
#endif
static_assert(sizeof(IOMemoryMap__CopyState_Msg_With_Content) == 84, "wire layout");
static_assert(alignof(IOMemoryMap__CopyState_Msg_With_Content) == 4, "wire layout");
static_assert(__builtin_offsetof(IOMemoryMap__CopyState_Msg_With_Content,content) == 52, "wire layout");
static_assert(sizeof(IOMemoryMap__CopyState_Rpl_With_Content) == 92, "wire layout");
static_assert(alignof(IOMemoryMap__CopyState_Rpl_With_Content) == 4, "wire layout");
static_assert(__builtin_offsetof(IOMemoryMap__CopyState_Rpl_With_Content,content) == 36, "wire layout");
static_assert(sizeof(_IOMemoryMapPrivateState)==32 && alignof(_IOMemoryMapPrivateState)==8, "state ABI");
static_assert(__builtin_offsetof(_IOMemoryMapPrivateState,length)==0, "state ABI");
static_assert(__builtin_offsetof(_IOMemoryMapPrivateState,offset)==8, "state ABI");
static_assert(__builtin_offsetof(_IOMemoryMapPrivateState,options)==16, "state ABI");
static_assert(__builtin_offsetof(_IOMemoryMapPrivateState,address)==24, "state ABI");
#define MESSAGE_CONTENT(__field) (requestContent.__field)

kern_return_t
IOMemoryMap::Dispatch(const IORPC rpc)
{
    return _Dispatch(this, rpc);
}

kern_return_t
IOMemoryMap::_Dispatch(IOMemoryMap * self, const IORPC rpc)
{
    kern_return_t ret = kIOReturnUnsupported;
#if KERNEL
    XnuWireView view = {};
    if (!xnu_wire_read(rpc.message, rpc.sendSize, false, nullptr, 0, view)) return kIOReturnIPCError;
    switch (view.header.msgid)
#else
    IORPCMessage * msg = IORPCMessageFromMach(rpc.message, false);
    if (!msg) return kIOReturnIPCError;
    switch (msg->msgid)
#endif
    {
#if KERNEL
        case IOMemoryMap__CopyState_ID:
        {
            ret = IOMemoryMap::_CopyState_Invoke(rpc, self, +[](OSMetaClassBase *target, _IOMemoryMapPrivateState * state) -> kern_return_t { return static_cast<IOMemoryMap *>(target)->_CopyState_Impl(state); });
            break;
        }
#endif /* !KERNEL */

        default:
            ret = OSObject::_Dispatch(self, rpc);
            break;
    }

    return (ret);
}

#if KERNEL
kern_return_t
IOMemoryMap::MetaClass::Dispatch(const IORPC rpc)
{
#else /* KERNEL */
kern_return_t
IOMemoryMapMetaClass::Dispatch(const IORPC rpc)
{
#endif /* !KERNEL */

    kern_return_t ret = kIOReturnUnsupported;
#if KERNEL
    XnuWireView view = {};
    if (!xnu_wire_read(rpc.message, rpc.sendSize, false, nullptr, 0, view)) return kIOReturnIPCError;
    switch (view.header.msgid)
#else
    IORPCMessage * msg = IORPCMessageFromMach(rpc.message, false);
    if (!msg) return kIOReturnIPCError;
    switch (msg->msgid)
#endif
    {

        default:
            ret = OSMetaClassBase::Dispatch(rpc);
            break;
    }

    return (ret);
}

kern_return_t
IOMemoryMap::_CopyState(
        _IOMemoryMapPrivateState * state,
        OSDispatchMethod supermethod)
{
    kern_return_t ret;
    union
    {
        IOMemoryMap__CopyState_Msg_With_Content msg;
        struct
        {
            IOMemoryMap__CopyState_Rpl_With_Content rpl;
            mach_msg_max_trailer_t trailer;
        } rpl;
    } buf;
    struct IOMemoryMap__CopyState_Msg_With_Content * msg = &buf.msg;
    struct IOMemoryMap__CopyState_Rpl_With_Content * rpl = &buf.rpl.rpl;

    IOMemoryMap__CopyState_Msg_Content requestContent = {};
    IOMemoryMap__CopyState_Rpl_Content replyContent = {};
    memset(msg, 0, sizeof(*msg));
    msg->mach.msgh.msgh_id   = kIORPCVersion190615;
    msg->mach.msgh.msgh_size = sizeof(*msg);
    requestContent.__hdr.flags = 0*kIORPCMessageOneway
                             | 1*kIORPCMessageSimpleReply
                             | 0*kIORPCMessageLocalHost
                             | 0*kIORPCMessageOnqueue;
    requestContent.__hdr.msgid = IOMemoryMap__CopyState_ID;
    requestContent.__object = (OSObjectRef) this;
    requestContent.__hdr.objectRefs = IOMemoryMap__CopyState_Msg_ObjRefs;
    msg->mach.msgh_body.msgh_descriptor_count = 1;

    msg->__object__descriptor.type = MACH_MSG_PORT_DESCRIPTOR;

    __builtin_memcpy(msg->content, &requestContent, sizeof(requestContent));
    IORPC rpc = { .message = &buf.msg.mach, .reply = &buf.rpl.rpl.mach, .sendSize = sizeof(buf.msg), .replySize = sizeof(buf.rpl) };
    if (supermethod) ret = supermethod((OSObject *)this, rpc);
    else             ret = ((OSObject *)this)->Invoke(rpc);

    if (kIOReturnSuccess == ret) {
        XnuWireView view = {};
        if (!xnu_wire_read(rpl, sizeof(buf.rpl), true, nullptr, 0, view) ||
            view.descriptorCount != 0 || view.wireSize != sizeof(*rpl) ||
            view.contentOffset != __builtin_offsetof(IOMemoryMap__CopyState_Rpl_With_Content, content))
            return kIOReturnIPCError;
        __builtin_memcpy(&replyContent, rpl->content, sizeof(replyContent));
    }
    if (kIOReturnSuccess == ret)
    do {
        {
            if (rpl->mach.msgh.msgh_size                  != sizeof(*rpl)) { ret = kIOReturnIPCError; break; };
            if (replyContent.__hdr.msgid                  != IOMemoryMap__CopyState_ID) { ret = kIOReturnIPCError; break; };
            if (rpl->mach.msgh_body.msgh_descriptor_count != 0) { ret = kIOReturnIPCError; break; };
            if (IOMemoryMap__CopyState_Rpl_ObjRefs   != replyContent.__hdr.objectRefs) { ret = kIOReturnIPCError; break; };
        }
    }
    while (false);
    if (kIOReturnSuccess == ret)
    {
        if (state) *state = replyContent.state;
    }


    return (ret);
}

kern_return_t
IOMemoryMap::_CopyState_Invoke(const IORPC _rpc,
        OSMetaClassBase * target,
        _CopyState_Handler func)
{
    const IORPC &rpc = _rpc;
    const unsigned char requestTypes[] = {MACH_MSG_PORT_DESCRIPTOR};
    XnuWireView view = {};
    if (!target || !func || !rpc.message || (reinterpret_cast<uintptr_t>(rpc.message) % 4) ||
        !rpc.reply || (reinterpret_cast<uintptr_t>(rpc.reply) % 4) ||
        rpc.replySize < sizeof(IOMemoryMap__CopyState_Rpl_With_Content) ||
        !xnu_wire_read(rpc.message, rpc.sendSize, false, requestTypes, 1, view) ||
        view.wireSize < sizeof(IOMemoryMap__CopyState_Msg_With_Content) ||
        view.contentOffset != __builtin_offsetof(IOMemoryMap__CopyState_Msg_With_Content, content) ||
        view.header.objectRefs != IOMemoryMap__CopyState_Msg_ObjRefs ||
        view.header.msgid != IOMemoryMap__CopyState_ID || (view.header.flags & kIORPCMessageOneway))
        return kIOReturnIPCError;
    auto *reply = reinterpret_cast<IOMemoryMap__CopyState_Rpl_With_Content *>(rpc.reply);
    IOMemoryMap__CopyState_Rpl_Content replyContent = {};
    kern_return_t ret;
    ret = (*func)(target,
        &replyContent.state);

    if (kIOReturnSuccess != ret) return (ret);

    replyContent.__hdr.msgid = IOMemoryMap__CopyState_ID;
    replyContent.__hdr.flags = kIORPCMessageOneway;
    reply->mach.msgh.msgh_id   = kIORPCVersion190615Reply;
    reply->mach.msgh.msgh_size = sizeof(*reply);
    reply->mach.msgh_body.msgh_descriptor_count = 0;
    replyContent.__hdr.objectRefs = IOMemoryMap__CopyState_Rpl_ObjRefs;

    __builtin_memcpy(reply->content, &replyContent, sizeof(replyContent));
    return (ret);
}



