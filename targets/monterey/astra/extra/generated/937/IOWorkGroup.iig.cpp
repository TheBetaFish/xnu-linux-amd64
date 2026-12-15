/* iig(DriverKit-440 portable Jan  9 2026 10:49:41) generated from IOWorkGroup.iig */

#undef	IIG_IMPLEMENTATION
#define	IIG_IMPLEMENTATION 	IOWorkGroup.iig

#if KERNEL
#include <libkern/c++/OSString.h>
#else
#include <DriverKit/DriverKit.h>
#endif /* KERNEL */
#include <DriverKit/IOReturn.h>
#include <DriverKit/IOWorkGroup.h>



#if KERNEL
#include "wire.h"
#endif

#if __has_builtin(__builtin_load_member_function_pointer)
#define SimpleMemberFunctionCast(cfnty, self, func) (cfnty)__builtin_load_member_function_pointer(self, func)
#else
#define SimpleMemberFunctionCast(cfnty, self, func) ({ union { typeof(func) memfun; cfnty cfun; } pair; pair.memfun = func; pair.cfun; })
#endif


struct IOWorkGroup_Create_Msg_Content
{
    IORPCMessage __hdr;
    OSObjectRef  __object;
    OSString * name;
#if !defined(__LP64__)
    uint32_t __namePad;
#endif /* !defined(__LP64__) */
    OSObjectRef  userClient;
};
#pragma pack(4)
struct IOWorkGroup_Create_Msg
{
    IORPCMessageMach           mach;
    mach_msg_port_descriptor_t __object__descriptor;
    mach_msg_ool_descriptor_t  name__descriptor;
    mach_msg_port_descriptor_t userClient__descriptor;
};
struct IOWorkGroup_Create_Msg_With_Content
{
    IORPCMessageMach           mach;
    mach_msg_port_descriptor_t __object__descriptor;
    mach_msg_ool_descriptor_t  name__descriptor;
    mach_msg_port_descriptor_t userClient__descriptor;
    unsigned char content[sizeof(IOWorkGroup_Create_Msg_Content)];
};
#pragma pack()
#define IOWorkGroup_Create_Msg_ObjRefs (3)

struct IOWorkGroup_Create_Rpl_Content
{
    IORPCMessage __hdr;
    OSObjectRef  workgroup;
};
#pragma pack(4)
struct IOWorkGroup_Create_Rpl
{
    IORPCMessageMach           mach;
    mach_msg_port_descriptor_t workgroup__descriptor;
};
struct IOWorkGroup_Create_Rpl_With_Content
{
    IORPCMessageMach           mach;
    mach_msg_port_descriptor_t workgroup__descriptor;
    unsigned char content[sizeof(IOWorkGroup_Create_Rpl_Content)];
};
#pragma pack()
#define IOWorkGroup_Create_Rpl_ObjRefs (1)


typedef union
{
    const IORPC rpc;
    struct
    {
        const struct IOWorkGroup_Create_Msg_With_Content * message;
        struct IOWorkGroup_Create_Rpl_With_Content       * reply;
        uint32_t sendSize;
        uint32_t replySize;
    };
} IOWorkGroup_Create_Invocation;
struct IOWorkGroup_SetWorkGroupPort_Msg_Content
{
    IORPCMessage __hdr;
    OSObjectRef  __object;
};
#pragma pack(4)
struct IOWorkGroup_SetWorkGroupPort_Msg
{
    IORPCMessageMach           mach;
    mach_msg_port_descriptor_t __object__descriptor;
    mach_msg_port_descriptor_t port__descriptor;
};
struct IOWorkGroup_SetWorkGroupPort_Msg_With_Content
{
    IORPCMessageMach           mach;
    mach_msg_port_descriptor_t __object__descriptor;
    mach_msg_port_descriptor_t port__descriptor;
    unsigned char content[sizeof(IOWorkGroup_SetWorkGroupPort_Msg_Content)];
};
#pragma pack()
#define IOWorkGroup_SetWorkGroupPort_Msg_ObjRefs (1)

struct IOWorkGroup_SetWorkGroupPort_Rpl_Content
{
    IORPCMessage __hdr;
};
#pragma pack(4)
struct IOWorkGroup_SetWorkGroupPort_Rpl
{
    IORPCMessageMach           mach;
};
struct IOWorkGroup_SetWorkGroupPort_Rpl_With_Content
{
    IORPCMessageMach           mach;
    unsigned char content[sizeof(IOWorkGroup_SetWorkGroupPort_Rpl_Content)];
};
#pragma pack()
#define IOWorkGroup_SetWorkGroupPort_Rpl_ObjRefs (0)


typedef union
{
    const IORPC rpc;
    struct
    {
        const struct IOWorkGroup_SetWorkGroupPort_Msg_With_Content * message;
        struct IOWorkGroup_SetWorkGroupPort_Rpl_With_Content       * reply;
        uint32_t sendSize;
        uint32_t replySize;
    };
} IOWorkGroup_SetWorkGroupPort_Invocation;
struct IOWorkGroup_InvalidateKernel_Msg_Content
{
    IORPCMessage __hdr;
    OSObjectRef  __object;
    OSObjectRef  client;
};
#pragma pack(4)
struct IOWorkGroup_InvalidateKernel_Msg
{
    IORPCMessageMach           mach;
    mach_msg_port_descriptor_t __object__descriptor;
    mach_msg_port_descriptor_t client__descriptor;
};
struct IOWorkGroup_InvalidateKernel_Msg_With_Content
{
    IORPCMessageMach           mach;
    mach_msg_port_descriptor_t __object__descriptor;
    mach_msg_port_descriptor_t client__descriptor;
    unsigned char content[sizeof(IOWorkGroup_InvalidateKernel_Msg_Content)];
};
#pragma pack()
#define IOWorkGroup_InvalidateKernel_Msg_ObjRefs (2)

struct IOWorkGroup_InvalidateKernel_Rpl_Content
{
    IORPCMessage __hdr;
};
#pragma pack(4)
struct IOWorkGroup_InvalidateKernel_Rpl
{
    IORPCMessageMach           mach;
};
struct IOWorkGroup_InvalidateKernel_Rpl_With_Content
{
    IORPCMessageMach           mach;
    unsigned char content[sizeof(IOWorkGroup_InvalidateKernel_Rpl_Content)];
};
#pragma pack()
#define IOWorkGroup_InvalidateKernel_Rpl_ObjRefs (0)


typedef union
{
    const IORPC rpc;
    struct
    {
        const struct IOWorkGroup_InvalidateKernel_Msg_With_Content * message;
        struct IOWorkGroup_InvalidateKernel_Rpl_With_Content       * reply;
        uint32_t sendSize;
        uint32_t replySize;
    };
} IOWorkGroup_InvalidateKernel_Invocation;
#if !KERNEL
extern OSMetaClass * gOSContainerMetaClass;
extern OSMetaClass * gOSDataMetaClass;
extern OSMetaClass * gOSNumberMetaClass;
extern OSMetaClass * gOSBooleanMetaClass;
extern OSMetaClass * gOSDictionaryMetaClass;
extern OSMetaClass * gOSArrayMetaClass;
extern OSMetaClass * gOSSetMetaClass;
extern OSMetaClass * gOSOrderedSetMetaClass;
extern OSMetaClass * gIODispatchQueueMetaClass;
extern OSMetaClass * gOSStringMetaClass;
extern OSMetaClass * gIOServiceStateNotificationDispatchSourceMetaClass;
extern OSMetaClass * gIOMemoryMapMetaClass;
extern OSMetaClass * gOSAction_IOUserClient_KernelCompletionMetaClass;
#endif /* !KERNEL */

#if KERNEL
OSDefineMetaClassAndStructors(IOWorkGroup, OSObject);
#endif /* KERNEL */

#if !KERNEL

#define IOWorkGroup_QueueNames  ""

#define IOWorkGroup_MethodNames  ""

#define IOWorkGroupMetaClass_MethodNames  ""

struct OSClassDescription_IOWorkGroup_t
{
    OSClassDescription base;
    uint64_t           methodOptions[2 * 0];
    uint64_t           metaMethodOptions[2 * 0];
    char               queueNames[sizeof(IOWorkGroup_QueueNames)];
    char               methodNames[sizeof(IOWorkGroup_MethodNames)];
    char               metaMethodNames[sizeof(IOWorkGroupMetaClass_MethodNames)];
};

const struct OSClassDescription_IOWorkGroup_t
OSClassDescription_IOWorkGroup =
{
    .base =
    {
        .descriptionSize         = sizeof(OSClassDescription_IOWorkGroup_t),
        .name                    = "IOWorkGroup",
        .superName               = "OSObject",
        .methodOptionsSize       = 2 * sizeof(uint64_t) * 0,
        .methodOptionsOffset     = __builtin_offsetof(struct OSClassDescription_IOWorkGroup_t, methodOptions),
        .metaMethodOptionsSize   = 2 * sizeof(uint64_t) * 0,
        .metaMethodOptionsOffset = __builtin_offsetof(struct OSClassDescription_IOWorkGroup_t, metaMethodOptions),
        .queueNamesSize       = sizeof(IOWorkGroup_QueueNames),
        .queueNamesOffset     = __builtin_offsetof(struct OSClassDescription_IOWorkGroup_t, queueNames),
        .methodNamesSize         = sizeof(IOWorkGroup_MethodNames),
        .methodNamesOffset       = __builtin_offsetof(struct OSClassDescription_IOWorkGroup_t, methodNames),
        .metaMethodNamesSize     = sizeof(IOWorkGroupMetaClass_MethodNames),
        .metaMethodNamesOffset   = __builtin_offsetof(struct OSClassDescription_IOWorkGroup_t, metaMethodNames),
        .flags                   = 1*kOSClassCanRemote,
        .resv1                   = {0},
    },
    .methodOptions =
    {
    },
    .metaMethodOptions =
    {
    },
    .queueNames      = IOWorkGroup_QueueNames,
    .methodNames     = IOWorkGroup_MethodNames,
    .metaMethodNames = IOWorkGroupMetaClass_MethodNames,
};

OSMetaClass * gIOWorkGroupMetaClass;

static kern_return_t
IOWorkGroup_New(OSMetaClass * instance);

const OSClassLoadInformation
IOWorkGroup_Class = 
{
    .description       = &OSClassDescription_IOWorkGroup.base,
    .metaPointer       = &gIOWorkGroupMetaClass,
    .version           = 1,
    .instanceSize      = sizeof(IOWorkGroup),

    .resv2             = {0},

    .New               = &IOWorkGroup_New,
    .resv3             = {0},

};

extern const void * const
gIOWorkGroup_Declaration;
const void * const
gIOWorkGroup_Declaration
__attribute__((used,visibility("hidden"),section("__DATA_CONST,__osclassinfo,regular,no_dead_strip"),no_sanitize("address")))
    = &IOWorkGroup_Class;

static kern_return_t
IOWorkGroup_New(OSMetaClass * instance)
{
    if (!new(instance) IOWorkGroupMetaClass) return (kIOReturnNoMemory);
    return (kIOReturnSuccess);
}

kern_return_t
IOWorkGroupMetaClass::New(OSObject * instance)
{
    if (!new(instance) IOWorkGroup) return (kIOReturnNoMemory);
    return (kIOReturnSuccess);
}

#endif /* !KERNEL */

#if !KERNEL
#error Kernel-only experimental implementation
#endif
static_assert(sizeof(IOWorkGroup_Create_Msg_With_Content) == 132, "wire layout");
static_assert(alignof(IOWorkGroup_Create_Msg_With_Content) == 4, "wire layout");
static_assert(__builtin_offsetof(IOWorkGroup_Create_Msg_With_Content,content) == 84, "wire layout");
static_assert(sizeof(IOWorkGroup_Create_Rpl_With_Content) == 84, "wire layout");
static_assert(alignof(IOWorkGroup_Create_Rpl_With_Content) == 4, "wire layout");
static_assert(__builtin_offsetof(IOWorkGroup_Create_Rpl_With_Content,content) == 52, "wire layout");
static_assert(sizeof(IOWorkGroup_SetWorkGroupPort_Msg_With_Content) == 100, "wire layout");
static_assert(alignof(IOWorkGroup_SetWorkGroupPort_Msg_With_Content) == 4, "wire layout");
static_assert(__builtin_offsetof(IOWorkGroup_SetWorkGroupPort_Msg_With_Content,content) == 68, "wire layout");
static_assert(sizeof(IOWorkGroup_SetWorkGroupPort_Rpl_With_Content) == 60, "wire layout");
static_assert(alignof(IOWorkGroup_SetWorkGroupPort_Rpl_With_Content) == 4, "wire layout");
static_assert(__builtin_offsetof(IOWorkGroup_SetWorkGroupPort_Rpl_With_Content,content) == 36, "wire layout");
static_assert(sizeof(IOWorkGroup_InvalidateKernel_Msg_With_Content) == 108, "wire layout");
static_assert(alignof(IOWorkGroup_InvalidateKernel_Msg_With_Content) == 4, "wire layout");
static_assert(__builtin_offsetof(IOWorkGroup_InvalidateKernel_Msg_With_Content,content) == 68, "wire layout");
static_assert(sizeof(IOWorkGroup_InvalidateKernel_Rpl_With_Content) == 60, "wire layout");
static_assert(alignof(IOWorkGroup_InvalidateKernel_Rpl_With_Content) == 4, "wire layout");
static_assert(__builtin_offsetof(IOWorkGroup_InvalidateKernel_Rpl_With_Content,content) == 36, "wire layout");
#define MESSAGE_CONTENT(__field) (requestContent.__field)

kern_return_t
IOWorkGroup::Dispatch(const IORPC rpc)
{
    return _Dispatch(this, rpc);
}

kern_return_t
IOWorkGroup::_Dispatch(IOWorkGroup * self, const IORPC rpc)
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
        case IOWorkGroup_SetWorkGroupPort_ID:
        {
            ret = IOWorkGroup::SetWorkGroupPort_Invoke(rpc, self, +[](OSMetaClassBase *target, mach_port_t port) -> kern_return_t { return static_cast<IOWorkGroup *>(target)->SetWorkGroupPort_Impl(port); });
            break;
        }
#if KERNEL
        case IOWorkGroup_InvalidateKernel_ID:
        {
            ret = IOWorkGroup::InvalidateKernel_Invoke(rpc, self, +[](OSMetaClassBase *target, IOUserClient * client) -> kern_return_t { return static_cast<IOWorkGroup *>(target)->InvalidateKernel_Impl(client); });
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
IOWorkGroup::MetaClass::Dispatch(const IORPC rpc)
{
#else /* KERNEL */
kern_return_t
IOWorkGroupMetaClass::Dispatch(const IORPC rpc)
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
        case IOWorkGroup_Create_ID:
            ret = IOWorkGroup::Create_Invoke(rpc, &IOWorkGroup::Create_Impl);
            break;
#endif /* !KERNEL */

        default:
            ret = OSMetaClassBase::Dispatch(rpc);
            break;
    }

    return (ret);
}

kern_return_t
IOWorkGroup::Create_Call(
        OSString * name,
        IOUserClient * userClient,
        IOWorkGroup ** workgroup)
{
    kern_return_t ret;
    union
    {
        IOWorkGroup_Create_Msg_With_Content msg;
        struct
        {
            IOWorkGroup_Create_Rpl_With_Content rpl;
            mach_msg_max_trailer_t trailer;
        } rpl;
    } buf;
    struct IOWorkGroup_Create_Msg_With_Content * msg = &buf.msg;
    struct IOWorkGroup_Create_Rpl_With_Content * rpl = &buf.rpl.rpl;

    IOWorkGroup_Create_Msg_Content requestContent = {};
    IOWorkGroup_Create_Rpl_Content replyContent = {};
    memset(msg, 0, sizeof(*msg));
    msg->mach.msgh.msgh_id   = kIORPCVersion190615;
    msg->mach.msgh.msgh_size = sizeof(*msg);
    requestContent.__hdr.flags = 0*kIORPCMessageOneway
                             | 0*kIORPCMessageSimpleReply
                             | 0*kIORPCMessageLocalHost
                             | 0*kIORPCMessageOnqueue;
    requestContent.__hdr.msgid = IOWorkGroup_Create_ID;
    requestContent.__object = (OSObjectRef) OSTypeID(IOWorkGroup);
    requestContent.__hdr.objectRefs = IOWorkGroup_Create_Msg_ObjRefs;
    msg->mach.msgh_body.msgh_descriptor_count = 3;

    msg->__object__descriptor.type = MACH_MSG_PORT_DESCRIPTOR;

    msg->name__descriptor.type = MACH_MSG_OOL_DESCRIPTOR;
    msg->name__descriptor.copy = MACH_MSG_VIRTUAL_COPY;
    msg->name__descriptor.address = (void *) __builtin_offsetof(IOWorkGroup_Create_Msg_Content, name);
    requestContent.name = name;

    msg->userClient__descriptor.type = MACH_MSG_PORT_DESCRIPTOR;
    requestContent.userClient = (OSObjectRef) userClient;

    __builtin_memcpy(msg->content, &requestContent, sizeof(requestContent));
    IORPC rpc = { .message = &buf.msg.mach, .reply = &buf.rpl.rpl.mach, .sendSize = sizeof(buf.msg), .replySize = sizeof(buf.rpl) };
    ret = OSMTypeID(IOWorkGroup)->Invoke(rpc);

    if (kIOReturnSuccess == ret) {
        XnuWireView view = {};
        const unsigned char replyTypes[] = {MACH_MSG_PORT_DESCRIPTOR};
        if (!xnu_wire_read(rpl, sizeof(buf.rpl), true, replyTypes, 1, view) ||
            view.descriptorCount != 1 || view.wireSize != sizeof(*rpl) ||
            view.contentOffset != __builtin_offsetof(IOWorkGroup_Create_Rpl_With_Content, content))
            return kIOReturnIPCError;
        __builtin_memcpy(&replyContent, rpl->content, sizeof(replyContent));
    }
    if (kIOReturnSuccess == ret)
    do {
        {
            if (rpl->mach.msgh.msgh_size                  != sizeof(*rpl)) { ret = kIOReturnIPCError; break; };
            if (replyContent.__hdr.msgid                  != IOWorkGroup_Create_ID) { ret = kIOReturnIPCError; break; };
            if (rpl->mach.msgh_body.msgh_descriptor_count != 1) { ret = kIOReturnIPCError; break; };
            if (IOWorkGroup_Create_Rpl_ObjRefs   != replyContent.__hdr.objectRefs) { ret = kIOReturnIPCError; break; };
        }
    }
    while (false);
    if (kIOReturnSuccess == ret)
    {
        *workgroup = OSDynamicCast(IOWorkGroup, (OSObject *) replyContent.workgroup);
        if (replyContent.workgroup && !*workgroup) ret = kIOReturnBadArgument;
    }


    return (ret);
}

kern_return_t
IOWorkGroup::SetWorkGroupPort(
        mach_port_t port,
        OSDispatchMethod supermethod)
{
    kern_return_t ret;
    union
    {
        IOWorkGroup_SetWorkGroupPort_Msg_With_Content msg;
        struct
        {
            IOWorkGroup_SetWorkGroupPort_Rpl_With_Content rpl;
            mach_msg_max_trailer_t trailer;
        } rpl;
    } buf;
    struct IOWorkGroup_SetWorkGroupPort_Msg_With_Content * msg = &buf.msg;
    struct IOWorkGroup_SetWorkGroupPort_Rpl_With_Content * rpl = &buf.rpl.rpl;

    IOWorkGroup_SetWorkGroupPort_Msg_Content requestContent = {};
    IOWorkGroup_SetWorkGroupPort_Rpl_Content replyContent = {};
    memset(msg, 0, sizeof(*msg));
    msg->mach.msgh.msgh_id   = kIORPCVersion190615;
    msg->mach.msgh.msgh_size = sizeof(*msg);
    requestContent.__hdr.flags = 0*kIORPCMessageOneway
                             | 1*kIORPCMessageSimpleReply
                             | 0*kIORPCMessageLocalHost
                             | 0*kIORPCMessageOnqueue;
    requestContent.__hdr.msgid = IOWorkGroup_SetWorkGroupPort_ID;
    requestContent.__object = (OSObjectRef) this;
    requestContent.__hdr.objectRefs = IOWorkGroup_SetWorkGroupPort_Msg_ObjRefs;
    msg->mach.msgh_body.msgh_descriptor_count = 2;

    msg->__object__descriptor.type = MACH_MSG_PORT_DESCRIPTOR;

    msg->port__descriptor.type = MACH_MSG_PORT_DESCRIPTOR;
    msg->port__descriptor.disposition = MACH_MSG_TYPE_COPY_SEND;
    msg->port__descriptor.name = port;
    __builtin_memcpy(msg->content, &requestContent, sizeof(requestContent));
    IORPC rpc = { .message = &buf.msg.mach, .reply = &buf.rpl.rpl.mach, .sendSize = sizeof(buf.msg), .replySize = sizeof(buf.rpl) };
    if (supermethod) ret = supermethod((OSObject *)this, rpc);
    else             ret = ((OSObject *)this)->Invoke(rpc);

    if (kIOReturnSuccess == ret) {
        XnuWireView view = {};
        if (!xnu_wire_read(rpl, sizeof(buf.rpl), true, nullptr, 0, view) ||
            view.descriptorCount != 0 || view.wireSize != sizeof(*rpl) ||
            view.contentOffset != __builtin_offsetof(IOWorkGroup_SetWorkGroupPort_Rpl_With_Content, content))
            return kIOReturnIPCError;
        __builtin_memcpy(&replyContent, rpl->content, sizeof(replyContent));
    }
    if (kIOReturnSuccess == ret)
    do {
        {
            if (rpl->mach.msgh.msgh_size                  != sizeof(*rpl)) { ret = kIOReturnIPCError; break; };
            if (replyContent.__hdr.msgid                  != IOWorkGroup_SetWorkGroupPort_ID) { ret = kIOReturnIPCError; break; };
            if (rpl->mach.msgh_body.msgh_descriptor_count != 0) { ret = kIOReturnIPCError; break; };
            if (IOWorkGroup_SetWorkGroupPort_Rpl_ObjRefs   != replyContent.__hdr.objectRefs) { ret = kIOReturnIPCError; break; };
        }
    }
    while (false);
    if (kIOReturnSuccess == ret)
    {
    }


    return (ret);
}

kern_return_t
IOWorkGroup::InvalidateKernel(
        IOUserClient * client,
        OSDispatchMethod supermethod)
{
    kern_return_t ret;
    union
    {
        IOWorkGroup_InvalidateKernel_Msg_With_Content msg;
        struct
        {
            IOWorkGroup_InvalidateKernel_Rpl_With_Content rpl;
            mach_msg_max_trailer_t trailer;
        } rpl;
    } buf;
    struct IOWorkGroup_InvalidateKernel_Msg_With_Content * msg = &buf.msg;
    struct IOWorkGroup_InvalidateKernel_Rpl_With_Content * rpl = &buf.rpl.rpl;

    IOWorkGroup_InvalidateKernel_Msg_Content requestContent = {};
    IOWorkGroup_InvalidateKernel_Rpl_Content replyContent = {};
    memset(msg, 0, sizeof(*msg));
    msg->mach.msgh.msgh_id   = kIORPCVersion190615;
    msg->mach.msgh.msgh_size = sizeof(*msg);
    requestContent.__hdr.flags = 0*kIORPCMessageOneway
                             | 1*kIORPCMessageSimpleReply
                             | 0*kIORPCMessageLocalHost
                             | 0*kIORPCMessageOnqueue;
    requestContent.__hdr.msgid = IOWorkGroup_InvalidateKernel_ID;
    requestContent.__object = (OSObjectRef) this;
    requestContent.__hdr.objectRefs = IOWorkGroup_InvalidateKernel_Msg_ObjRefs;
    msg->mach.msgh_body.msgh_descriptor_count = 2;

    msg->__object__descriptor.type = MACH_MSG_PORT_DESCRIPTOR;

    msg->client__descriptor.type = MACH_MSG_PORT_DESCRIPTOR;
    requestContent.client = (OSObjectRef) client;

    __builtin_memcpy(msg->content, &requestContent, sizeof(requestContent));
    IORPC rpc = { .message = &buf.msg.mach, .reply = &buf.rpl.rpl.mach, .sendSize = sizeof(buf.msg), .replySize = sizeof(buf.rpl) };
    if (supermethod) ret = supermethod((OSObject *)this, rpc);
    else             ret = ((OSObject *)this)->Invoke(rpc);

    if (kIOReturnSuccess == ret) {
        XnuWireView view = {};
        if (!xnu_wire_read(rpl, sizeof(buf.rpl), true, nullptr, 0, view) ||
            view.descriptorCount != 0 || view.wireSize != sizeof(*rpl) ||
            view.contentOffset != __builtin_offsetof(IOWorkGroup_InvalidateKernel_Rpl_With_Content, content))
            return kIOReturnIPCError;
        __builtin_memcpy(&replyContent, rpl->content, sizeof(replyContent));
    }
    if (kIOReturnSuccess == ret)
    do {
        {
            if (rpl->mach.msgh.msgh_size                  != sizeof(*rpl)) { ret = kIOReturnIPCError; break; };
            if (replyContent.__hdr.msgid                  != IOWorkGroup_InvalidateKernel_ID) { ret = kIOReturnIPCError; break; };
            if (rpl->mach.msgh_body.msgh_descriptor_count != 0) { ret = kIOReturnIPCError; break; };
            if (IOWorkGroup_InvalidateKernel_Rpl_ObjRefs   != replyContent.__hdr.objectRefs) { ret = kIOReturnIPCError; break; };
        }
    }
    while (false);
    if (kIOReturnSuccess == ret)
    {
    }


    return (ret);
}

kern_return_t
IOWorkGroup::Create_Invoke(const IORPC _rpc,
        Create_Handler func)
{
    const IORPC &rpc = _rpc;
    const unsigned char requestTypes[] = {MACH_MSG_PORT_DESCRIPTOR, MACH_MSG_OOL_DESCRIPTOR, MACH_MSG_PORT_DESCRIPTOR};
    XnuWireView view = {};
    if (!func || !rpc.message || !rpc.reply ||
        (reinterpret_cast<uintptr_t>(rpc.message) % 4) ||
        (reinterpret_cast<uintptr_t>(rpc.reply) % 4) ||
        rpc.replySize < sizeof(IOWorkGroup_Create_Rpl_With_Content) ||
        !xnu_wire_read(rpc.message, rpc.sendSize, false, requestTypes, 3, view) ||
        view.wireSize < sizeof(IOWorkGroup_Create_Msg_With_Content) ||
        view.contentOffset != __builtin_offsetof(IOWorkGroup_Create_Msg_With_Content, content) ||
        view.header.objectRefs != IOWorkGroup_Create_Msg_ObjRefs ||
        view.header.msgid != IOWorkGroup_Create_ID)
        return kIOReturnIPCError;
    const auto *message = reinterpret_cast<const IOWorkGroup_Create_Msg_With_Content *>(rpc.message);
    auto *reply = reinterpret_cast<IOWorkGroup_Create_Rpl_With_Content *>(rpc.reply);
    IOWorkGroup_Create_Msg_Content requestContent;
    IOWorkGroup_Create_Rpl_Content replyContent = {};
    __builtin_memcpy(&requestContent, message->content, sizeof(requestContent));
    kern_return_t ret;
    IOUserClient * userClient;
    if (((OSObject *) MESSAGE_CONTENT(name)) != NULL && OSDynamicCast(OSString, (OSObject *) MESSAGE_CONTENT(name)) == NULL) { return kIOReturnBadArgument; } 
    userClient = OSDynamicCast(IOUserClient, (OSObject *) MESSAGE_CONTENT(userClient));
    if (!userClient && MESSAGE_CONTENT(userClient)) return (kIOReturnBadArgument);
    IOWorkGroup *resultObject = nullptr;

    ret = (*func)(        MESSAGE_CONTENT(name),
        userClient,
        &resultObject);

    if (kIOReturnSuccess != ret) return (ret);

    replyContent.workgroup = (OSObjectRef) resultObject;
    replyContent.__hdr.msgid = IOWorkGroup_Create_ID;
    replyContent.__hdr.flags = kIORPCMessageOneway;
    reply->mach.msgh.msgh_id   = kIORPCVersion190615Reply;
    reply->mach.msgh.msgh_size = sizeof(*reply);
    reply->mach.msgh_body.msgh_descriptor_count = 1;
    replyContent.__hdr.objectRefs = IOWorkGroup_Create_Rpl_ObjRefs;
    reply->workgroup__descriptor = {};
    reply->workgroup__descriptor.type = MACH_MSG_PORT_DESCRIPTOR;

    __builtin_memcpy(reply->content, &replyContent, sizeof(replyContent));

    return (ret);
}

kern_return_t
IOWorkGroup::SetWorkGroupPort_Invoke(const IORPC _rpc,
        OSMetaClassBase * target,
        SetWorkGroupPort_Handler func)
{
    const IORPC &rpc = _rpc;
    const unsigned char requestTypes[] = {MACH_MSG_PORT_DESCRIPTOR, MACH_MSG_PORT_DESCRIPTOR};
    XnuWireView view = {};
    if (!target || !func || !rpc.message || !rpc.reply ||
        (reinterpret_cast<uintptr_t>(rpc.message) % 4) ||
        (reinterpret_cast<uintptr_t>(rpc.reply) % 4) ||
        rpc.replySize < sizeof(IOWorkGroup_SetWorkGroupPort_Rpl_With_Content) ||
        !xnu_wire_read(rpc.message, rpc.sendSize, false, requestTypes, 2, view) ||
        view.wireSize < sizeof(IOWorkGroup_SetWorkGroupPort_Msg_With_Content) ||
        view.contentOffset != __builtin_offsetof(IOWorkGroup_SetWorkGroupPort_Msg_With_Content, content) ||
        view.header.objectRefs != IOWorkGroup_SetWorkGroupPort_Msg_ObjRefs ||
        view.header.msgid != IOWorkGroup_SetWorkGroupPort_ID)
        return kIOReturnIPCError;
    const auto *message = reinterpret_cast<const IOWorkGroup_SetWorkGroupPort_Msg_With_Content *>(rpc.message);
    auto *reply = reinterpret_cast<IOWorkGroup_SetWorkGroupPort_Rpl_With_Content *>(rpc.reply);
    IOWorkGroup_SetWorkGroupPort_Msg_Content requestContent;
    IOWorkGroup_SetWorkGroupPort_Rpl_Content replyContent = {};
    __builtin_memcpy(&requestContent, message->content, sizeof(requestContent));
    kern_return_t ret;

    ret = (*func)(target,
        message->port__descriptor.name);

    if (kIOReturnSuccess != ret) return (ret);

    replyContent.__hdr.msgid = IOWorkGroup_SetWorkGroupPort_ID;
    replyContent.__hdr.flags = kIORPCMessageOneway;
    reply->mach.msgh.msgh_id   = kIORPCVersion190615Reply;
    reply->mach.msgh.msgh_size = sizeof(*reply);
    reply->mach.msgh_body.msgh_descriptor_count = 0;
    replyContent.__hdr.objectRefs = IOWorkGroup_SetWorkGroupPort_Rpl_ObjRefs;

    __builtin_memcpy(reply->content, &replyContent, sizeof(replyContent));

    return (ret);
}

kern_return_t
IOWorkGroup::InvalidateKernel_Invoke(const IORPC _rpc,
        OSMetaClassBase * target,
        InvalidateKernel_Handler func)
{
    const IORPC &rpc = _rpc;
    const unsigned char requestTypes[] = {MACH_MSG_PORT_DESCRIPTOR, MACH_MSG_PORT_DESCRIPTOR};
    XnuWireView view = {};
    if (!target || !func || !rpc.message || !rpc.reply ||
        (reinterpret_cast<uintptr_t>(rpc.message) % 4) ||
        (reinterpret_cast<uintptr_t>(rpc.reply) % 4) ||
        rpc.replySize < sizeof(IOWorkGroup_InvalidateKernel_Rpl_With_Content) ||
        !xnu_wire_read(rpc.message, rpc.sendSize, false, requestTypes, 2, view) ||
        view.wireSize < sizeof(IOWorkGroup_InvalidateKernel_Msg_With_Content) ||
        view.contentOffset != __builtin_offsetof(IOWorkGroup_InvalidateKernel_Msg_With_Content, content) ||
        view.header.objectRefs != IOWorkGroup_InvalidateKernel_Msg_ObjRefs ||
        view.header.msgid != IOWorkGroup_InvalidateKernel_ID)
        return kIOReturnIPCError;
    const auto *message = reinterpret_cast<const IOWorkGroup_InvalidateKernel_Msg_With_Content *>(rpc.message);
    auto *reply = reinterpret_cast<IOWorkGroup_InvalidateKernel_Rpl_With_Content *>(rpc.reply);
    IOWorkGroup_InvalidateKernel_Msg_Content requestContent;
    IOWorkGroup_InvalidateKernel_Rpl_Content replyContent = {};
    __builtin_memcpy(&requestContent, message->content, sizeof(requestContent));
    kern_return_t ret;
    IOUserClient * client;
    client = OSDynamicCast(IOUserClient, (OSObject *) MESSAGE_CONTENT(client));
    if (!client && MESSAGE_CONTENT(client)) return (kIOReturnBadArgument);

    ret = (*func)(target,
        client);

    if (kIOReturnSuccess != ret) return (ret);

    replyContent.__hdr.msgid = IOWorkGroup_InvalidateKernel_ID;
    replyContent.__hdr.flags = kIORPCMessageOneway;
    reply->mach.msgh.msgh_id   = kIORPCVersion190615Reply;
    reply->mach.msgh.msgh_size = sizeof(*reply);
    reply->mach.msgh_body.msgh_descriptor_count = 0;
    replyContent.__hdr.objectRefs = IOWorkGroup_InvalidateKernel_Rpl_ObjRefs;

    __builtin_memcpy(reply->content, &replyContent, sizeof(replyContent));

    return (ret);
}



