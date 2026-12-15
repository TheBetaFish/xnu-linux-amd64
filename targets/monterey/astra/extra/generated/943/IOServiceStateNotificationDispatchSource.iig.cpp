/* iig(DriverKit-440 portable Jan  9 2026 10:49:41) generated from IOServiceStateNotificationDispatchSource.iig */

#undef	IIG_IMPLEMENTATION
#define	IIG_IMPLEMENTATION 	IOServiceStateNotificationDispatchSource.iig

#if KERNEL
#include <libkern/c++/OSString.h>
#else
#include <DriverKit/DriverKit.h>
#endif /* KERNEL */
#include <DriverKit/IOReturn.h>
#include <DriverKit/IOServiceStateNotificationDispatchSource.h>



#if KERNEL
#include "wire.h"
#endif

#if __has_builtin(__builtin_load_member_function_pointer)
#define SimpleMemberFunctionCast(cfnty, self, func) (cfnty)__builtin_load_member_function_pointer(self, func)
#else
#define SimpleMemberFunctionCast(cfnty, self, func) ({ union { typeof(func) memfun; cfnty cfun; } pair; pair.memfun = func; pair.cfun; })
#endif


struct IOServiceStateNotificationDispatchSource_Create_Msg_Content
{
    IORPCMessage __hdr;
    OSObjectRef  __object;
    OSObjectRef  service;
    OSArray * items;
#if !defined(__LP64__)
    uint32_t __itemsPad;
#endif /* !defined(__LP64__) */
    OSObjectRef  queue;
};
#pragma pack(4)
struct IOServiceStateNotificationDispatchSource_Create_Msg
{
    IORPCMessageMach           mach;
    mach_msg_port_descriptor_t __object__descriptor;
    mach_msg_port_descriptor_t service__descriptor;
    mach_msg_ool_descriptor_t  items__descriptor;
    mach_msg_port_descriptor_t queue__descriptor;
};
struct IOServiceStateNotificationDispatchSource_Create_Msg_With_Content
{
    IORPCMessageMach           mach;
    mach_msg_port_descriptor_t __object__descriptor;
    mach_msg_port_descriptor_t service__descriptor;
    mach_msg_ool_descriptor_t  items__descriptor;
    mach_msg_port_descriptor_t queue__descriptor;
    unsigned char content[sizeof(IOServiceStateNotificationDispatchSource_Create_Msg_Content)];
};
#pragma pack()
#define IOServiceStateNotificationDispatchSource_Create_Msg_ObjRefs (4)

struct IOServiceStateNotificationDispatchSource_Create_Rpl_Content
{
    IORPCMessage __hdr;
    OSObjectRef  source;
};
#pragma pack(4)
struct IOServiceStateNotificationDispatchSource_Create_Rpl
{
    IORPCMessageMach           mach;
    mach_msg_port_descriptor_t source__descriptor;
};
struct IOServiceStateNotificationDispatchSource_Create_Rpl_With_Content
{
    IORPCMessageMach           mach;
    mach_msg_port_descriptor_t source__descriptor;
    unsigned char content[sizeof(IOServiceStateNotificationDispatchSource_Create_Rpl_Content)];
};
#pragma pack()
#define IOServiceStateNotificationDispatchSource_Create_Rpl_ObjRefs (1)


typedef union
{
    const IORPC rpc;
    struct
    {
        const struct IOServiceStateNotificationDispatchSource_Create_Msg_With_Content * message;
        struct IOServiceStateNotificationDispatchSource_Create_Rpl_With_Content       * reply;
        uint32_t sendSize;
        uint32_t replySize;
    };
} IOServiceStateNotificationDispatchSource_Create_Invocation;
struct IOServiceStateNotificationDispatchSource_SetHandler_Msg_Content
{
    IORPCMessage __hdr;
    OSObjectRef  __object;
    OSObjectRef  action;
};
#pragma pack(4)
struct IOServiceStateNotificationDispatchSource_SetHandler_Msg
{
    IORPCMessageMach           mach;
    mach_msg_port_descriptor_t __object__descriptor;
    mach_msg_port_descriptor_t action__descriptor;
};
struct IOServiceStateNotificationDispatchSource_SetHandler_Msg_With_Content
{
    IORPCMessageMach           mach;
    mach_msg_port_descriptor_t __object__descriptor;
    mach_msg_port_descriptor_t action__descriptor;
    unsigned char content[sizeof(IOServiceStateNotificationDispatchSource_SetHandler_Msg_Content)];
};
#pragma pack()
#define IOServiceStateNotificationDispatchSource_SetHandler_Msg_ObjRefs (2)

struct IOServiceStateNotificationDispatchSource_SetHandler_Rpl_Content
{
    IORPCMessage __hdr;
};
#pragma pack(4)
struct IOServiceStateNotificationDispatchSource_SetHandler_Rpl
{
    IORPCMessageMach           mach;
};
struct IOServiceStateNotificationDispatchSource_SetHandler_Rpl_With_Content
{
    IORPCMessageMach           mach;
    unsigned char content[sizeof(IOServiceStateNotificationDispatchSource_SetHandler_Rpl_Content)];
};
#pragma pack()
#define IOServiceStateNotificationDispatchSource_SetHandler_Rpl_ObjRefs (0)


typedef union
{
    const IORPC rpc;
    struct
    {
        const struct IOServiceStateNotificationDispatchSource_SetHandler_Msg_With_Content * message;
        struct IOServiceStateNotificationDispatchSource_SetHandler_Rpl_With_Content       * reply;
        uint32_t sendSize;
        uint32_t replySize;
    };
} IOServiceStateNotificationDispatchSource_SetHandler_Invocation;
struct IOServiceStateNotificationDispatchSource_StateNotificationBegin_Msg_Content
{
    IORPCMessage __hdr;
    OSObjectRef  __object;
};
#pragma pack(4)
struct IOServiceStateNotificationDispatchSource_StateNotificationBegin_Msg
{
    IORPCMessageMach           mach;
    mach_msg_port_descriptor_t __object__descriptor;
};
struct IOServiceStateNotificationDispatchSource_StateNotificationBegin_Msg_With_Content
{
    IORPCMessageMach           mach;
    mach_msg_port_descriptor_t __object__descriptor;
    unsigned char content[sizeof(IOServiceStateNotificationDispatchSource_StateNotificationBegin_Msg_Content)];
};
#pragma pack()
#define IOServiceStateNotificationDispatchSource_StateNotificationBegin_Msg_ObjRefs (1)

struct IOServiceStateNotificationDispatchSource_StateNotificationBegin_Rpl_Content
{
    IORPCMessage __hdr;
};
#pragma pack(4)
struct IOServiceStateNotificationDispatchSource_StateNotificationBegin_Rpl
{
    IORPCMessageMach           mach;
};
struct IOServiceStateNotificationDispatchSource_StateNotificationBegin_Rpl_With_Content
{
    IORPCMessageMach           mach;
    unsigned char content[sizeof(IOServiceStateNotificationDispatchSource_StateNotificationBegin_Rpl_Content)];
};
#pragma pack()
#define IOServiceStateNotificationDispatchSource_StateNotificationBegin_Rpl_ObjRefs (0)


typedef union
{
    const IORPC rpc;
    struct
    {
        const struct IOServiceStateNotificationDispatchSource_StateNotificationBegin_Msg_With_Content * message;
        struct IOServiceStateNotificationDispatchSource_StateNotificationBegin_Rpl_With_Content       * reply;
        uint32_t sendSize;
        uint32_t replySize;
    };
} IOServiceStateNotificationDispatchSource_StateNotificationBegin_Invocation;
struct IOServiceStateNotificationDispatchSource_StateNotificationReady_Msg_Content
{
    IORPCMessage __hdr;
    OSObjectRef  __object;
    OSObjectRef  action;
};
#pragma pack(4)
struct IOServiceStateNotificationDispatchSource_StateNotificationReady_Msg
{
    IORPCMessageMach           mach;
    mach_msg_port_descriptor_t __object__descriptor;
    mach_msg_port_descriptor_t action__descriptor;
};
struct IOServiceStateNotificationDispatchSource_StateNotificationReady_Msg_With_Content
{
    IORPCMessageMach           mach;
    mach_msg_port_descriptor_t __object__descriptor;
    mach_msg_port_descriptor_t action__descriptor;
    unsigned char content[sizeof(IOServiceStateNotificationDispatchSource_StateNotificationReady_Msg_Content)];
};
#pragma pack()
#define IOServiceStateNotificationDispatchSource_StateNotificationReady_Msg_ObjRefs (2)

struct IOServiceStateNotificationDispatchSource_StateNotificationReady_Rpl_Content
{
    IORPCMessage __hdr;
};
#pragma pack(4)
struct IOServiceStateNotificationDispatchSource_StateNotificationReady_Rpl
{
    IORPCMessageMach           mach;
};
struct IOServiceStateNotificationDispatchSource_StateNotificationReady_Rpl_With_Content
{
    IORPCMessageMach           mach;
    unsigned char content[sizeof(IOServiceStateNotificationDispatchSource_StateNotificationReady_Rpl_Content)];
};
#pragma pack()
#define IOServiceStateNotificationDispatchSource_StateNotificationReady_Rpl_ObjRefs (0)


typedef union
{
    const IORPC rpc;
    struct
    {
        const struct IOServiceStateNotificationDispatchSource_StateNotificationReady_Msg_With_Content * message;
        struct IOServiceStateNotificationDispatchSource_StateNotificationReady_Rpl_With_Content       * reply;
        uint32_t sendSize;
        uint32_t replySize;
    };
} IOServiceStateNotificationDispatchSource_StateNotificationReady_Invocation;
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
#endif /* !KERNEL */

#if KERNEL
OSDefineMetaClassAndStructors(IOServiceStateNotificationDispatchSource, IODispatchSource);
#endif /* KERNEL */

#if !KERNEL

#define IOServiceStateNotificationDispatchSource_QueueNames  ""

#define IOServiceStateNotificationDispatchSource_MethodNames  ""

#define IOServiceStateNotificationDispatchSourceMetaClass_MethodNames  ""

struct OSClassDescription_IOServiceStateNotificationDispatchSource_t
{
    OSClassDescription base;
    uint64_t           methodOptions[2 * 0];
    uint64_t           metaMethodOptions[2 * 0];
    char               queueNames[sizeof(IOServiceStateNotificationDispatchSource_QueueNames)];
    char               methodNames[sizeof(IOServiceStateNotificationDispatchSource_MethodNames)];
    char               metaMethodNames[sizeof(IOServiceStateNotificationDispatchSourceMetaClass_MethodNames)];
};

const struct OSClassDescription_IOServiceStateNotificationDispatchSource_t
OSClassDescription_IOServiceStateNotificationDispatchSource =
{
    .base =
    {
        .descriptionSize         = sizeof(OSClassDescription_IOServiceStateNotificationDispatchSource_t),
        .name                    = "IOServiceStateNotificationDispatchSource",
        .superName               = "IODispatchSource",
        .methodOptionsSize       = 2 * sizeof(uint64_t) * 0,
        .methodOptionsOffset     = __builtin_offsetof(struct OSClassDescription_IOServiceStateNotificationDispatchSource_t, methodOptions),
        .metaMethodOptionsSize   = 2 * sizeof(uint64_t) * 0,
        .metaMethodOptionsOffset = __builtin_offsetof(struct OSClassDescription_IOServiceStateNotificationDispatchSource_t, metaMethodOptions),
        .queueNamesSize       = sizeof(IOServiceStateNotificationDispatchSource_QueueNames),
        .queueNamesOffset     = __builtin_offsetof(struct OSClassDescription_IOServiceStateNotificationDispatchSource_t, queueNames),
        .methodNamesSize         = sizeof(IOServiceStateNotificationDispatchSource_MethodNames),
        .methodNamesOffset       = __builtin_offsetof(struct OSClassDescription_IOServiceStateNotificationDispatchSource_t, methodNames),
        .metaMethodNamesSize     = sizeof(IOServiceStateNotificationDispatchSourceMetaClass_MethodNames),
        .metaMethodNamesOffset   = __builtin_offsetof(struct OSClassDescription_IOServiceStateNotificationDispatchSource_t, metaMethodNames),
        .flags                   = 1*kOSClassCanRemote,
        .resv1                   = {0},
    },
    .methodOptions =
    {
    },
    .metaMethodOptions =
    {
    },
    .queueNames      = IOServiceStateNotificationDispatchSource_QueueNames,
    .methodNames     = IOServiceStateNotificationDispatchSource_MethodNames,
    .metaMethodNames = IOServiceStateNotificationDispatchSourceMetaClass_MethodNames,
};

OSMetaClass * gIOServiceStateNotificationDispatchSourceMetaClass;

static kern_return_t
IOServiceStateNotificationDispatchSource_New(OSMetaClass * instance);

const OSClassLoadInformation
IOServiceStateNotificationDispatchSource_Class = 
{
    .description       = &OSClassDescription_IOServiceStateNotificationDispatchSource.base,
    .metaPointer       = &gIOServiceStateNotificationDispatchSourceMetaClass,
    .version           = 1,
    .instanceSize      = sizeof(IOServiceStateNotificationDispatchSource),

    .resv2             = {0},

    .New               = &IOServiceStateNotificationDispatchSource_New,
    .resv3             = {0},

};

extern const void * const
gIOServiceStateNotificationDispatchSource_Declaration;
const void * const
gIOServiceStateNotificationDispatchSource_Declaration
__attribute__((used,visibility("hidden"),section("__DATA_CONST,__osclassinfo,regular,no_dead_strip"),no_sanitize("address")))
    = &IOServiceStateNotificationDispatchSource_Class;

static kern_return_t
IOServiceStateNotificationDispatchSource_New(OSMetaClass * instance)
{
    if (!new(instance) IOServiceStateNotificationDispatchSourceMetaClass) return (kIOReturnNoMemory);
    return (kIOReturnSuccess);
}

kern_return_t
IOServiceStateNotificationDispatchSourceMetaClass::New(OSObject * instance)
{
    if (!new(instance) IOServiceStateNotificationDispatchSource) return (kIOReturnNoMemory);
    return (kIOReturnSuccess);
}

#endif /* !KERNEL */

#if !KERNEL
#error Kernel-only experimental implementation
#endif
static_assert(sizeof(IOServiceStateNotificationDispatchSource_Create_Msg_With_Content) == 156, "wire layout");
static_assert(alignof(IOServiceStateNotificationDispatchSource_Create_Msg_With_Content) == 4, "wire layout");
static_assert(__builtin_offsetof(IOServiceStateNotificationDispatchSource_Create_Msg_With_Content,content) == 100, "wire layout");
static_assert(sizeof(IOServiceStateNotificationDispatchSource_Create_Rpl_With_Content) == 84, "wire layout");
static_assert(alignof(IOServiceStateNotificationDispatchSource_Create_Rpl_With_Content) == 4, "wire layout");
static_assert(__builtin_offsetof(IOServiceStateNotificationDispatchSource_Create_Rpl_With_Content,content) == 52, "wire layout");
static_assert(sizeof(IOServiceStateNotificationDispatchSource_SetHandler_Msg_With_Content) == 108, "wire layout");
static_assert(alignof(IOServiceStateNotificationDispatchSource_SetHandler_Msg_With_Content) == 4, "wire layout");
static_assert(__builtin_offsetof(IOServiceStateNotificationDispatchSource_SetHandler_Msg_With_Content,content) == 68, "wire layout");
static_assert(sizeof(IOServiceStateNotificationDispatchSource_SetHandler_Rpl_With_Content) == 60, "wire layout");
static_assert(alignof(IOServiceStateNotificationDispatchSource_SetHandler_Rpl_With_Content) == 4, "wire layout");
static_assert(__builtin_offsetof(IOServiceStateNotificationDispatchSource_SetHandler_Rpl_With_Content,content) == 36, "wire layout");
static_assert(sizeof(IOServiceStateNotificationDispatchSource_StateNotificationBegin_Msg_With_Content) == 84, "wire layout");
static_assert(alignof(IOServiceStateNotificationDispatchSource_StateNotificationBegin_Msg_With_Content) == 4, "wire layout");
static_assert(__builtin_offsetof(IOServiceStateNotificationDispatchSource_StateNotificationBegin_Msg_With_Content,content) == 52, "wire layout");
static_assert(sizeof(IOServiceStateNotificationDispatchSource_StateNotificationBegin_Rpl_With_Content) == 60, "wire layout");
static_assert(alignof(IOServiceStateNotificationDispatchSource_StateNotificationBegin_Rpl_With_Content) == 4, "wire layout");
static_assert(__builtin_offsetof(IOServiceStateNotificationDispatchSource_StateNotificationBegin_Rpl_With_Content,content) == 36, "wire layout");
static_assert(sizeof(IOServiceStateNotificationDispatchSource_StateNotificationReady_Msg_With_Content) == 108, "wire layout");
static_assert(alignof(IOServiceStateNotificationDispatchSource_StateNotificationReady_Msg_With_Content) == 4, "wire layout");
static_assert(__builtin_offsetof(IOServiceStateNotificationDispatchSource_StateNotificationReady_Msg_With_Content,content) == 68, "wire layout");
static_assert(sizeof(IOServiceStateNotificationDispatchSource_StateNotificationReady_Rpl_With_Content) == 60, "wire layout");
static_assert(alignof(IOServiceStateNotificationDispatchSource_StateNotificationReady_Rpl_With_Content) == 4, "wire layout");
static_assert(__builtin_offsetof(IOServiceStateNotificationDispatchSource_StateNotificationReady_Rpl_With_Content,content) == 36, "wire layout");
#define MESSAGE_CONTENT(__field) (requestContent.__field)

kern_return_t
IOServiceStateNotificationDispatchSource::Dispatch(const IORPC rpc)
{
    return _Dispatch(this, rpc);
}

kern_return_t
IOServiceStateNotificationDispatchSource::_Dispatch(IOServiceStateNotificationDispatchSource * self, const IORPC rpc)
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
        case IODispatchSource_SetEnableWithCompletion_ID:
        {
            ret = IODispatchSource::SetEnableWithCompletion_Invoke(rpc, self, +[](OSMetaClassBase *target, bool enable, IODispatchSourceCancelHandler handler) -> kern_return_t { return static_cast<IOServiceStateNotificationDispatchSource *>(target)->SetEnableWithCompletion_Impl(enable, handler); });
            break;
        }
        case IODispatchSource_Cancel_ID:
        {
            ret = IODispatchSource::Cancel_Invoke(rpc, self, +[](OSMetaClassBase *target, IODispatchSourceCancelHandler handler) -> kern_return_t { return static_cast<IOServiceStateNotificationDispatchSource *>(target)->Cancel_Impl(handler); });
            break;
        }
#if KERNEL
        case IOServiceStateNotificationDispatchSource_SetHandler_ID:
        {
            ret = IOServiceStateNotificationDispatchSource::SetHandler_Invoke(rpc, self, +[](OSMetaClassBase *target, OSAction * action) -> kern_return_t { return static_cast<IOServiceStateNotificationDispatchSource *>(target)->SetHandler_Impl(action); });
            break;
        }
#endif /* !KERNEL */
#if KERNEL
        case IOServiceStateNotificationDispatchSource_StateNotificationBegin_ID:
        {
            ret = IOServiceStateNotificationDispatchSource::StateNotificationBegin_Invoke(rpc, self, +[](OSMetaClassBase *target) -> kern_return_t { return static_cast<IOServiceStateNotificationDispatchSource *>(target)->StateNotificationBegin_Impl(); });
            break;
        }
#endif /* !KERNEL */

        default:
            ret = IODispatchSource::_Dispatch(self, rpc);
            break;
    }

    return (ret);
}

#if KERNEL
kern_return_t
IOServiceStateNotificationDispatchSource::MetaClass::Dispatch(const IORPC rpc)
{
#else /* KERNEL */
kern_return_t
IOServiceStateNotificationDispatchSourceMetaClass::Dispatch(const IORPC rpc)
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
        case IOServiceStateNotificationDispatchSource_Create_ID:
            ret = IOServiceStateNotificationDispatchSource::Create_Invoke(rpc, &IOServiceStateNotificationDispatchSource::Create_Impl);
            break;
#endif /* !KERNEL */

        default:
            ret = OSMetaClassBase::Dispatch(rpc);
            break;
    }

    return (ret);
}

kern_return_t
IOServiceStateNotificationDispatchSource::Create_Call(
        IOService * service,
        OSArray * items,
        IODispatchQueue * queue,
        IOServiceStateNotificationDispatchSource ** source)
{
    kern_return_t ret;
    union
    {
        IOServiceStateNotificationDispatchSource_Create_Msg_With_Content msg;
        struct
        {
            IOServiceStateNotificationDispatchSource_Create_Rpl_With_Content rpl;
            mach_msg_max_trailer_t trailer;
        } rpl;
    } buf;
    struct IOServiceStateNotificationDispatchSource_Create_Msg_With_Content * msg = &buf.msg;
    struct IOServiceStateNotificationDispatchSource_Create_Rpl_With_Content * rpl = &buf.rpl.rpl;

    IOServiceStateNotificationDispatchSource_Create_Msg_Content requestContent = {};
    IOServiceStateNotificationDispatchSource_Create_Rpl_Content replyContent = {};
    memset(msg, 0, sizeof(*msg));
    msg->mach.msgh.msgh_id   = kIORPCVersion190615;
    msg->mach.msgh.msgh_size = sizeof(*msg);
    requestContent.__hdr.flags = 0*kIORPCMessageOneway
                             | 0*kIORPCMessageSimpleReply
                             | 0*kIORPCMessageLocalHost
                             | 0*kIORPCMessageOnqueue;
    requestContent.__hdr.msgid = IOServiceStateNotificationDispatchSource_Create_ID;
    requestContent.__object = (OSObjectRef) OSTypeID(IOServiceStateNotificationDispatchSource);
    requestContent.__hdr.objectRefs = IOServiceStateNotificationDispatchSource_Create_Msg_ObjRefs;
    msg->mach.msgh_body.msgh_descriptor_count = 4;

    msg->__object__descriptor.type = MACH_MSG_PORT_DESCRIPTOR;

    msg->service__descriptor.type = MACH_MSG_PORT_DESCRIPTOR;
    requestContent.service = (OSObjectRef) service;

    msg->items__descriptor.type = MACH_MSG_OOL_DESCRIPTOR;
    msg->items__descriptor.copy = MACH_MSG_VIRTUAL_COPY;
    msg->items__descriptor.address = (void *) __builtin_offsetof(IOServiceStateNotificationDispatchSource_Create_Msg_Content, items);
    requestContent.items = items;

    msg->queue__descriptor.type = MACH_MSG_PORT_DESCRIPTOR;
    requestContent.queue = (OSObjectRef) queue;

    __builtin_memcpy(msg->content, &requestContent, sizeof(requestContent));
    IORPC rpc = { .message = &buf.msg.mach, .reply = &buf.rpl.rpl.mach, .sendSize = sizeof(buf.msg), .replySize = sizeof(buf.rpl) };
    ret = OSMTypeID(IOServiceStateNotificationDispatchSource)->Invoke(rpc);

    if (kIOReturnSuccess == ret) {
        XnuWireView view = {};
        const unsigned char replyTypes[] = {MACH_MSG_PORT_DESCRIPTOR};
        if (!xnu_wire_read(rpl, sizeof(buf.rpl), true, replyTypes, 1, view) ||
            view.descriptorCount != 1 || view.wireSize != sizeof(*rpl) ||
            view.contentOffset != __builtin_offsetof(IOServiceStateNotificationDispatchSource_Create_Rpl_With_Content, content))
            return kIOReturnIPCError;
        __builtin_memcpy(&replyContent, rpl->content, sizeof(replyContent));
    }
    if (kIOReturnSuccess == ret)
    do {
        {
            if (rpl->mach.msgh.msgh_size                  != sizeof(*rpl)) { ret = kIOReturnIPCError; break; };
            if (replyContent.__hdr.msgid                  != IOServiceStateNotificationDispatchSource_Create_ID) { ret = kIOReturnIPCError; break; };
            if (rpl->mach.msgh_body.msgh_descriptor_count != 1) { ret = kIOReturnIPCError; break; };
            if (IOServiceStateNotificationDispatchSource_Create_Rpl_ObjRefs   != replyContent.__hdr.objectRefs) { ret = kIOReturnIPCError; break; };
        }
    }
    while (false);
    if (kIOReturnSuccess == ret)
    {
        *source = OSDynamicCast(IOServiceStateNotificationDispatchSource, (OSObject *) replyContent.source);
        if (replyContent.source && !*source) ret = kIOReturnBadArgument;
    }


    return (ret);
}

kern_return_t
IOServiceStateNotificationDispatchSource::SetHandler(
        OSAction * action,
        OSDispatchMethod supermethod)
{
    kern_return_t ret;
    union
    {
        IOServiceStateNotificationDispatchSource_SetHandler_Msg_With_Content msg;
        struct
        {
            IOServiceStateNotificationDispatchSource_SetHandler_Rpl_With_Content rpl;
            mach_msg_max_trailer_t trailer;
        } rpl;
    } buf;
    struct IOServiceStateNotificationDispatchSource_SetHandler_Msg_With_Content * msg = &buf.msg;
    struct IOServiceStateNotificationDispatchSource_SetHandler_Rpl_With_Content * rpl = &buf.rpl.rpl;

    IOServiceStateNotificationDispatchSource_SetHandler_Msg_Content requestContent = {};
    IOServiceStateNotificationDispatchSource_SetHandler_Rpl_Content replyContent = {};
    memset(msg, 0, sizeof(*msg));
    msg->mach.msgh.msgh_id   = kIORPCVersion190615;
    msg->mach.msgh.msgh_size = sizeof(*msg);
    requestContent.__hdr.flags = 0*kIORPCMessageOneway
                             | 1*kIORPCMessageSimpleReply
                             | 0*kIORPCMessageLocalHost
                             | 0*kIORPCMessageOnqueue;
    requestContent.__hdr.msgid = IOServiceStateNotificationDispatchSource_SetHandler_ID;
    requestContent.__object = (OSObjectRef) this;
    requestContent.__hdr.objectRefs = IOServiceStateNotificationDispatchSource_SetHandler_Msg_ObjRefs;
    msg->mach.msgh_body.msgh_descriptor_count = 2;

    msg->__object__descriptor.type = MACH_MSG_PORT_DESCRIPTOR;

    msg->action__descriptor.type = MACH_MSG_PORT_DESCRIPTOR;
    requestContent.action = (OSObjectRef) action;

    __builtin_memcpy(msg->content, &requestContent, sizeof(requestContent));
    IORPC rpc = { .message = &buf.msg.mach, .reply = &buf.rpl.rpl.mach, .sendSize = sizeof(buf.msg), .replySize = sizeof(buf.rpl) };
    if (supermethod) ret = supermethod((OSObject *)this, rpc);
    else             ret = ((OSObject *)this)->Invoke(rpc);

    if (kIOReturnSuccess == ret) {
        XnuWireView view = {};
        if (!xnu_wire_read(rpl, sizeof(buf.rpl), true, nullptr, 0, view) ||
            view.descriptorCount != 0 || view.wireSize != sizeof(*rpl) ||
            view.contentOffset != __builtin_offsetof(IOServiceStateNotificationDispatchSource_SetHandler_Rpl_With_Content, content))
            return kIOReturnIPCError;
        __builtin_memcpy(&replyContent, rpl->content, sizeof(replyContent));
    }
    if (kIOReturnSuccess == ret)
    do {
        {
            if (rpl->mach.msgh.msgh_size                  != sizeof(*rpl)) { ret = kIOReturnIPCError; break; };
            if (replyContent.__hdr.msgid                  != IOServiceStateNotificationDispatchSource_SetHandler_ID) { ret = kIOReturnIPCError; break; };
            if (rpl->mach.msgh_body.msgh_descriptor_count != 0) { ret = kIOReturnIPCError; break; };
            if (IOServiceStateNotificationDispatchSource_SetHandler_Rpl_ObjRefs   != replyContent.__hdr.objectRefs) { ret = kIOReturnIPCError; break; };
        }
    }
    while (false);
    if (kIOReturnSuccess == ret)
    {
    }


    return (ret);
}

kern_return_t
IOServiceStateNotificationDispatchSource::StateNotificationBegin(        OSDispatchMethod supermethod)
{
    kern_return_t ret;
    union
    {
        IOServiceStateNotificationDispatchSource_StateNotificationBegin_Msg_With_Content msg;
        struct
        {
            IOServiceStateNotificationDispatchSource_StateNotificationBegin_Rpl_With_Content rpl;
            mach_msg_max_trailer_t trailer;
        } rpl;
    } buf;
    struct IOServiceStateNotificationDispatchSource_StateNotificationBegin_Msg_With_Content * msg = &buf.msg;
    struct IOServiceStateNotificationDispatchSource_StateNotificationBegin_Rpl_With_Content * rpl = &buf.rpl.rpl;

    IOServiceStateNotificationDispatchSource_StateNotificationBegin_Msg_Content requestContent = {};
    IOServiceStateNotificationDispatchSource_StateNotificationBegin_Rpl_Content replyContent = {};
    memset(msg, 0, sizeof(*msg));
    msg->mach.msgh.msgh_id   = kIORPCVersion190615;
    msg->mach.msgh.msgh_size = sizeof(*msg);
    requestContent.__hdr.flags = 0*kIORPCMessageOneway
                             | 1*kIORPCMessageSimpleReply
                             | 0*kIORPCMessageLocalHost
                             | 0*kIORPCMessageOnqueue;
    requestContent.__hdr.msgid = IOServiceStateNotificationDispatchSource_StateNotificationBegin_ID;
    requestContent.__object = (OSObjectRef) this;
    requestContent.__hdr.objectRefs = IOServiceStateNotificationDispatchSource_StateNotificationBegin_Msg_ObjRefs;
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
            view.contentOffset != __builtin_offsetof(IOServiceStateNotificationDispatchSource_StateNotificationBegin_Rpl_With_Content, content))
            return kIOReturnIPCError;
        __builtin_memcpy(&replyContent, rpl->content, sizeof(replyContent));
    }
    if (kIOReturnSuccess == ret)
    do {
        {
            if (rpl->mach.msgh.msgh_size                  != sizeof(*rpl)) { ret = kIOReturnIPCError; break; };
            if (replyContent.__hdr.msgid                  != IOServiceStateNotificationDispatchSource_StateNotificationBegin_ID) { ret = kIOReturnIPCError; break; };
            if (rpl->mach.msgh_body.msgh_descriptor_count != 0) { ret = kIOReturnIPCError; break; };
            if (IOServiceStateNotificationDispatchSource_StateNotificationBegin_Rpl_ObjRefs   != replyContent.__hdr.objectRefs) { ret = kIOReturnIPCError; break; };
        }
    }
    while (false);
    if (kIOReturnSuccess == ret)
    {
    }


    return (ret);
}

void
IOServiceStateNotificationDispatchSource::StateNotificationReady(
        OSAction * action,
        OSDispatchMethod supermethod)
{
    kern_return_t ret;
    union
    {
        IOServiceStateNotificationDispatchSource_StateNotificationReady_Msg_With_Content msg;
    } buf;
    struct IOServiceStateNotificationDispatchSource_StateNotificationReady_Msg_With_Content * msg = &buf.msg;

    IOServiceStateNotificationDispatchSource_StateNotificationReady_Msg_Content requestContent = {};
    memset(msg, 0, sizeof(*msg));
    msg->mach.msgh.msgh_id   = kIORPCVersion190615;
    msg->mach.msgh.msgh_size = sizeof(*msg);
    requestContent.__hdr.flags = 1*kIORPCMessageOneway
                             | 1*kIORPCMessageSimpleReply
                             | 0*kIORPCMessageLocalHost
                             | 0*kIORPCMessageOnqueue;
    requestContent.__hdr.msgid = IOServiceStateNotificationDispatchSource_StateNotificationReady_ID;
    requestContent.__object = (OSObjectRef) action;
    requestContent.__hdr.objectRefs = IOServiceStateNotificationDispatchSource_StateNotificationReady_Msg_ObjRefs;
    msg->mach.msgh_body.msgh_descriptor_count = 2;

    msg->__object__descriptor.type = MACH_MSG_PORT_DESCRIPTOR;

    msg->action__descriptor.type = MACH_MSG_PORT_DESCRIPTOR;
    requestContent.action = (OSObjectRef) action;

    __builtin_memcpy(msg->content, &requestContent, sizeof(requestContent));
    IORPC rpc = { .message = &buf.msg.mach, .reply = NULL, .sendSize = sizeof(*msg), .replySize = 0 };
    ret = action->Invoke(rpc);

}

kern_return_t
IOServiceStateNotificationDispatchSource::Create_Invoke(const IORPC _rpc,
        Create_Handler func)
{
    const IORPC &rpc = _rpc;
    const unsigned char requestTypes[] = {MACH_MSG_PORT_DESCRIPTOR, MACH_MSG_PORT_DESCRIPTOR, MACH_MSG_OOL_DESCRIPTOR, MACH_MSG_PORT_DESCRIPTOR};
    XnuWireView view = {};
    if (!func || !rpc.message || (reinterpret_cast<uintptr_t>(rpc.message) % 4) ||
        !rpc.reply || (reinterpret_cast<uintptr_t>(rpc.reply) % 4) ||
        rpc.replySize < sizeof(IOServiceStateNotificationDispatchSource_Create_Rpl_With_Content) ||
        !xnu_wire_read(rpc.message, rpc.sendSize, false, requestTypes, 4, view) ||
        view.wireSize < sizeof(IOServiceStateNotificationDispatchSource_Create_Msg_With_Content) ||
        view.contentOffset != __builtin_offsetof(IOServiceStateNotificationDispatchSource_Create_Msg_With_Content, content) ||
        view.header.objectRefs != IOServiceStateNotificationDispatchSource_Create_Msg_ObjRefs ||
        view.header.msgid != IOServiceStateNotificationDispatchSource_Create_ID || (view.header.flags & kIORPCMessageOneway))
        return kIOReturnIPCError;
    const auto *message = reinterpret_cast<const IOServiceStateNotificationDispatchSource_Create_Msg_With_Content *>(rpc.message);
    IOServiceStateNotificationDispatchSource_Create_Msg_Content requestContent;
    __builtin_memcpy(&requestContent, message->content, sizeof(requestContent));
    auto *reply = reinterpret_cast<IOServiceStateNotificationDispatchSource_Create_Rpl_With_Content *>(rpc.reply);
    IOServiceStateNotificationDispatchSource_Create_Rpl_Content replyContent = {};
    kern_return_t ret;
    IOService * service;
    IODispatchQueue * queue;
    if (((OSObject *) MESSAGE_CONTENT(items)) != NULL && OSDynamicCast(OSArray, (OSObject *) MESSAGE_CONTENT(items)) == NULL) { return kIOReturnBadArgument; } 
    service = OSDynamicCast(IOService, (OSObject *) MESSAGE_CONTENT(service));
    if (!service && MESSAGE_CONTENT(service)) return (kIOReturnBadArgument);
    queue = OSDynamicCast(IODispatchQueue, (OSObject *) MESSAGE_CONTENT(queue));
    if (!queue && MESSAGE_CONTENT(queue)) return (kIOReturnBadArgument);

    IOServiceStateNotificationDispatchSource *resultObject = nullptr;
    ret = (*func)(        service,
        MESSAGE_CONTENT(items),
        queue,
        &resultObject);

    if (kIOReturnSuccess != ret) return (ret);

    replyContent.source = (OSObjectRef) resultObject;
    replyContent.__hdr.msgid = IOServiceStateNotificationDispatchSource_Create_ID;
    replyContent.__hdr.flags = kIORPCMessageOneway;
    reply->mach.msgh.msgh_id   = kIORPCVersion190615Reply;
    reply->mach.msgh.msgh_size = sizeof(*reply);
    reply->mach.msgh_body.msgh_descriptor_count = 1;
    replyContent.__hdr.objectRefs = IOServiceStateNotificationDispatchSource_Create_Rpl_ObjRefs;
    reply->source__descriptor = {};
    reply->source__descriptor.type = MACH_MSG_PORT_DESCRIPTOR;

    __builtin_memcpy(reply->content, &replyContent, sizeof(replyContent));
    return (ret);
}

kern_return_t
IOServiceStateNotificationDispatchSource::SetHandler_Invoke(const IORPC _rpc,
        OSMetaClassBase * target,
        SetHandler_Handler func)
{
    const IORPC &rpc = _rpc;
    const unsigned char requestTypes[] = {MACH_MSG_PORT_DESCRIPTOR, MACH_MSG_PORT_DESCRIPTOR};
    XnuWireView view = {};
    if (!target || !func || !rpc.message || (reinterpret_cast<uintptr_t>(rpc.message) % 4) ||
        !rpc.reply || (reinterpret_cast<uintptr_t>(rpc.reply) % 4) ||
        rpc.replySize < sizeof(IOServiceStateNotificationDispatchSource_SetHandler_Rpl_With_Content) ||
        !xnu_wire_read(rpc.message, rpc.sendSize, false, requestTypes, 2, view) ||
        view.wireSize < sizeof(IOServiceStateNotificationDispatchSource_SetHandler_Msg_With_Content) ||
        view.contentOffset != __builtin_offsetof(IOServiceStateNotificationDispatchSource_SetHandler_Msg_With_Content, content) ||
        view.header.objectRefs != IOServiceStateNotificationDispatchSource_SetHandler_Msg_ObjRefs ||
        view.header.msgid != IOServiceStateNotificationDispatchSource_SetHandler_ID || (view.header.flags & kIORPCMessageOneway))
        return kIOReturnIPCError;
    const auto *message = reinterpret_cast<const IOServiceStateNotificationDispatchSource_SetHandler_Msg_With_Content *>(rpc.message);
    IOServiceStateNotificationDispatchSource_SetHandler_Msg_Content requestContent;
    __builtin_memcpy(&requestContent, message->content, sizeof(requestContent));
    auto *reply = reinterpret_cast<IOServiceStateNotificationDispatchSource_SetHandler_Rpl_With_Content *>(rpc.reply);
    IOServiceStateNotificationDispatchSource_SetHandler_Rpl_Content replyContent = {};
    kern_return_t ret;
    OSAction * action;
    action = OSDynamicCast(OSAction, (OSObject *) MESSAGE_CONTENT(action));
    if (!action && MESSAGE_CONTENT(action)) return (kIOReturnBadArgument);

    ret = (*func)(target,
        action);

    if (kIOReturnSuccess != ret) return (ret);

    replyContent.__hdr.msgid = IOServiceStateNotificationDispatchSource_SetHandler_ID;
    replyContent.__hdr.flags = kIORPCMessageOneway;
    reply->mach.msgh.msgh_id   = kIORPCVersion190615Reply;
    reply->mach.msgh.msgh_size = sizeof(*reply);
    reply->mach.msgh_body.msgh_descriptor_count = 0;
    replyContent.__hdr.objectRefs = IOServiceStateNotificationDispatchSource_SetHandler_Rpl_ObjRefs;

    __builtin_memcpy(reply->content, &replyContent, sizeof(replyContent));
    return (ret);
}

kern_return_t
IOServiceStateNotificationDispatchSource::StateNotificationBegin_Invoke(const IORPC _rpc,
        OSMetaClassBase * target,
        StateNotificationBegin_Handler func)
{
    const IORPC &rpc = _rpc;
    const unsigned char requestTypes[] = {MACH_MSG_PORT_DESCRIPTOR};
    XnuWireView view = {};
    if (!target || !func || !rpc.message || (reinterpret_cast<uintptr_t>(rpc.message) % 4) ||
        !rpc.reply || (reinterpret_cast<uintptr_t>(rpc.reply) % 4) ||
        rpc.replySize < sizeof(IOServiceStateNotificationDispatchSource_StateNotificationBegin_Rpl_With_Content) ||
        !xnu_wire_read(rpc.message, rpc.sendSize, false, requestTypes, 1, view) ||
        view.wireSize < sizeof(IOServiceStateNotificationDispatchSource_StateNotificationBegin_Msg_With_Content) ||
        view.contentOffset != __builtin_offsetof(IOServiceStateNotificationDispatchSource_StateNotificationBegin_Msg_With_Content, content) ||
        view.header.objectRefs != IOServiceStateNotificationDispatchSource_StateNotificationBegin_Msg_ObjRefs ||
        view.header.msgid != IOServiceStateNotificationDispatchSource_StateNotificationBegin_ID || (view.header.flags & kIORPCMessageOneway))
        return kIOReturnIPCError;
    auto *reply = reinterpret_cast<IOServiceStateNotificationDispatchSource_StateNotificationBegin_Rpl_With_Content *>(rpc.reply);
    IOServiceStateNotificationDispatchSource_StateNotificationBegin_Rpl_Content replyContent = {};
    kern_return_t ret;
    ret = (*func)(target);

    if (kIOReturnSuccess != ret) return (ret);

    replyContent.__hdr.msgid = IOServiceStateNotificationDispatchSource_StateNotificationBegin_ID;
    replyContent.__hdr.flags = kIORPCMessageOneway;
    reply->mach.msgh.msgh_id   = kIORPCVersion190615Reply;
    reply->mach.msgh.msgh_size = sizeof(*reply);
    reply->mach.msgh_body.msgh_descriptor_count = 0;
    replyContent.__hdr.objectRefs = IOServiceStateNotificationDispatchSource_StateNotificationBegin_Rpl_ObjRefs;

    __builtin_memcpy(reply->content, &replyContent, sizeof(replyContent));
    return (ret);
}

kern_return_t
IOServiceStateNotificationDispatchSource::StateNotificationReady_Invoke(const IORPC _rpc,
        OSMetaClassBase * target,
        StateNotificationReady_Handler func)
{
    return IOServiceStateNotificationDispatchSource::StateNotificationReady_Invoke(_rpc, target, func, NULL);
}

kern_return_t
IOServiceStateNotificationDispatchSource::StateNotificationReady_Invoke(const IORPC _rpc,
        OSMetaClassBase * target,
        StateNotificationReady_Handler func,
        const OSMetaClass * targetActionClass)
{
    const IORPC &rpc = _rpc;
    const unsigned char requestTypes[] = {MACH_MSG_PORT_DESCRIPTOR, MACH_MSG_PORT_DESCRIPTOR};
    XnuWireView view = {};
    if (!target || !func || !rpc.message || (reinterpret_cast<uintptr_t>(rpc.message) % 4) ||
        !xnu_wire_read(rpc.message, rpc.sendSize, false, requestTypes, 2, view) ||
        view.wireSize < sizeof(IOServiceStateNotificationDispatchSource_StateNotificationReady_Msg_With_Content) ||
        view.contentOffset != __builtin_offsetof(IOServiceStateNotificationDispatchSource_StateNotificationReady_Msg_With_Content, content) ||
        view.header.objectRefs != IOServiceStateNotificationDispatchSource_StateNotificationReady_Msg_ObjRefs ||
        !(view.header.flags & kIORPCMessageOneway))
        return kIOReturnIPCError;
    const auto *message = reinterpret_cast<const IOServiceStateNotificationDispatchSource_StateNotificationReady_Msg_With_Content *>(rpc.message);
    IOServiceStateNotificationDispatchSource_StateNotificationReady_Msg_Content requestContent;
    __builtin_memcpy(&requestContent, message->content, sizeof(requestContent));
    OSAction * action;
    if (targetActionClass) {
        action = (OSAction *) OSMetaClassBase::safeMetaCast((OSObject *) MESSAGE_CONTENT(action), targetActionClass);
    } else {
        action = OSDynamicCast(OSAction, (OSObject *) MESSAGE_CONTENT(action));
    }
    if (!action && MESSAGE_CONTENT(action)) return (kIOReturnBadArgument);

    (*func)(target,
        action);


    return (kIOReturnSuccess);
}



