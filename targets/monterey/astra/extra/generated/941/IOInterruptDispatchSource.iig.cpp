/* iig(DriverKit-440 portable Jan  9 2026 10:49:41) generated from IOInterruptDispatchSource.iig */

#undef	IIG_IMPLEMENTATION
#define	IIG_IMPLEMENTATION 	IOInterruptDispatchSource.iig

#if KERNEL
#include <libkern/c++/OSString.h>
#else
#include <DriverKit/DriverKit.h>
#endif /* KERNEL */
#include <DriverKit/IOReturn.h>
#include <DriverKit/IOInterruptDispatchSource.h>


#include "reply-reuse.h"
#if __has_builtin(__builtin_load_member_function_pointer)
#define SimpleMemberFunctionCast(cfnty, self, func) (cfnty)__builtin_load_member_function_pointer(self, func)
#else
#define SimpleMemberFunctionCast(cfnty, self, func) ({ union { typeof(func) memfun; cfnty cfun; } pair; pair.memfun = func; pair.cfun; })
#endif


struct IOInterruptDispatchSource_Create_Msg_Content
{
    IORPCMessage __hdr;
    OSObjectRef  __object;
    OSObjectRef  provider;
    OSObjectRef  queue;
    uint32_t  index;
};
#pragma pack(4)
struct IOInterruptDispatchSource_Create_Msg
{
    IORPCMessageMach           mach;
    mach_msg_port_descriptor_t __object__descriptor;
    mach_msg_port_descriptor_t provider__descriptor;
    mach_msg_port_descriptor_t queue__descriptor;
};
struct IOInterruptDispatchSource_Create_Msg_With_Content
{
    IORPCMessageMach           mach;
    mach_msg_port_descriptor_t __object__descriptor;
    mach_msg_port_descriptor_t provider__descriptor;
    mach_msg_port_descriptor_t queue__descriptor;
    unsigned char content[sizeof(IOInterruptDispatchSource_Create_Msg_Content)];
};
#pragma pack()
#define IOInterruptDispatchSource_Create_Msg_ObjRefs (3)

struct IOInterruptDispatchSource_Create_Rpl_Content
{
    IORPCMessage __hdr;
    OSObjectRef  source;
};
#pragma pack(4)
struct IOInterruptDispatchSource_Create_Rpl
{
    IORPCMessageMach           mach;
    mach_msg_port_descriptor_t source__descriptor;
};
struct IOInterruptDispatchSource_Create_Rpl_With_Content
{
    IORPCMessageMach           mach;
    mach_msg_port_descriptor_t source__descriptor;
    unsigned char content[sizeof(IOInterruptDispatchSource_Create_Rpl_Content)];
};
#pragma pack()
#define IOInterruptDispatchSource_Create_Rpl_ObjRefs (1)


typedef union
{
    const IORPC rpc;
    struct
    {
        const struct IOInterruptDispatchSource_Create_Msg_With_Content * message;
        struct IOInterruptDispatchSource_Create_Rpl_With_Content       * reply;
        uint32_t sendSize;
        uint32_t replySize;
    };
} IOInterruptDispatchSource_Create_Invocation;
struct IOInterruptDispatchSource_GetInterruptType_Msg_Content
{
    IORPCMessage __hdr;
    OSObjectRef  __object;
    OSObjectRef  provider;
    uint32_t  index;
};
#pragma pack(4)
struct IOInterruptDispatchSource_GetInterruptType_Msg
{
    IORPCMessageMach           mach;
    mach_msg_port_descriptor_t __object__descriptor;
    mach_msg_port_descriptor_t provider__descriptor;
};
struct IOInterruptDispatchSource_GetInterruptType_Msg_With_Content
{
    IORPCMessageMach           mach;
    mach_msg_port_descriptor_t __object__descriptor;
    mach_msg_port_descriptor_t provider__descriptor;
    unsigned char content[sizeof(IOInterruptDispatchSource_GetInterruptType_Msg_Content)];
};
#pragma pack()
#define IOInterruptDispatchSource_GetInterruptType_Msg_ObjRefs (2)

struct IOInterruptDispatchSource_GetInterruptType_Rpl_Content
{
    IORPCMessage __hdr;
    unsigned long long  interruptType;
};
#pragma pack(4)
struct IOInterruptDispatchSource_GetInterruptType_Rpl
{
    IORPCMessageMach           mach;
};
struct IOInterruptDispatchSource_GetInterruptType_Rpl_With_Content
{
    IORPCMessageMach           mach;
    unsigned char content[sizeof(IOInterruptDispatchSource_GetInterruptType_Rpl_Content)];
};
#pragma pack()
#define IOInterruptDispatchSource_GetInterruptType_Rpl_ObjRefs (0)


typedef union
{
    const IORPC rpc;
    struct
    {
        const struct IOInterruptDispatchSource_GetInterruptType_Msg_With_Content * message;
        struct IOInterruptDispatchSource_GetInterruptType_Rpl_With_Content       * reply;
        uint32_t sendSize;
        uint32_t replySize;
    };
} IOInterruptDispatchSource_GetInterruptType_Invocation;
struct IOInterruptDispatchSource_SetHandler_Msg_Content
{
    IORPCMessage __hdr;
    OSObjectRef  __object;
    OSObjectRef  action;
};
#pragma pack(4)
struct IOInterruptDispatchSource_SetHandler_Msg
{
    IORPCMessageMach           mach;
    mach_msg_port_descriptor_t __object__descriptor;
    mach_msg_port_descriptor_t action__descriptor;
};
struct IOInterruptDispatchSource_SetHandler_Msg_With_Content
{
    IORPCMessageMach           mach;
    mach_msg_port_descriptor_t __object__descriptor;
    mach_msg_port_descriptor_t action__descriptor;
    unsigned char content[sizeof(IOInterruptDispatchSource_SetHandler_Msg_Content)];
};
#pragma pack()
#define IOInterruptDispatchSource_SetHandler_Msg_ObjRefs (2)

struct IOInterruptDispatchSource_SetHandler_Rpl_Content
{
    IORPCMessage __hdr;
};
#pragma pack(4)
struct IOInterruptDispatchSource_SetHandler_Rpl
{
    IORPCMessageMach           mach;
};
struct IOInterruptDispatchSource_SetHandler_Rpl_With_Content
{
    IORPCMessageMach           mach;
    unsigned char content[sizeof(IOInterruptDispatchSource_SetHandler_Rpl_Content)];
};
#pragma pack()
#define IOInterruptDispatchSource_SetHandler_Rpl_ObjRefs (0)


typedef union
{
    const IORPC rpc;
    struct
    {
        const struct IOInterruptDispatchSource_SetHandler_Msg_With_Content * message;
        struct IOInterruptDispatchSource_SetHandler_Rpl_With_Content       * reply;
        uint32_t sendSize;
        uint32_t replySize;
    };
} IOInterruptDispatchSource_SetHandler_Invocation;
struct IOInterruptDispatchSource_InterruptOccurred_Msg_Content
{
    IORPCMessage __hdr;
    OSObjectRef  __object;
    OSObjectRef  action;
    uint64_t  count;
    uint64_t  time;
};
#pragma pack(4)
struct IOInterruptDispatchSource_InterruptOccurred_Msg
{
    IORPCMessageMach           mach;
    mach_msg_port_descriptor_t __object__descriptor;
    mach_msg_port_descriptor_t action__descriptor;
};
struct IOInterruptDispatchSource_InterruptOccurred_Msg_With_Content
{
    IORPCMessageMach           mach;
    mach_msg_port_descriptor_t __object__descriptor;
    mach_msg_port_descriptor_t action__descriptor;
    unsigned char content[sizeof(IOInterruptDispatchSource_InterruptOccurred_Msg_Content)];
};
#pragma pack()
#define IOInterruptDispatchSource_InterruptOccurred_Msg_ObjRefs (2)

struct IOInterruptDispatchSource_InterruptOccurred_Rpl_Content
{
    IORPCMessage __hdr;
};
#pragma pack(4)
struct IOInterruptDispatchSource_InterruptOccurred_Rpl
{
    IORPCMessageMach           mach;
};
struct IOInterruptDispatchSource_InterruptOccurred_Rpl_With_Content
{
    IORPCMessageMach           mach;
    unsigned char content[sizeof(IOInterruptDispatchSource_InterruptOccurred_Rpl_Content)];
};
#pragma pack()
#define IOInterruptDispatchSource_InterruptOccurred_Rpl_ObjRefs (0)


typedef union
{
    const IORPC rpc;
    struct
    {
        const struct IOInterruptDispatchSource_InterruptOccurred_Msg_With_Content * message;
        struct IOInterruptDispatchSource_InterruptOccurred_Rpl_With_Content       * reply;
        uint32_t sendSize;
        uint32_t replySize;
    };
} IOInterruptDispatchSource_InterruptOccurred_Invocation;
#if !KERNEL
extern OSMetaClass * gOSContainerMetaClass;
extern OSMetaClass * gOSDataMetaClass;
extern OSMetaClass * gOSNumberMetaClass;
extern OSMetaClass * gOSBooleanMetaClass;
extern OSMetaClass * gOSDictionaryMetaClass;
extern OSMetaClass * gOSArrayMetaClass;
extern OSMetaClass * gOSSetMetaClass;
extern OSMetaClass * gOSOrderedSetMetaClass;
extern OSMetaClass * gOSStringMetaClass;
extern OSMetaClass * gIOMemoryDescriptorMetaClass;
extern OSMetaClass * gIOBufferMemoryDescriptorMetaClass;
extern OSMetaClass * gIOUserClientMetaClass;
extern OSMetaClass * gIOServiceStateNotificationDispatchSourceMetaClass;
#endif /* !KERNEL */

#if KERNEL
OSDefineMetaClassAndStructors(IOInterruptDispatchSource, IODispatchSource);
#endif /* KERNEL */

#if !KERNEL

#define IOInterruptDispatchSource_QueueNames  ""

#define IOInterruptDispatchSource_MethodNames  ""

#define IOInterruptDispatchSourceMetaClass_MethodNames  ""

struct OSClassDescription_IOInterruptDispatchSource_t
{
    OSClassDescription base;
    uint64_t           methodOptions[2 * 0];
    uint64_t           metaMethodOptions[2 * 0];
    char               queueNames[sizeof(IOInterruptDispatchSource_QueueNames)];
    char               methodNames[sizeof(IOInterruptDispatchSource_MethodNames)];
    char               metaMethodNames[sizeof(IOInterruptDispatchSourceMetaClass_MethodNames)];
};

const struct OSClassDescription_IOInterruptDispatchSource_t
OSClassDescription_IOInterruptDispatchSource =
{
    .base =
    {
        .descriptionSize         = sizeof(OSClassDescription_IOInterruptDispatchSource_t),
        .name                    = "IOInterruptDispatchSource",
        .superName               = "IODispatchSource",
        .methodOptionsSize       = 2 * sizeof(uint64_t) * 0,
        .methodOptionsOffset     = __builtin_offsetof(struct OSClassDescription_IOInterruptDispatchSource_t, methodOptions),
        .metaMethodOptionsSize   = 2 * sizeof(uint64_t) * 0,
        .metaMethodOptionsOffset = __builtin_offsetof(struct OSClassDescription_IOInterruptDispatchSource_t, metaMethodOptions),
        .queueNamesSize       = sizeof(IOInterruptDispatchSource_QueueNames),
        .queueNamesOffset     = __builtin_offsetof(struct OSClassDescription_IOInterruptDispatchSource_t, queueNames),
        .methodNamesSize         = sizeof(IOInterruptDispatchSource_MethodNames),
        .methodNamesOffset       = __builtin_offsetof(struct OSClassDescription_IOInterruptDispatchSource_t, methodNames),
        .metaMethodNamesSize     = sizeof(IOInterruptDispatchSourceMetaClass_MethodNames),
        .metaMethodNamesOffset   = __builtin_offsetof(struct OSClassDescription_IOInterruptDispatchSource_t, metaMethodNames),
        .flags                   = 1*kOSClassCanRemote,
        .resv1                   = {0},
    },
    .methodOptions =
    {
    },
    .metaMethodOptions =
    {
    },
    .queueNames      = IOInterruptDispatchSource_QueueNames,
    .methodNames     = IOInterruptDispatchSource_MethodNames,
    .metaMethodNames = IOInterruptDispatchSourceMetaClass_MethodNames,
};

OSMetaClass * gIOInterruptDispatchSourceMetaClass;

static kern_return_t
IOInterruptDispatchSource_New(OSMetaClass * instance);

const OSClassLoadInformation
IOInterruptDispatchSource_Class = 
{
    .description       = &OSClassDescription_IOInterruptDispatchSource.base,
    .metaPointer       = &gIOInterruptDispatchSourceMetaClass,
    .version           = 1,
    .instanceSize      = sizeof(IOInterruptDispatchSource),

    .resv2             = {0},

    .New               = &IOInterruptDispatchSource_New,
    .resv3             = {0},

};

extern const void * const
gIOInterruptDispatchSource_Declaration;
const void * const
gIOInterruptDispatchSource_Declaration
__attribute__((used,visibility("hidden"),section("__DATA_CONST,__osclassinfo,regular,no_dead_strip"),no_sanitize("address")))
    = &IOInterruptDispatchSource_Class;

static kern_return_t
IOInterruptDispatchSource_New(OSMetaClass * instance)
{
    if (!new(instance) IOInterruptDispatchSourceMetaClass) return (kIOReturnNoMemory);
    return (kIOReturnSuccess);
}

kern_return_t
IOInterruptDispatchSourceMetaClass::New(OSObject * instance)
{
    if (!new(instance) IOInterruptDispatchSource) return (kIOReturnNoMemory);
    return (kIOReturnSuccess);
}

#endif /* !KERNEL */

#if !KERNEL
#error Kernel-only experimental implementation
#endif
static_assert(sizeof(IOInterruptDispatchSource_Create_Msg_With_Content) == 140, "wire layout");
static_assert(alignof(IOInterruptDispatchSource_Create_Msg_With_Content) == 4, "wire layout");
static_assert(__builtin_offsetof(IOInterruptDispatchSource_Create_Msg_With_Content,content) == 84, "wire layout");
static_assert(sizeof(IOInterruptDispatchSource_Create_Rpl_With_Content) == 84, "wire layout");
static_assert(alignof(IOInterruptDispatchSource_Create_Rpl_With_Content) == 4, "wire layout");
static_assert(__builtin_offsetof(IOInterruptDispatchSource_Create_Rpl_With_Content,content) == 52, "wire layout");
static_assert(sizeof(IOInterruptDispatchSource_GetInterruptType_Msg_With_Content) == 116, "wire layout");
static_assert(alignof(IOInterruptDispatchSource_GetInterruptType_Msg_With_Content) == 4, "wire layout");
static_assert(__builtin_offsetof(IOInterruptDispatchSource_GetInterruptType_Msg_With_Content,content) == 68, "wire layout");
static_assert(sizeof(IOInterruptDispatchSource_GetInterruptType_Rpl_With_Content) == 68, "wire layout");
static_assert(alignof(IOInterruptDispatchSource_GetInterruptType_Rpl_With_Content) == 4, "wire layout");
static_assert(__builtin_offsetof(IOInterruptDispatchSource_GetInterruptType_Rpl_With_Content,content) == 36, "wire layout");
static_assert(sizeof(IOInterruptDispatchSource_SetHandler_Msg_With_Content) == 108, "wire layout");
static_assert(alignof(IOInterruptDispatchSource_SetHandler_Msg_With_Content) == 4, "wire layout");
static_assert(__builtin_offsetof(IOInterruptDispatchSource_SetHandler_Msg_With_Content,content) == 68, "wire layout");
static_assert(sizeof(IOInterruptDispatchSource_SetHandler_Rpl_With_Content) == 60, "wire layout");
static_assert(alignof(IOInterruptDispatchSource_SetHandler_Rpl_With_Content) == 4, "wire layout");
static_assert(__builtin_offsetof(IOInterruptDispatchSource_SetHandler_Rpl_With_Content,content) == 36, "wire layout");
static_assert(sizeof(IOInterruptDispatchSource_InterruptOccurred_Msg_With_Content) == 124, "wire layout");
static_assert(alignof(IOInterruptDispatchSource_InterruptOccurred_Msg_With_Content) == 4, "wire layout");
static_assert(__builtin_offsetof(IOInterruptDispatchSource_InterruptOccurred_Msg_With_Content,content) == 68, "wire layout");
static_assert(sizeof(IOInterruptDispatchSource_InterruptOccurred_Rpl_With_Content) == 60, "wire layout");
static_assert(alignof(IOInterruptDispatchSource_InterruptOccurred_Rpl_With_Content) == 4, "wire layout");
static_assert(__builtin_offsetof(IOInterruptDispatchSource_InterruptOccurred_Rpl_With_Content,content) == 36, "wire layout");
#define MESSAGE_CONTENT(__field) (requestContent.__field)

kern_return_t
IOInterruptDispatchSource::Dispatch(const IORPC rpc)
{
    return _Dispatch(this, rpc);
}

kern_return_t
IOInterruptDispatchSource::_Dispatch(IOInterruptDispatchSource * self, const IORPC rpc)
{
    kern_return_t ret = kIOReturnUnsupported;
    XnuWireView view = {};
    if (!xnu_wire_read(rpc.message,rpc.sendSize,false,nullptr,0,view)) return kIOReturnIPCError;
    switch (view.header.msgid)
    {
        case IOInterruptDispatchSource_SetHandler_ID:
        {
            ret = IOInterruptDispatchSource::SetHandler_Invoke(rpc, self, +[](OSMetaClassBase *target, OSAction * action) -> kern_return_t { return static_cast<IOInterruptDispatchSource *>(target)->SetHandler_Impl(action); });
            break;
        }
        case IODispatchSource_SetEnableWithCompletion_ID:
        {
            ret = IODispatchSource::SetEnableWithCompletion_Invoke(rpc, self, +[](OSMetaClassBase *target, bool enable, IODispatchSourceCancelHandler handler) -> kern_return_t { return static_cast<IOInterruptDispatchSource *>(target)->SetEnableWithCompletion_Impl(enable, handler); });
            break;
        }
        case IODispatchSource_Cancel_ID:
        {
            ret = IODispatchSource::Cancel_Invoke(rpc, self, +[](OSMetaClassBase *target, IODispatchSourceCancelHandler handler) -> kern_return_t { return static_cast<IOInterruptDispatchSource *>(target)->Cancel_Impl(handler); });
            break;
        }
        case IODispatchSource_CheckForWork_ID:
        {
            ret = IODispatchSource::CheckForWork_Invoke(rpc, self, +[](OSMetaClassBase *target, const IORPC rpc, bool synchronous) -> kern_return_t { return static_cast<IOInterruptDispatchSource *>(target)->CheckForWork_Impl(rpc, synchronous); });
            break;
        }
        case IOInterruptDispatchSource_InterruptOccurred_ID:
        {
            ret = IOInterruptDispatchSource::InterruptOccurred_Invoke(rpc, self, +[](OSMetaClassBase *target, OSAction * action, uint64_t count, uint64_t time) -> void { return static_cast<IOInterruptDispatchSource *>(target)->InterruptOccurred_Impl(action, count, time); });
            break;
        }

        default:
            ret = IODispatchSource::_Dispatch(self, rpc);
            break;
    }

    return (ret);
}

#if KERNEL
kern_return_t
IOInterruptDispatchSource::MetaClass::Dispatch(const IORPC rpc)
{
#else /* KERNEL */
kern_return_t
IOInterruptDispatchSourceMetaClass::Dispatch(const IORPC rpc)
{
#endif /* !KERNEL */

    kern_return_t ret = kIOReturnUnsupported;
    XnuWireView view = {};
    if (!xnu_wire_read(rpc.message,rpc.sendSize,false,nullptr,0,view)) return kIOReturnIPCError;
    switch (view.header.msgid)
    {
#if KERNEL
        case IOInterruptDispatchSource_Create_ID:
            ret = IOInterruptDispatchSource::Create_Invoke(rpc, &IOInterruptDispatchSource::Create_Impl);
            break;
#endif /* !KERNEL */
#if KERNEL
        case IOInterruptDispatchSource_GetInterruptType_ID:
            ret = IOInterruptDispatchSource::GetInterruptType_Invoke(rpc, &IOInterruptDispatchSource::GetInterruptType_Impl);
            break;
#endif /* !KERNEL */

        default:
            ret = OSMetaClassBase::Dispatch(rpc);
            break;
    }

    return (ret);
}

kern_return_t
IOInterruptDispatchSource::Create_Call(
        IOService * provider,
        uint32_t index,
        IODispatchQueue * queue,
        IOInterruptDispatchSource ** source)
{
    kern_return_t ret;
    union
    {
        IOInterruptDispatchSource_Create_Msg_With_Content msg;
        struct
        {
            IOInterruptDispatchSource_Create_Rpl_With_Content rpl;
            mach_msg_max_trailer_t trailer;
        } rpl;
    } buf;
    struct IOInterruptDispatchSource_Create_Msg_With_Content * msg = &buf.msg;
    struct IOInterruptDispatchSource_Create_Rpl_With_Content * rpl = &buf.rpl.rpl;

    IOInterruptDispatchSource_Create_Msg_Content requestContent = {};
    IOInterruptDispatchSource_Create_Rpl_Content replyContent = {};
    memset(msg, 0, sizeof(*msg));
    msg->mach.msgh.msgh_id   = kIORPCVersion190615;
    msg->mach.msgh.msgh_size = sizeof(*msg);
    requestContent.__hdr.flags = 0*kIORPCMessageOneway
                             | 0*kIORPCMessageSimpleReply
                             | 0*kIORPCMessageLocalHost
                             | 0*kIORPCMessageOnqueue;
    requestContent.__hdr.msgid = IOInterruptDispatchSource_Create_ID;
    requestContent.__object = (OSObjectRef) OSTypeID(IOInterruptDispatchSource);
    requestContent.__hdr.objectRefs = IOInterruptDispatchSource_Create_Msg_ObjRefs;
    msg->mach.msgh_body.msgh_descriptor_count = 3;

    msg->__object__descriptor.type = MACH_MSG_PORT_DESCRIPTOR;

    msg->provider__descriptor.type = MACH_MSG_PORT_DESCRIPTOR;
    requestContent.provider = (OSObjectRef) provider;

    requestContent.index = index;

    msg->queue__descriptor.type = MACH_MSG_PORT_DESCRIPTOR;
    requestContent.queue = (OSObjectRef) queue;

    __builtin_memcpy(msg->content,&requestContent,sizeof(requestContent));
    IORPC rpc = { .message = &buf.msg.mach, .reply = &buf.rpl.rpl.mach, .sendSize = sizeof(buf.msg), .replySize = sizeof(buf.rpl) };
    ret = OSMTypeID(IOInterruptDispatchSource)->Invoke(rpc);

    if (kIOReturnSuccess == ret) {
        XnuWireView view = {};
        const unsigned char replyTypes[] = {MACH_MSG_PORT_DESCRIPTOR};
        if (!xnu_wire_read(rpl,sizeof(buf.rpl),true,replyTypes,1,view) ||
            view.descriptorCount != 1 || view.wireSize != sizeof(*rpl) ||
            view.contentOffset != __builtin_offsetof(IOInterruptDispatchSource_Create_Rpl_With_Content,content))
            return kIOReturnIPCError;
        __builtin_memcpy(&replyContent,rpl->content,sizeof(replyContent));
    }
    if (kIOReturnSuccess == ret)
    do {
        {
            if (rpl->mach.msgh.msgh_size                  != sizeof(*rpl)) { ret = kIOReturnIPCError; break; };
            if (replyContent.__hdr.msgid                  != IOInterruptDispatchSource_Create_ID) { ret = kIOReturnIPCError; break; };
            if (rpl->mach.msgh_body.msgh_descriptor_count != 1) { ret = kIOReturnIPCError; break; };
            if (IOInterruptDispatchSource_Create_Rpl_ObjRefs   != replyContent.__hdr.objectRefs) { ret = kIOReturnIPCError; break; };
        }
    }
    while (false);
    if (kIOReturnSuccess == ret)
    {
        *source = OSDynamicCast(IOInterruptDispatchSource, (OSObject *) replyContent.source);
        if (replyContent.source && !*source) ret = kIOReturnBadArgument;
    }


    return (ret);
}

kern_return_t
IOInterruptDispatchSource::GetInterruptType(
        IOService * provider,
        uint32_t index,
        uint64_t * interruptType)
{
    kern_return_t ret;
    union
    {
        IOInterruptDispatchSource_GetInterruptType_Msg_With_Content msg;
        struct
        {
            IOInterruptDispatchSource_GetInterruptType_Rpl_With_Content rpl;
            mach_msg_max_trailer_t trailer;
        } rpl;
    } buf;
    struct IOInterruptDispatchSource_GetInterruptType_Msg_With_Content * msg = &buf.msg;
    struct IOInterruptDispatchSource_GetInterruptType_Rpl_With_Content * rpl = &buf.rpl.rpl;

    IOInterruptDispatchSource_GetInterruptType_Msg_Content requestContent = {};
    IOInterruptDispatchSource_GetInterruptType_Rpl_Content replyContent = {};
    memset(msg, 0, sizeof(*msg));
    msg->mach.msgh.msgh_id   = kIORPCVersion190615;
    msg->mach.msgh.msgh_size = sizeof(*msg);
    requestContent.__hdr.flags = 0*kIORPCMessageOneway
                             | 1*kIORPCMessageSimpleReply
                             | 0*kIORPCMessageLocalHost
                             | 0*kIORPCMessageOnqueue;
    requestContent.__hdr.msgid = IOInterruptDispatchSource_GetInterruptType_ID;
    requestContent.__object = (OSObjectRef) OSTypeID(IOInterruptDispatchSource);
    requestContent.__hdr.objectRefs = IOInterruptDispatchSource_GetInterruptType_Msg_ObjRefs;
    msg->mach.msgh_body.msgh_descriptor_count = 2;

    msg->__object__descriptor.type = MACH_MSG_PORT_DESCRIPTOR;

    msg->provider__descriptor.type = MACH_MSG_PORT_DESCRIPTOR;
    requestContent.provider = (OSObjectRef) provider;

    requestContent.index = index;

    __builtin_memcpy(msg->content,&requestContent,sizeof(requestContent));
    IORPC rpc = { .message = &buf.msg.mach, .reply = &buf.rpl.rpl.mach, .sendSize = sizeof(buf.msg), .replySize = sizeof(buf.rpl) };
    ret = OSMTypeID(IOInterruptDispatchSource)->Invoke(rpc);

    if (kIOReturnSuccess == ret) {
        XnuWireView view = {};
        if (!xnu_wire_read(rpl,sizeof(buf.rpl),true,nullptr,0,view) ||
            view.descriptorCount != 0 || view.wireSize != sizeof(*rpl) ||
            view.contentOffset != __builtin_offsetof(IOInterruptDispatchSource_GetInterruptType_Rpl_With_Content,content))
            return kIOReturnIPCError;
        __builtin_memcpy(&replyContent,rpl->content,sizeof(replyContent));
    }
    if (kIOReturnSuccess == ret)
    do {
        {
            if (rpl->mach.msgh.msgh_size                  != sizeof(*rpl)) { ret = kIOReturnIPCError; break; };
            if (replyContent.__hdr.msgid                  != IOInterruptDispatchSource_GetInterruptType_ID) { ret = kIOReturnIPCError; break; };
            if (rpl->mach.msgh_body.msgh_descriptor_count != 0) { ret = kIOReturnIPCError; break; };
            if (IOInterruptDispatchSource_GetInterruptType_Rpl_ObjRefs   != replyContent.__hdr.objectRefs) { ret = kIOReturnIPCError; break; };
        }
    }
    while (false);
    if (kIOReturnSuccess == ret)
    {
        if (interruptType) *interruptType = replyContent.interruptType;
    }


    return (ret);
}

kern_return_t
IOInterruptDispatchSource::SetHandler(
        OSAction * action,
        OSDispatchMethod supermethod)
{
    kern_return_t ret;
    union
    {
        IOInterruptDispatchSource_SetHandler_Msg_With_Content msg;
        struct
        {
            IOInterruptDispatchSource_SetHandler_Rpl_With_Content rpl;
            mach_msg_max_trailer_t trailer;
        } rpl;
    } buf;
    struct IOInterruptDispatchSource_SetHandler_Msg_With_Content * msg = &buf.msg;
    struct IOInterruptDispatchSource_SetHandler_Rpl_With_Content * rpl = &buf.rpl.rpl;

    IOInterruptDispatchSource_SetHandler_Msg_Content requestContent = {};
    IOInterruptDispatchSource_SetHandler_Rpl_Content replyContent = {};
    memset(msg, 0, sizeof(*msg));
    msg->mach.msgh.msgh_id   = kIORPCVersion190615;
    msg->mach.msgh.msgh_size = sizeof(*msg);
    requestContent.__hdr.flags = 0*kIORPCMessageOneway
                             | 1*kIORPCMessageSimpleReply
                             | 0*kIORPCMessageLocalHost
                             | 0*kIORPCMessageOnqueue;
    requestContent.__hdr.msgid = IOInterruptDispatchSource_SetHandler_ID;
    requestContent.__object = (OSObjectRef) this;
    requestContent.__hdr.objectRefs = IOInterruptDispatchSource_SetHandler_Msg_ObjRefs;
    msg->mach.msgh_body.msgh_descriptor_count = 2;

    msg->__object__descriptor.type = MACH_MSG_PORT_DESCRIPTOR;

    msg->action__descriptor.type = MACH_MSG_PORT_DESCRIPTOR;
    requestContent.action = (OSObjectRef) action;

    __builtin_memcpy(msg->content,&requestContent,sizeof(requestContent));
    IORPC rpc = { .message = &buf.msg.mach, .reply = &buf.rpl.rpl.mach, .sendSize = sizeof(buf.msg), .replySize = sizeof(buf.rpl) };
    if (supermethod) ret = supermethod((OSObject *)this, rpc);
    else             ret = ((OSObject *)this)->Invoke(rpc);

    if (kIOReturnSuccess == ret) {
        XnuWireView view = {};
        if (!xnu_wire_read(rpl,sizeof(buf.rpl),true,nullptr,0,view) ||
            view.descriptorCount != 0 || view.wireSize != sizeof(*rpl) ||
            view.contentOffset != __builtin_offsetof(IOInterruptDispatchSource_SetHandler_Rpl_With_Content,content))
            return kIOReturnIPCError;
        __builtin_memcpy(&replyContent,rpl->content,sizeof(replyContent));
    }
    if (kIOReturnSuccess == ret)
    do {
        {
            if (rpl->mach.msgh.msgh_size                  != sizeof(*rpl)) { ret = kIOReturnIPCError; break; };
            if (replyContent.__hdr.msgid                  != IOInterruptDispatchSource_SetHandler_ID) { ret = kIOReturnIPCError; break; };
            if (rpl->mach.msgh_body.msgh_descriptor_count != 0) { ret = kIOReturnIPCError; break; };
            if (IOInterruptDispatchSource_SetHandler_Rpl_ObjRefs   != replyContent.__hdr.objectRefs) { ret = kIOReturnIPCError; break; };
        }
    }
    while (false);
    if (kIOReturnSuccess == ret)
    {
    }


    return (ret);
}

kern_return_t
IOInterruptDispatchSource::InterruptOccurred(
        IORPC rpc,
        OSAction * action,
        uint64_t count,
        uint64_t time,
        OSDispatchMethod supermethod)
{
    if (!action || !rpc.reply || reinterpret_cast<uintptr_t>(rpc.reply)%4 || rpc.replySize < sizeof(IOInterruptDispatchSource_InterruptOccurred_Msg_With_Content)) return kIOReturnIPCError;
    kern_return_t ret;
    struct IOInterruptDispatchSource_InterruptOccurred_Msg_With_Content * msg = (typeof(msg)) rpc.reply;


    IOInterruptDispatchSource_InterruptOccurred_Msg_Content requestContent = {};
    memset(msg, 0, sizeof(*msg));
    msg->mach.msgh.msgh_id   = kIORPCVersion190615;
    msg->mach.msgh.msgh_size = sizeof(*msg);
    requestContent.__hdr.flags = 1*kIORPCMessageOneway
                             | 1*kIORPCMessageSimpleReply
                             | 0*kIORPCMessageLocalHost
                             | 1*kIORPCMessageOnqueue;
    requestContent.__hdr.msgid = IOInterruptDispatchSource_InterruptOccurred_ID;
    requestContent.__object = (OSObjectRef) action;
    requestContent.__hdr.objectRefs = IOInterruptDispatchSource_InterruptOccurred_Msg_ObjRefs;
    msg->mach.msgh_body.msgh_descriptor_count = 2;

    msg->__object__descriptor.type = MACH_MSG_PORT_DESCRIPTOR;

    msg->action__descriptor.type = MACH_MSG_PORT_DESCRIPTOR;
    requestContent.action = (OSObjectRef) action;

    requestContent.count = count;

    requestContent.time = time;


    __builtin_memcpy(msg->content,&requestContent,sizeof(requestContent));
    ret = kIOReturnSuccess;

    return (ret);
}

kern_return_t
IOInterruptDispatchSource::Create_Invoke(const IORPC _rpc,
        Create_Handler func)
{
    const IORPC &rpc = _rpc;
    const unsigned char requestTypes[] = {MACH_MSG_PORT_DESCRIPTOR, MACH_MSG_PORT_DESCRIPTOR, MACH_MSG_PORT_DESCRIPTOR};
    XnuWireView view = {};
    if (!func || !rpc.message || (reinterpret_cast<uintptr_t>(rpc.message)%4) ||
        !rpc.reply || (reinterpret_cast<uintptr_t>(rpc.reply)%4) ||
        rpc.replySize < sizeof(IOInterruptDispatchSource_Create_Rpl_With_Content) ||
        !xnu_wire_read(rpc.message,rpc.sendSize,false,requestTypes,3,view) ||
        view.wireSize < sizeof(IOInterruptDispatchSource_Create_Msg_With_Content) ||
        view.contentOffset != __builtin_offsetof(IOInterruptDispatchSource_Create_Msg_With_Content,content) ||
        view.header.objectRefs != IOInterruptDispatchSource_Create_Msg_ObjRefs ||
        view.header.msgid != IOInterruptDispatchSource_Create_ID || (view.header.flags & kIORPCMessageOneway))
        return kIOReturnIPCError;
    const auto *message = reinterpret_cast<const IOInterruptDispatchSource_Create_Msg_With_Content *>(rpc.message);
    IOInterruptDispatchSource_Create_Msg_Content requestContent;
    __builtin_memcpy(&requestContent,message->content,sizeof(requestContent));
    auto *reply = reinterpret_cast<IOInterruptDispatchSource_Create_Rpl_With_Content *>(rpc.reply);
    IOInterruptDispatchSource_Create_Rpl_Content replyContent = {};
    kern_return_t ret;
    IOService * provider;
    IODispatchQueue * queue;
    provider = OSDynamicCast(IOService, (OSObject *) MESSAGE_CONTENT(provider));
    if (!provider && MESSAGE_CONTENT(provider)) return (kIOReturnBadArgument);
    queue = OSDynamicCast(IODispatchQueue, (OSObject *) MESSAGE_CONTENT(queue));
    if (!queue && MESSAGE_CONTENT(queue)) return (kIOReturnBadArgument);

    IOInterruptDispatchSource *resultObject = nullptr;
    ret = (*func)(        provider,
        MESSAGE_CONTENT(index),
        queue,
        &resultObject);

    if (kIOReturnSuccess != ret) return (ret);

    replyContent.source = (OSObjectRef) resultObject;
    replyContent.__hdr.msgid = IOInterruptDispatchSource_Create_ID;
    replyContent.__hdr.flags = kIORPCMessageOneway;
    reply->mach.msgh.msgh_id   = kIORPCVersion190615Reply;
    reply->mach.msgh.msgh_size = sizeof(*reply);
    reply->mach.msgh_body.msgh_descriptor_count = 1;
    replyContent.__hdr.objectRefs = IOInterruptDispatchSource_Create_Rpl_ObjRefs;
    reply->source__descriptor = {};
    reply->source__descriptor.type = MACH_MSG_PORT_DESCRIPTOR;

    __builtin_memcpy(reply->content,&replyContent,sizeof(replyContent));
    return (ret);
}

kern_return_t
IOInterruptDispatchSource::GetInterruptType_Invoke(const IORPC _rpc,
        GetInterruptType_Handler func)
{
    const IORPC &rpc = _rpc;
    const unsigned char requestTypes[] = {MACH_MSG_PORT_DESCRIPTOR, MACH_MSG_PORT_DESCRIPTOR};
    XnuWireView view = {};
    if (!func || !rpc.message || (reinterpret_cast<uintptr_t>(rpc.message)%4) ||
        !rpc.reply || (reinterpret_cast<uintptr_t>(rpc.reply)%4) ||
        rpc.replySize < sizeof(IOInterruptDispatchSource_GetInterruptType_Rpl_With_Content) ||
        !xnu_wire_read(rpc.message,rpc.sendSize,false,requestTypes,2,view) ||
        view.wireSize < sizeof(IOInterruptDispatchSource_GetInterruptType_Msg_With_Content) ||
        view.contentOffset != __builtin_offsetof(IOInterruptDispatchSource_GetInterruptType_Msg_With_Content,content) ||
        view.header.objectRefs != IOInterruptDispatchSource_GetInterruptType_Msg_ObjRefs ||
        view.header.msgid != IOInterruptDispatchSource_GetInterruptType_ID || (view.header.flags & kIORPCMessageOneway))
        return kIOReturnIPCError;
    const auto *message = reinterpret_cast<const IOInterruptDispatchSource_GetInterruptType_Msg_With_Content *>(rpc.message);
    IOInterruptDispatchSource_GetInterruptType_Msg_Content requestContent;
    __builtin_memcpy(&requestContent,message->content,sizeof(requestContent));
    auto *reply = reinterpret_cast<IOInterruptDispatchSource_GetInterruptType_Rpl_With_Content *>(rpc.reply);
    IOInterruptDispatchSource_GetInterruptType_Rpl_Content replyContent = {};
    kern_return_t ret;
    IOService * provider;
    provider = OSDynamicCast(IOService, (OSObject *) MESSAGE_CONTENT(provider));
    if (!provider && MESSAGE_CONTENT(provider)) return (kIOReturnBadArgument);

    ret = (*func)(        provider,
        MESSAGE_CONTENT(index),
        &replyContent.interruptType);

    if (kIOReturnSuccess != ret) return (ret);

    replyContent.__hdr.msgid = IOInterruptDispatchSource_GetInterruptType_ID;
    replyContent.__hdr.flags = kIORPCMessageOneway;
    reply->mach.msgh.msgh_id   = kIORPCVersion190615Reply;
    reply->mach.msgh.msgh_size = sizeof(*reply);
    reply->mach.msgh_body.msgh_descriptor_count = 0;
    replyContent.__hdr.objectRefs = IOInterruptDispatchSource_GetInterruptType_Rpl_ObjRefs;

    __builtin_memcpy(reply->content,&replyContent,sizeof(replyContent));
    return (ret);
}

kern_return_t
IOInterruptDispatchSource::SetHandler_Invoke(const IORPC _rpc,
        OSMetaClassBase * target,
        SetHandler_Handler func)
{
    const IORPC &rpc = _rpc;
    const unsigned char requestTypes[] = {MACH_MSG_PORT_DESCRIPTOR, MACH_MSG_PORT_DESCRIPTOR};
    XnuWireView view = {};
    if (!target || !func || !rpc.message || (reinterpret_cast<uintptr_t>(rpc.message)%4) ||
        !rpc.reply || (reinterpret_cast<uintptr_t>(rpc.reply)%4) ||
        rpc.replySize < sizeof(IOInterruptDispatchSource_SetHandler_Rpl_With_Content) ||
        !xnu_wire_read(rpc.message,rpc.sendSize,false,requestTypes,2,view) ||
        view.wireSize < sizeof(IOInterruptDispatchSource_SetHandler_Msg_With_Content) ||
        view.contentOffset != __builtin_offsetof(IOInterruptDispatchSource_SetHandler_Msg_With_Content,content) ||
        view.header.objectRefs != IOInterruptDispatchSource_SetHandler_Msg_ObjRefs ||
        view.header.msgid != IOInterruptDispatchSource_SetHandler_ID || (view.header.flags & kIORPCMessageOneway))
        return kIOReturnIPCError;
    const auto *message = reinterpret_cast<const IOInterruptDispatchSource_SetHandler_Msg_With_Content *>(rpc.message);
    IOInterruptDispatchSource_SetHandler_Msg_Content requestContent;
    __builtin_memcpy(&requestContent,message->content,sizeof(requestContent));
    auto *reply = reinterpret_cast<IOInterruptDispatchSource_SetHandler_Rpl_With_Content *>(rpc.reply);
    IOInterruptDispatchSource_SetHandler_Rpl_Content replyContent = {};
    kern_return_t ret;
    OSAction * action;
    action = OSDynamicCast(OSAction, (OSObject *) MESSAGE_CONTENT(action));
    if (!action && MESSAGE_CONTENT(action)) return (kIOReturnBadArgument);

    ret = (*func)(target,
        action);

    if (kIOReturnSuccess != ret) return (ret);

    replyContent.__hdr.msgid = IOInterruptDispatchSource_SetHandler_ID;
    replyContent.__hdr.flags = kIORPCMessageOneway;
    reply->mach.msgh.msgh_id   = kIORPCVersion190615Reply;
    reply->mach.msgh.msgh_size = sizeof(*reply);
    reply->mach.msgh_body.msgh_descriptor_count = 0;
    replyContent.__hdr.objectRefs = IOInterruptDispatchSource_SetHandler_Rpl_ObjRefs;

    __builtin_memcpy(reply->content,&replyContent,sizeof(replyContent));
    return (ret);
}

kern_return_t
IOInterruptDispatchSource::InterruptOccurred_Invoke(const IORPC _rpc,
        OSMetaClassBase * target,
        InterruptOccurred_Handler func)
{
    return IOInterruptDispatchSource::InterruptOccurred_Invoke(_rpc, target, func, NULL);
}

kern_return_t
IOInterruptDispatchSource::InterruptOccurred_Invoke(const IORPC _rpc,
        OSMetaClassBase * target,
        InterruptOccurred_Handler func,
        const OSMetaClass * targetActionClass)
{
    const IORPC &rpc = _rpc;
    const unsigned char requestTypes[] = {MACH_MSG_PORT_DESCRIPTOR, MACH_MSG_PORT_DESCRIPTOR};
    XnuWireView view = {};
    if (!target || !func || !rpc.message || (reinterpret_cast<uintptr_t>(rpc.message)%4) ||
        !xnu_wire_read(rpc.message,rpc.sendSize,false,requestTypes,2,view) ||
        view.wireSize < sizeof(IOInterruptDispatchSource_InterruptOccurred_Msg_With_Content) ||
        view.contentOffset != __builtin_offsetof(IOInterruptDispatchSource_InterruptOccurred_Msg_With_Content,content) ||
        view.header.objectRefs != IOInterruptDispatchSource_InterruptOccurred_Msg_ObjRefs ||
        !(view.header.flags & kIORPCMessageOneway))
        return kIOReturnIPCError;
    const auto *message = reinterpret_cast<const IOInterruptDispatchSource_InterruptOccurred_Msg_With_Content *>(rpc.message);
    IOInterruptDispatchSource_InterruptOccurred_Msg_Content requestContent;
    __builtin_memcpy(&requestContent,message->content,sizeof(requestContent));
    OSAction * action;
    if (targetActionClass) {
        action = (OSAction *) OSMetaClassBase::safeMetaCast((OSObject *) MESSAGE_CONTENT(action), targetActionClass);
    } else {
        action = OSDynamicCast(OSAction, (OSObject *) MESSAGE_CONTENT(action));
    }
    if (!action && MESSAGE_CONTENT(action)) return (kIOReturnBadArgument);

    (*func)(target,
        action,
        MESSAGE_CONTENT(count),
        MESSAGE_CONTENT(time));


    return (kIOReturnSuccess);
}



