/* iig(DriverKit-440 portable Jan  9 2026 10:49:41) generated from IOBufferMemoryDescriptor.iig */

#undef	IIG_IMPLEMENTATION
#define	IIG_IMPLEMENTATION 	IOBufferMemoryDescriptor.iig

#if KERNEL
#include <libkern/c++/OSString.h>
#else
#include <DriverKit/DriverKit.h>
#endif /* KERNEL */
#include <DriverKit/IOReturn.h>
#include <DriverKit/IOBufferMemoryDescriptor.h>



#if KERNEL
#include "wire.h"
#endif

#if __has_builtin(__builtin_load_member_function_pointer)
#define SimpleMemberFunctionCast(cfnty, self, func) (cfnty)__builtin_load_member_function_pointer(self, func)
#else
#define SimpleMemberFunctionCast(cfnty, self, func) ({ union { typeof(func) memfun; cfnty cfun; } pair; pair.memfun = func; pair.cfun; })
#endif


struct IOBufferMemoryDescriptor_Create_Msg_Content
{
    IORPCMessage __hdr;
    OSObjectRef  __object;
    uint64_t  options;
    uint64_t  capacity;
    uint64_t  alignment;
};
#pragma pack(4)
struct IOBufferMemoryDescriptor_Create_Msg
{
    IORPCMessageMach           mach;
    mach_msg_port_descriptor_t __object__descriptor;
};
struct IOBufferMemoryDescriptor_Create_Msg_With_Content
{
    IORPCMessageMach           mach;
    mach_msg_port_descriptor_t __object__descriptor;
    unsigned char content[sizeof(IOBufferMemoryDescriptor_Create_Msg_Content)];
};
#pragma pack()
#define IOBufferMemoryDescriptor_Create_Msg_ObjRefs (1)

struct IOBufferMemoryDescriptor_Create_Rpl_Content
{
    IORPCMessage __hdr;
    OSObjectRef  memory;
};
#pragma pack(4)
struct IOBufferMemoryDescriptor_Create_Rpl
{
    IORPCMessageMach           mach;
    mach_msg_port_descriptor_t memory__descriptor;
};
struct IOBufferMemoryDescriptor_Create_Rpl_With_Content
{
    IORPCMessageMach           mach;
    mach_msg_port_descriptor_t memory__descriptor;
    unsigned char content[sizeof(IOBufferMemoryDescriptor_Create_Rpl_Content)];
};
#pragma pack()
#define IOBufferMemoryDescriptor_Create_Rpl_ObjRefs (1)


typedef union
{
    const IORPC rpc;
    struct
    {
        const struct IOBufferMemoryDescriptor_Create_Msg_With_Content * message;
        struct IOBufferMemoryDescriptor_Create_Rpl_With_Content       * reply;
        uint32_t sendSize;
        uint32_t replySize;
    };
} IOBufferMemoryDescriptor_Create_Invocation;
struct IOBufferMemoryDescriptor_SetLength_Msg_Content
{
    IORPCMessage __hdr;
    OSObjectRef  __object;
    uint64_t  length;
};
#pragma pack(4)
struct IOBufferMemoryDescriptor_SetLength_Msg
{
    IORPCMessageMach           mach;
    mach_msg_port_descriptor_t __object__descriptor;
};
struct IOBufferMemoryDescriptor_SetLength_Msg_With_Content
{
    IORPCMessageMach           mach;
    mach_msg_port_descriptor_t __object__descriptor;
    unsigned char content[sizeof(IOBufferMemoryDescriptor_SetLength_Msg_Content)];
};
#pragma pack()
#define IOBufferMemoryDescriptor_SetLength_Msg_ObjRefs (1)

struct IOBufferMemoryDescriptor_SetLength_Rpl_Content
{
    IORPCMessage __hdr;
};
#pragma pack(4)
struct IOBufferMemoryDescriptor_SetLength_Rpl
{
    IORPCMessageMach           mach;
};
struct IOBufferMemoryDescriptor_SetLength_Rpl_With_Content
{
    IORPCMessageMach           mach;
    unsigned char content[sizeof(IOBufferMemoryDescriptor_SetLength_Rpl_Content)];
};
#pragma pack()
#define IOBufferMemoryDescriptor_SetLength_Rpl_ObjRefs (0)


typedef union
{
    const IORPC rpc;
    struct
    {
        const struct IOBufferMemoryDescriptor_SetLength_Msg_With_Content * message;
        struct IOBufferMemoryDescriptor_SetLength_Rpl_With_Content       * reply;
        uint32_t sendSize;
        uint32_t replySize;
    };
} IOBufferMemoryDescriptor_SetLength_Invocation;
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
extern OSMetaClass * gIOServiceMetaClass;
extern OSMetaClass * gIOMemoryMapMetaClass;
#endif /* !KERNEL */

#if !KERNEL

#define IOBufferMemoryDescriptor_QueueNames  ""

#define IOBufferMemoryDescriptor_MethodNames  ""

#define IOBufferMemoryDescriptorMetaClass_MethodNames  ""

struct OSClassDescription_IOBufferMemoryDescriptor_t
{
    OSClassDescription base;
    uint64_t           methodOptions[2 * 0];
    uint64_t           metaMethodOptions[2 * 0];
    char               queueNames[sizeof(IOBufferMemoryDescriptor_QueueNames)];
    char               methodNames[sizeof(IOBufferMemoryDescriptor_MethodNames)];
    char               metaMethodNames[sizeof(IOBufferMemoryDescriptorMetaClass_MethodNames)];
};

const struct OSClassDescription_IOBufferMemoryDescriptor_t
OSClassDescription_IOBufferMemoryDescriptor =
{
    .base =
    {
        .descriptionSize         = sizeof(OSClassDescription_IOBufferMemoryDescriptor_t),
        .name                    = "IOBufferMemoryDescriptor",
        .superName               = "IOMemoryDescriptor",
        .methodOptionsSize       = 2 * sizeof(uint64_t) * 0,
        .methodOptionsOffset     = __builtin_offsetof(struct OSClassDescription_IOBufferMemoryDescriptor_t, methodOptions),
        .metaMethodOptionsSize   = 2 * sizeof(uint64_t) * 0,
        .metaMethodOptionsOffset = __builtin_offsetof(struct OSClassDescription_IOBufferMemoryDescriptor_t, metaMethodOptions),
        .queueNamesSize       = sizeof(IOBufferMemoryDescriptor_QueueNames),
        .queueNamesOffset     = __builtin_offsetof(struct OSClassDescription_IOBufferMemoryDescriptor_t, queueNames),
        .methodNamesSize         = sizeof(IOBufferMemoryDescriptor_MethodNames),
        .methodNamesOffset       = __builtin_offsetof(struct OSClassDescription_IOBufferMemoryDescriptor_t, methodNames),
        .metaMethodNamesSize     = sizeof(IOBufferMemoryDescriptorMetaClass_MethodNames),
        .metaMethodNamesOffset   = __builtin_offsetof(struct OSClassDescription_IOBufferMemoryDescriptor_t, metaMethodNames),
        .flags                   = 1*kOSClassCanRemote,
        .resv1                   = {0},
    },
    .methodOptions =
    {
    },
    .metaMethodOptions =
    {
    },
    .queueNames      = IOBufferMemoryDescriptor_QueueNames,
    .methodNames     = IOBufferMemoryDescriptor_MethodNames,
    .metaMethodNames = IOBufferMemoryDescriptorMetaClass_MethodNames,
};

OSMetaClass * gIOBufferMemoryDescriptorMetaClass;

static kern_return_t
IOBufferMemoryDescriptor_New(OSMetaClass * instance);

const OSClassLoadInformation
IOBufferMemoryDescriptor_Class = 
{
    .description       = &OSClassDescription_IOBufferMemoryDescriptor.base,
    .metaPointer       = &gIOBufferMemoryDescriptorMetaClass,
    .version           = 1,
    .instanceSize      = sizeof(IOBufferMemoryDescriptor),

    .resv2             = {0},

    .New               = &IOBufferMemoryDescriptor_New,
    .resv3             = {0},

};

extern const void * const
gIOBufferMemoryDescriptor_Declaration;
const void * const
gIOBufferMemoryDescriptor_Declaration
__attribute__((used,visibility("hidden"),section("__DATA_CONST,__osclassinfo,regular,no_dead_strip"),no_sanitize("address")))
    = &IOBufferMemoryDescriptor_Class;

static kern_return_t
IOBufferMemoryDescriptor_New(OSMetaClass * instance)
{
    if (!new(instance) IOBufferMemoryDescriptorMetaClass) return (kIOReturnNoMemory);
    return (kIOReturnSuccess);
}

kern_return_t
IOBufferMemoryDescriptorMetaClass::New(OSObject * instance)
{
    if (!new(instance) IOBufferMemoryDescriptor) return (kIOReturnNoMemory);
    return (kIOReturnSuccess);
}

#endif /* !KERNEL */

#if !KERNEL
#error Kernel-only experimental implementation
#endif
static_assert(sizeof(IOBufferMemoryDescriptor_Create_Msg_With_Content) == 108, "wire layout");
static_assert(alignof(IOBufferMemoryDescriptor_Create_Msg_With_Content) == 4, "wire layout");
static_assert(__builtin_offsetof(IOBufferMemoryDescriptor_Create_Msg_With_Content,content) == 52, "wire layout");
static_assert(sizeof(IOBufferMemoryDescriptor_Create_Rpl_With_Content) == 84, "wire layout");
static_assert(alignof(IOBufferMemoryDescriptor_Create_Rpl_With_Content) == 4, "wire layout");
static_assert(__builtin_offsetof(IOBufferMemoryDescriptor_Create_Rpl_With_Content,content) == 52, "wire layout");
static_assert(sizeof(IOBufferMemoryDescriptor_SetLength_Msg_With_Content) == 92, "wire layout");
static_assert(alignof(IOBufferMemoryDescriptor_SetLength_Msg_With_Content) == 4, "wire layout");
static_assert(__builtin_offsetof(IOBufferMemoryDescriptor_SetLength_Msg_With_Content,content) == 52, "wire layout");
static_assert(sizeof(IOBufferMemoryDescriptor_SetLength_Rpl_With_Content) == 60, "wire layout");
static_assert(alignof(IOBufferMemoryDescriptor_SetLength_Rpl_With_Content) == 4, "wire layout");
static_assert(__builtin_offsetof(IOBufferMemoryDescriptor_SetLength_Rpl_With_Content,content) == 36, "wire layout");
#define MESSAGE_CONTENT(__field) (requestContent.__field)

kern_return_t
IOBufferMemoryDescriptor::Dispatch(const IORPC rpc)
{
    return _Dispatch(this, rpc);
}

kern_return_t
IOBufferMemoryDescriptor::_Dispatch(IOBufferMemoryDescriptor * self, const IORPC rpc)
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
        case IOBufferMemoryDescriptor_SetLength_ID:
        {
            ret = IOBufferMemoryDescriptor::SetLength_Invoke(rpc, self, +[](OSMetaClassBase *target, uint64_t length) -> kern_return_t { return static_cast<IOBufferMemoryDescriptor *>(target)->SetLength_Impl(length); });
            break;
        }
#endif /* !KERNEL */

        default:
            ret = IOMemoryDescriptor::_Dispatch(self, rpc);
            break;
    }

    return (ret);
}

#if KERNEL
kern_return_t
IOBufferMemoryDescriptor::MetaClass::Dispatch(const IORPC rpc)
{
#else /* KERNEL */
kern_return_t
IOBufferMemoryDescriptorMetaClass::Dispatch(const IORPC rpc)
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
#if KERNEL
        case IOBufferMemoryDescriptor_Create_ID:
            ret = IOBufferMemoryDescriptor::Create_Invoke(rpc, &IOBufferMemoryDescriptor::Create_Impl);
            break;
#endif /* !KERNEL */

        default:
            ret = OSMetaClassBase::Dispatch(rpc);
            break;
    }

    return (ret);
}

kern_return_t
IOBufferMemoryDescriptor::Create(
        uint64_t options,
        uint64_t capacity,
        uint64_t alignment,
        IOBufferMemoryDescriptor ** memory)
{
    kern_return_t ret;
    union
    {
        IOBufferMemoryDescriptor_Create_Msg_With_Content msg;
        struct
        {
            IOBufferMemoryDescriptor_Create_Rpl_With_Content rpl;
            mach_msg_max_trailer_t trailer;
        } rpl;
    } buf;
    struct IOBufferMemoryDescriptor_Create_Msg_With_Content * msg = &buf.msg;
    struct IOBufferMemoryDescriptor_Create_Rpl_With_Content * rpl = &buf.rpl.rpl;

    IOBufferMemoryDescriptor_Create_Msg_Content requestContent = {};
    IOBufferMemoryDescriptor_Create_Rpl_Content replyContent = {};
    memset(msg, 0, sizeof(*msg));
    msg->mach.msgh.msgh_id   = kIORPCVersion190615;
    msg->mach.msgh.msgh_size = sizeof(*msg);
    requestContent.__hdr.flags = 0*kIORPCMessageOneway
                             | 0*kIORPCMessageSimpleReply
                             | 0*kIORPCMessageLocalHost
                             | 0*kIORPCMessageOnqueue;
    requestContent.__hdr.msgid = IOBufferMemoryDescriptor_Create_ID;
    requestContent.__object = (OSObjectRef) OSTypeID(IOBufferMemoryDescriptor);
    requestContent.__hdr.objectRefs = IOBufferMemoryDescriptor_Create_Msg_ObjRefs;
    msg->mach.msgh_body.msgh_descriptor_count = 1;

    msg->__object__descriptor.type = MACH_MSG_PORT_DESCRIPTOR;

    requestContent.options = options;

    requestContent.capacity = capacity;

    requestContent.alignment = alignment;

    __builtin_memcpy(msg->content, &requestContent, sizeof(requestContent));
    IORPC rpc = { .message = &buf.msg.mach, .reply = &buf.rpl.rpl.mach, .sendSize = sizeof(buf.msg), .replySize = sizeof(buf.rpl) };
    ret = OSMTypeID(IOBufferMemoryDescriptor)->Invoke(rpc);

    if (kIOReturnSuccess == ret) {
        XnuWireView view = {};
        const unsigned char replyTypes[] = {MACH_MSG_PORT_DESCRIPTOR};
        if (!xnu_wire_read(rpl, sizeof(buf.rpl), true, replyTypes, 1, view) ||
            view.descriptorCount != 1 || view.wireSize != sizeof(*rpl) ||
            view.contentOffset != __builtin_offsetof(IOBufferMemoryDescriptor_Create_Rpl_With_Content, content))
            return kIOReturnIPCError;
        __builtin_memcpy(&replyContent, rpl->content, sizeof(replyContent));
    }
    if (kIOReturnSuccess == ret)
    do {
        {
            if (rpl->mach.msgh.msgh_size                  != sizeof(*rpl)) { ret = kIOReturnIPCError; break; };
            if (replyContent.__hdr.msgid                  != IOBufferMemoryDescriptor_Create_ID) { ret = kIOReturnIPCError; break; };
            if (rpl->mach.msgh_body.msgh_descriptor_count != 1) { ret = kIOReturnIPCError; break; };
            if (IOBufferMemoryDescriptor_Create_Rpl_ObjRefs   != replyContent.__hdr.objectRefs) { ret = kIOReturnIPCError; break; };
        }
    }
    while (false);
    if (kIOReturnSuccess == ret)
    {
        *memory = OSDynamicCast(IOBufferMemoryDescriptor, (OSObject *) replyContent.memory);
        if (replyContent.memory && !*memory) ret = kIOReturnBadArgument;
    }


    return (ret);
}

kern_return_t
IOBufferMemoryDescriptor::SetLength(
        uint64_t length,
        OSDispatchMethod supermethod)
{
    kern_return_t ret;
    union
    {
        IOBufferMemoryDescriptor_SetLength_Msg_With_Content msg;
        struct
        {
            IOBufferMemoryDescriptor_SetLength_Rpl_With_Content rpl;
            mach_msg_max_trailer_t trailer;
        } rpl;
    } buf;
    struct IOBufferMemoryDescriptor_SetLength_Msg_With_Content * msg = &buf.msg;
    struct IOBufferMemoryDescriptor_SetLength_Rpl_With_Content * rpl = &buf.rpl.rpl;

    IOBufferMemoryDescriptor_SetLength_Msg_Content requestContent = {};
    IOBufferMemoryDescriptor_SetLength_Rpl_Content replyContent = {};
    memset(msg, 0, sizeof(*msg));
    msg->mach.msgh.msgh_id   = kIORPCVersion190615;
    msg->mach.msgh.msgh_size = sizeof(*msg);
    requestContent.__hdr.flags = 0*kIORPCMessageOneway
                             | 1*kIORPCMessageSimpleReply
                             | 0*kIORPCMessageLocalHost
                             | 0*kIORPCMessageOnqueue;
    requestContent.__hdr.msgid = IOBufferMemoryDescriptor_SetLength_ID;
    requestContent.__object = (OSObjectRef) this;
    requestContent.__hdr.objectRefs = IOBufferMemoryDescriptor_SetLength_Msg_ObjRefs;
    msg->mach.msgh_body.msgh_descriptor_count = 1;

    msg->__object__descriptor.type = MACH_MSG_PORT_DESCRIPTOR;

    requestContent.length = length;

    __builtin_memcpy(msg->content, &requestContent, sizeof(requestContent));
    IORPC rpc = { .message = &buf.msg.mach, .reply = &buf.rpl.rpl.mach, .sendSize = sizeof(buf.msg), .replySize = sizeof(buf.rpl) };
    if (supermethod) ret = supermethod((OSObject *)this, rpc);
    else             ret = ((OSObject *)this)->Invoke(rpc);

    if (kIOReturnSuccess == ret) {
        XnuWireView view = {};
        if (!xnu_wire_read(rpl, sizeof(buf.rpl), true, nullptr, 0, view) ||
            view.descriptorCount != 0 || view.wireSize != sizeof(*rpl) ||
            view.contentOffset != __builtin_offsetof(IOBufferMemoryDescriptor_SetLength_Rpl_With_Content, content))
            return kIOReturnIPCError;
        __builtin_memcpy(&replyContent, rpl->content, sizeof(replyContent));
    }
    if (kIOReturnSuccess == ret)
    do {
        {
            if (rpl->mach.msgh.msgh_size                  != sizeof(*rpl)) { ret = kIOReturnIPCError; break; };
            if (replyContent.__hdr.msgid                  != IOBufferMemoryDescriptor_SetLength_ID) { ret = kIOReturnIPCError; break; };
            if (rpl->mach.msgh_body.msgh_descriptor_count != 0) { ret = kIOReturnIPCError; break; };
            if (IOBufferMemoryDescriptor_SetLength_Rpl_ObjRefs   != replyContent.__hdr.objectRefs) { ret = kIOReturnIPCError; break; };
        }
    }
    while (false);
    if (kIOReturnSuccess == ret)
    {
    }


    return (ret);
}

kern_return_t
IOBufferMemoryDescriptor::Create_Invoke(const IORPC _rpc,
        Create_Handler func)
{
    const IORPC &rpc = _rpc;
    const unsigned char requestTypes[] = {MACH_MSG_PORT_DESCRIPTOR};
    XnuWireView view = {};
    if (!func || !rpc.message || (reinterpret_cast<uintptr_t>(rpc.message) % 4) ||
        !rpc.reply || (reinterpret_cast<uintptr_t>(rpc.reply) % 4) ||
        rpc.replySize < sizeof(IOBufferMemoryDescriptor_Create_Rpl_With_Content) ||
        !xnu_wire_read(rpc.message, rpc.sendSize, false, requestTypes, 1, view) ||
        view.wireSize < sizeof(IOBufferMemoryDescriptor_Create_Msg_With_Content) ||
        view.contentOffset != __builtin_offsetof(IOBufferMemoryDescriptor_Create_Msg_With_Content, content) ||
        view.header.objectRefs != IOBufferMemoryDescriptor_Create_Msg_ObjRefs ||
        view.header.msgid != IOBufferMemoryDescriptor_Create_ID || (view.header.flags & kIORPCMessageOneway))
        return kIOReturnIPCError;
    const auto *message = reinterpret_cast<const IOBufferMemoryDescriptor_Create_Msg_With_Content *>(rpc.message);
    IOBufferMemoryDescriptor_Create_Msg_Content requestContent;
    __builtin_memcpy(&requestContent, message->content, sizeof(requestContent));
    auto *reply = reinterpret_cast<IOBufferMemoryDescriptor_Create_Rpl_With_Content *>(rpc.reply);
    IOBufferMemoryDescriptor_Create_Rpl_Content replyContent = {};
    kern_return_t ret;
    IOBufferMemoryDescriptor *resultObject = nullptr;
    ret = (*func)(        MESSAGE_CONTENT(options),
        MESSAGE_CONTENT(capacity),
        MESSAGE_CONTENT(alignment),
        &resultObject);

    if (kIOReturnSuccess != ret) return (ret);

    replyContent.memory = (OSObjectRef) resultObject;
    replyContent.__hdr.msgid = IOBufferMemoryDescriptor_Create_ID;
    replyContent.__hdr.flags = kIORPCMessageOneway;
    reply->mach.msgh.msgh_id   = kIORPCVersion190615Reply;
    reply->mach.msgh.msgh_size = sizeof(*reply);
    reply->mach.msgh_body.msgh_descriptor_count = 1;
    replyContent.__hdr.objectRefs = IOBufferMemoryDescriptor_Create_Rpl_ObjRefs;
    reply->memory__descriptor = {};
    reply->memory__descriptor.type = MACH_MSG_PORT_DESCRIPTOR;

    __builtin_memcpy(reply->content, &replyContent, sizeof(replyContent));
    return (ret);
}

kern_return_t
IOBufferMemoryDescriptor::SetLength_Invoke(const IORPC _rpc,
        OSMetaClassBase * target,
        SetLength_Handler func)
{
    const IORPC &rpc = _rpc;
    const unsigned char requestTypes[] = {MACH_MSG_PORT_DESCRIPTOR};
    XnuWireView view = {};
    if (!target || !func || !rpc.message || (reinterpret_cast<uintptr_t>(rpc.message) % 4) ||
        !rpc.reply || (reinterpret_cast<uintptr_t>(rpc.reply) % 4) ||
        rpc.replySize < sizeof(IOBufferMemoryDescriptor_SetLength_Rpl_With_Content) ||
        !xnu_wire_read(rpc.message, rpc.sendSize, false, requestTypes, 1, view) ||
        view.wireSize < sizeof(IOBufferMemoryDescriptor_SetLength_Msg_With_Content) ||
        view.contentOffset != __builtin_offsetof(IOBufferMemoryDescriptor_SetLength_Msg_With_Content, content) ||
        view.header.objectRefs != IOBufferMemoryDescriptor_SetLength_Msg_ObjRefs ||
        view.header.msgid != IOBufferMemoryDescriptor_SetLength_ID || (view.header.flags & kIORPCMessageOneway))
        return kIOReturnIPCError;
    const auto *message = reinterpret_cast<const IOBufferMemoryDescriptor_SetLength_Msg_With_Content *>(rpc.message);
    IOBufferMemoryDescriptor_SetLength_Msg_Content requestContent;
    __builtin_memcpy(&requestContent, message->content, sizeof(requestContent));
    auto *reply = reinterpret_cast<IOBufferMemoryDescriptor_SetLength_Rpl_With_Content *>(rpc.reply);
    IOBufferMemoryDescriptor_SetLength_Rpl_Content replyContent = {};
    kern_return_t ret;
    ret = (*func)(target,
        MESSAGE_CONTENT(length));

    if (kIOReturnSuccess != ret) return (ret);

    replyContent.__hdr.msgid = IOBufferMemoryDescriptor_SetLength_ID;
    replyContent.__hdr.flags = kIORPCMessageOneway;
    reply->mach.msgh.msgh_id   = kIORPCVersion190615Reply;
    reply->mach.msgh.msgh_size = sizeof(*reply);
    reply->mach.msgh_body.msgh_descriptor_count = 0;
    replyContent.__hdr.objectRefs = IOBufferMemoryDescriptor_SetLength_Rpl_ObjRefs;

    __builtin_memcpy(reply->content, &replyContent, sizeof(replyContent));
    return (ret);
}



