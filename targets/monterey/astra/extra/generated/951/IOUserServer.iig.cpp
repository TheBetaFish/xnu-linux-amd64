/* iig(DriverKit-440 portable Jan  9 2026 10:49:41) generated from IOUserServer.iig */

#undef	IIG_IMPLEMENTATION
#define	IIG_IMPLEMENTATION 	IOUserServer.iig

#if KERNEL
#include <libkern/c++/OSString.h>
#else
#include <DriverKit/DriverKit.h>
#endif /* KERNEL */
#include <DriverKit/IOReturn.h>
#include <DriverKit/IOUserServer.h>

/* @iig implementation */
#include <IOKit/IOUserServer.h>
/* @iig end */



#if KERNEL
#include "wire.h"
#endif

#if __has_builtin(__builtin_load_member_function_pointer)
#define SimpleMemberFunctionCast(cfnty, self, func) (cfnty)__builtin_load_member_function_pointer(self, func)
#else
#define SimpleMemberFunctionCast(cfnty, self, func) ({ union { typeof(func) memfun; cfnty cfun; } pair; pair.memfun = func; pair.cfun; })
#endif


struct IOUserServer_Create_Msg_Content
{
    IORPCMessage __hdr;
    OSObjectRef  __object;
    OSString * bundleID;
#if !defined(__LP64__)
    uint32_t __bundleIDPad;
#endif /* !defined(__LP64__) */
    const char *  name;
#if !defined(__LP64__)
    uint32_t __namePad;
#endif /* !defined(__LP64__) */
    char __name[64];
    uint64_t  tag;
    uint64_t  options;
};
#pragma pack(4)
struct IOUserServer_Create_Msg
{
    IORPCMessageMach           mach;
    mach_msg_port_descriptor_t __object__descriptor;
    mach_msg_ool_descriptor_t  bundleID__descriptor;
};
struct IOUserServer_Create_Msg_With_Content
{
    IORPCMessageMach           mach;
    mach_msg_port_descriptor_t __object__descriptor;
    mach_msg_ool_descriptor_t  bundleID__descriptor;
    unsigned char content[sizeof(IOUserServer_Create_Msg_Content)];
};
#pragma pack()
#define IOUserServer_Create_Msg_ObjRefs (2)

struct IOUserServer_Create_Rpl_Content
{
    IORPCMessage __hdr;
    OSObjectRef  server;
};
#pragma pack(4)
struct IOUserServer_Create_Rpl
{
    IORPCMessageMach           mach;
    mach_msg_port_descriptor_t server__descriptor;
};
struct IOUserServer_Create_Rpl_With_Content
{
    IORPCMessageMach           mach;
    mach_msg_port_descriptor_t server__descriptor;
    unsigned char content[sizeof(IOUserServer_Create_Rpl_Content)];
};
#pragma pack()
#define IOUserServer_Create_Rpl_ObjRefs (1)


typedef union
{
    const IORPC rpc;
    struct
    {
        const struct IOUserServer_Create_Msg_With_Content * message;
        struct IOUserServer_Create_Rpl_With_Content       * reply;
        uint32_t sendSize;
        uint32_t replySize;
    };
} IOUserServer_Create_Invocation;
struct IOUserServer_Exit_Msg_Content
{
    IORPCMessage __hdr;
    OSObjectRef  __object;
    const char *  reason;
#if !defined(__LP64__)
    uint32_t __reasonPad;
#endif /* !defined(__LP64__) */
    char __reason[1024];
};
#pragma pack(4)
struct IOUserServer_Exit_Msg
{
    IORPCMessageMach           mach;
    mach_msg_port_descriptor_t __object__descriptor;
};
struct IOUserServer_Exit_Msg_With_Content
{
    IORPCMessageMach           mach;
    mach_msg_port_descriptor_t __object__descriptor;
    unsigned char content[sizeof(IOUserServer_Exit_Msg_Content)];
};
#pragma pack()
#define IOUserServer_Exit_Msg_ObjRefs (1)

struct IOUserServer_Exit_Rpl_Content
{
    IORPCMessage __hdr;
};
#pragma pack(4)
struct IOUserServer_Exit_Rpl
{
    IORPCMessageMach           mach;
};
struct IOUserServer_Exit_Rpl_With_Content
{
    IORPCMessageMach           mach;
    unsigned char content[sizeof(IOUserServer_Exit_Rpl_Content)];
};
#pragma pack()
#define IOUserServer_Exit_Rpl_ObjRefs (0)


typedef union
{
    const IORPC rpc;
    struct
    {
        const struct IOUserServer_Exit_Msg_With_Content * message;
        struct IOUserServer_Exit_Rpl_With_Content       * reply;
        uint32_t sendSize;
        uint32_t replySize;
    };
} IOUserServer_Exit_Invocation;
struct IOUserServer_LoadModule_Msg_Content
{
    IORPCMessage __hdr;
    OSObjectRef  __object;
    const char *  path;
#if !defined(__LP64__)
    uint32_t __pathPad;
#endif /* !defined(__LP64__) */
    char __path[1024];
};
#pragma pack(4)
struct IOUserServer_LoadModule_Msg
{
    IORPCMessageMach           mach;
    mach_msg_port_descriptor_t __object__descriptor;
};
struct IOUserServer_LoadModule_Msg_With_Content
{
    IORPCMessageMach           mach;
    mach_msg_port_descriptor_t __object__descriptor;
    unsigned char content[sizeof(IOUserServer_LoadModule_Msg_Content)];
};
#pragma pack()
#define IOUserServer_LoadModule_Msg_ObjRefs (1)

struct IOUserServer_LoadModule_Rpl_Content
{
    IORPCMessage __hdr;
};
#pragma pack(4)
struct IOUserServer_LoadModule_Rpl
{
    IORPCMessageMach           mach;
};
struct IOUserServer_LoadModule_Rpl_With_Content
{
    IORPCMessageMach           mach;
    unsigned char content[sizeof(IOUserServer_LoadModule_Rpl_Content)];
};
#pragma pack()
#define IOUserServer_LoadModule_Rpl_ObjRefs (0)


typedef union
{
    const IORPC rpc;
    struct
    {
        const struct IOUserServer_LoadModule_Msg_With_Content * message;
        struct IOUserServer_LoadModule_Rpl_With_Content       * reply;
        uint32_t sendSize;
        uint32_t replySize;
    };
} IOUserServer_LoadModule_Invocation;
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
extern OSMetaClass * gIOMemoryDescriptorMetaClass;
extern OSMetaClass * gIOBufferMemoryDescriptorMetaClass;
extern OSMetaClass * gIOUserClientMetaClass;
extern OSMetaClass * gIOServiceStateNotificationDispatchSourceMetaClass;
#endif /* !KERNEL */

#if !KERNEL

#define IOUserServer_QueueNames  ""

#define IOUserServer_MethodNames  ""

#define IOUserServerMetaClass_MethodNames  ""

struct OSClassDescription_IOUserServer_t
{
    OSClassDescription base;
    uint64_t           methodOptions[2 * 0];
    uint64_t           metaMethodOptions[2 * 0];
    char               queueNames[sizeof(IOUserServer_QueueNames)];
    char               methodNames[sizeof(IOUserServer_MethodNames)];
    char               metaMethodNames[sizeof(IOUserServerMetaClass_MethodNames)];
};

const struct OSClassDescription_IOUserServer_t
OSClassDescription_IOUserServer =
{
    .base =
    {
        .descriptionSize         = sizeof(OSClassDescription_IOUserServer_t),
        .name                    = "IOUserServer",
        .superName               = "IOService",
        .methodOptionsSize       = 2 * sizeof(uint64_t) * 0,
        .methodOptionsOffset     = __builtin_offsetof(struct OSClassDescription_IOUserServer_t, methodOptions),
        .metaMethodOptionsSize   = 2 * sizeof(uint64_t) * 0,
        .metaMethodOptionsOffset = __builtin_offsetof(struct OSClassDescription_IOUserServer_t, metaMethodOptions),
        .queueNamesSize       = sizeof(IOUserServer_QueueNames),
        .queueNamesOffset     = __builtin_offsetof(struct OSClassDescription_IOUserServer_t, queueNames),
        .methodNamesSize         = sizeof(IOUserServer_MethodNames),
        .methodNamesOffset       = __builtin_offsetof(struct OSClassDescription_IOUserServer_t, methodNames),
        .metaMethodNamesSize     = sizeof(IOUserServerMetaClass_MethodNames),
        .metaMethodNamesOffset   = __builtin_offsetof(struct OSClassDescription_IOUserServer_t, metaMethodNames),
        .flags                   = 1*kOSClassCanRemote,
        .resv1                   = {0},
    },
    .methodOptions =
    {
    },
    .metaMethodOptions =
    {
    },
    .queueNames      = IOUserServer_QueueNames,
    .methodNames     = IOUserServer_MethodNames,
    .metaMethodNames = IOUserServerMetaClass_MethodNames,
};

OSMetaClass * gIOUserServerMetaClass;

static kern_return_t
IOUserServer_New(OSMetaClass * instance);

const OSClassLoadInformation
IOUserServer_Class = 
{
    .description       = &OSClassDescription_IOUserServer.base,
    .metaPointer       = &gIOUserServerMetaClass,
    .version           = 1,
    .instanceSize      = sizeof(IOUserServer),

    .resv2             = {0},

    .New               = &IOUserServer_New,
    .resv3             = {0},

};

extern const void * const
gIOUserServer_Declaration;
const void * const
gIOUserServer_Declaration
__attribute__((used,visibility("hidden"),section("__DATA_CONST,__osclassinfo,regular,no_dead_strip"),no_sanitize("address")))
    = &IOUserServer_Class;

static kern_return_t
IOUserServer_New(OSMetaClass * instance)
{
    if (!new(instance) IOUserServerMetaClass) return (kIOReturnNoMemory);
    return (kIOReturnSuccess);
}

kern_return_t
IOUserServerMetaClass::New(OSObject * instance)
{
    if (!new(instance) IOUserServer) return (kIOReturnNoMemory);
    return (kIOReturnSuccess);
}

#endif /* !KERNEL */

#if !KERNEL
#error Kernel-only experimental implementation
#endif
static_assert(sizeof(IOUserServer_Create_Msg_With_Content) == 196, "wire layout");
static_assert(alignof(IOUserServer_Create_Msg_With_Content) == 4, "wire layout");
static_assert(__builtin_offsetof(IOUserServer_Create_Msg_With_Content,content) == 68, "wire layout");
static_assert(sizeof(IOUserServer_Create_Rpl_With_Content) == 84, "wire layout");
static_assert(alignof(IOUserServer_Create_Rpl_With_Content) == 4, "wire layout");
static_assert(__builtin_offsetof(IOUserServer_Create_Rpl_With_Content,content) == 52, "wire layout");
static_assert(sizeof(IOUserServer_Exit_Msg_With_Content) == 1116, "wire layout");
static_assert(alignof(IOUserServer_Exit_Msg_With_Content) == 4, "wire layout");
static_assert(__builtin_offsetof(IOUserServer_Exit_Msg_With_Content,content) == 52, "wire layout");
static_assert(sizeof(IOUserServer_Exit_Rpl_With_Content) == 60, "wire layout");
static_assert(alignof(IOUserServer_Exit_Rpl_With_Content) == 4, "wire layout");
static_assert(__builtin_offsetof(IOUserServer_Exit_Rpl_With_Content,content) == 36, "wire layout");
static_assert(sizeof(IOUserServer_LoadModule_Msg_With_Content) == 1116, "wire layout");
static_assert(alignof(IOUserServer_LoadModule_Msg_With_Content) == 4, "wire layout");
static_assert(__builtin_offsetof(IOUserServer_LoadModule_Msg_With_Content,content) == 52, "wire layout");
static_assert(sizeof(IOUserServer_LoadModule_Rpl_With_Content) == 60, "wire layout");
static_assert(alignof(IOUserServer_LoadModule_Rpl_With_Content) == 4, "wire layout");
static_assert(__builtin_offsetof(IOUserServer_LoadModule_Rpl_With_Content,content) == 36, "wire layout");
#define MESSAGE_CONTENT(__field) (requestContent.__field)

kern_return_t
IOUserServer::Dispatch(const IORPC rpc)
{
    return _Dispatch(this, rpc);
}

kern_return_t
IOUserServer::_Dispatch(IOUserServer * self, const IORPC rpc)
{
    if (!self) return kIOReturnIPCError;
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
        case IOUserServer_Exit_ID:
        {
            ret = IOUserServer::Exit_Invoke(rpc, self, +[](OSMetaClassBase *target, const char *reason) -> kern_return_t { return static_cast<IOUserServer *>(target)->Exit_Impl(reason); });
            break;
        }
        case IOUserServer_LoadModule_ID:
        {
            ret = IOUserServer::LoadModule_Invoke(rpc, self, +[](OSMetaClassBase *target, const char *path) -> kern_return_t { return static_cast<IOUserServer *>(target)->LoadModule_Impl(path); });
            break;
        }
#if KERNEL
        case IOService_RegisterService_ID:
        {
            ret = IOService::RegisterService_Invoke(rpc, self, +[](OSMetaClassBase *target) -> kern_return_t { return static_cast<IOUserServer *>(target)->RegisterService_Impl(); });
            break;
        }
#endif /* !KERNEL */

        default:
            ret = IOService::_Dispatch(self, rpc);
            break;
    }

    return (ret);
}

#if KERNEL
kern_return_t
IOUserServer::MetaClass::Dispatch(const IORPC rpc)
{
#else /* KERNEL */
kern_return_t
IOUserServerMetaClass::Dispatch(const IORPC rpc)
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
        case IOUserServer_Create_ID:
            ret = IOUserServer::Create_Invoke(rpc, &IOUserServer::Create_Impl);
            break;
#endif /* !KERNEL */

        default:
            ret = OSMetaClassBase::Dispatch(rpc);
            break;
    }

    return (ret);
}

kern_return_t
IOUserServer::Create(
        const char * name,
        uint64_t tag,
        uint64_t options,
        OSString * bundleID,
        IOUserServer ** server)
{
    kern_return_t ret;
    union
    {
        IOUserServer_Create_Msg_With_Content msg;
        struct
        {
            IOUserServer_Create_Rpl_With_Content rpl;
            mach_msg_max_trailer_t trailer;
        } rpl;
    } buf;
    struct IOUserServer_Create_Msg_With_Content * msg = &buf.msg;
    struct IOUserServer_Create_Rpl_With_Content * rpl = &buf.rpl.rpl;

    IOUserServer_Create_Msg_Content requestContent = {};
    IOUserServer_Create_Rpl_Content replyContent = {};
    memset(msg, 0, sizeof(*msg));
    msg->mach.msgh.msgh_id   = kIORPCVersion190615;
    msg->mach.msgh.msgh_size = sizeof(*msg);
    requestContent.__hdr.flags = 0*kIORPCMessageOneway
                             | 0*kIORPCMessageSimpleReply
                             | 0*kIORPCMessageLocalHost
                             | 0*kIORPCMessageOnqueue;
    requestContent.__hdr.msgid = IOUserServer_Create_ID;
    requestContent.__object = (OSObjectRef) OSTypeID(IOUserServer);
    requestContent.__hdr.objectRefs = IOUserServer_Create_Msg_ObjRefs;
    msg->mach.msgh_body.msgh_descriptor_count = 2;

    msg->__object__descriptor.type = MACH_MSG_PORT_DESCRIPTOR;

    requestContent.name = NULL;

    if (!name) return kIOReturnBadArgument;
    strlcpy(&requestContent.__name[0], name, sizeof(requestContent.__name));

    requestContent.tag = tag;

    requestContent.options = options;

    msg->bundleID__descriptor.type = MACH_MSG_OOL_DESCRIPTOR;
    msg->bundleID__descriptor.copy = MACH_MSG_VIRTUAL_COPY;
    msg->bundleID__descriptor.address = (void *) __builtin_offsetof(IOUserServer_Create_Msg_Content, bundleID);
    requestContent.bundleID = bundleID;

    if (!server) return kIOReturnBadArgument;
    __builtin_memcpy(msg->content, &requestContent, sizeof(requestContent));
    IORPC rpc = { .message = &buf.msg.mach, .reply = &buf.rpl.rpl.mach, .sendSize = sizeof(buf.msg), .replySize = sizeof(buf.rpl) };
    ret = OSMTypeID(IOUserServer)->Invoke(rpc);

    if (kIOReturnSuccess == ret) {
        XnuWireView view = {};
        const unsigned char replyTypes[] = {MACH_MSG_PORT_DESCRIPTOR};
        if (!xnu_wire_read(rpl, sizeof(buf.rpl), true, replyTypes, 1, view) ||
            view.descriptorCount != 1 || view.wireSize != sizeof(*rpl) ||
            view.contentOffset != __builtin_offsetof(IOUserServer_Create_Rpl_With_Content, content))
            return kIOReturnIPCError;
        __builtin_memcpy(&replyContent, rpl->content, sizeof(replyContent));
    }
    if (kIOReturnSuccess == ret)
    do {
        {
            if (rpl->mach.msgh.msgh_size                  != sizeof(*rpl)) { ret = kIOReturnIPCError; break; };
            if (replyContent.__hdr.msgid                  != IOUserServer_Create_ID) { ret = kIOReturnIPCError; break; };
            if (rpl->mach.msgh_body.msgh_descriptor_count != 1) { ret = kIOReturnIPCError; break; };
            if (IOUserServer_Create_Rpl_ObjRefs   != replyContent.__hdr.objectRefs) { ret = kIOReturnIPCError; break; };
        }
    }
    while (false);
    if (kIOReturnSuccess == ret)
    {
        *server = OSDynamicCast(IOUserServer, (OSObject *) replyContent.server);
        if (replyContent.server && !*server) ret = kIOReturnBadArgument;
    }


    return (ret);
}

kern_return_t
IOUserServer::Exit(
        const char * reason,
        OSDispatchMethod supermethod)
{
    kern_return_t ret;
    union
    {
        IOUserServer_Exit_Msg_With_Content msg;
        struct
        {
            IOUserServer_Exit_Rpl_With_Content rpl;
            mach_msg_max_trailer_t trailer;
        } rpl;
    } buf;
    struct IOUserServer_Exit_Msg_With_Content * msg = &buf.msg;
    struct IOUserServer_Exit_Rpl_With_Content * rpl = &buf.rpl.rpl;

    IOUserServer_Exit_Msg_Content requestContent = {};
    IOUserServer_Exit_Rpl_Content replyContent = {};
    memset(msg, 0, sizeof(*msg));
    msg->mach.msgh.msgh_id   = kIORPCVersion190615;
    msg->mach.msgh.msgh_size = sizeof(*msg);
    requestContent.__hdr.flags = 0*kIORPCMessageOneway
                             | 1*kIORPCMessageSimpleReply
                             | 0*kIORPCMessageLocalHost
                             | 0*kIORPCMessageOnqueue;
    requestContent.__hdr.msgid = IOUserServer_Exit_ID;
    requestContent.__object = (OSObjectRef) this;
    requestContent.__hdr.objectRefs = IOUserServer_Exit_Msg_ObjRefs;
    msg->mach.msgh_body.msgh_descriptor_count = 1;

    msg->__object__descriptor.type = MACH_MSG_PORT_DESCRIPTOR;

    requestContent.reason = NULL;

    if (!reason) return kIOReturnBadArgument;
    strlcpy(&requestContent.__reason[0], reason, sizeof(requestContent.__reason));

    __builtin_memcpy(msg->content, &requestContent, sizeof(requestContent));
    IORPC rpc = { .message = &buf.msg.mach, .reply = &buf.rpl.rpl.mach, .sendSize = sizeof(buf.msg), .replySize = sizeof(buf.rpl) };
    if (supermethod) ret = supermethod((OSObject *)this, rpc);
    else             ret = ((OSObject *)this)->Invoke(rpc);

    if (kIOReturnSuccess == ret) {
        XnuWireView view = {};
        if (!xnu_wire_read(rpl, sizeof(buf.rpl), true, nullptr, 0, view) ||
            view.descriptorCount != 0 || view.wireSize != sizeof(*rpl) ||
            view.contentOffset != __builtin_offsetof(IOUserServer_Exit_Rpl_With_Content, content))
            return kIOReturnIPCError;
        __builtin_memcpy(&replyContent, rpl->content, sizeof(replyContent));
    }
    if (kIOReturnSuccess == ret)
    do {
        {
            if (rpl->mach.msgh.msgh_size                  != sizeof(*rpl)) { ret = kIOReturnIPCError; break; };
            if (replyContent.__hdr.msgid                  != IOUserServer_Exit_ID) { ret = kIOReturnIPCError; break; };
            if (rpl->mach.msgh_body.msgh_descriptor_count != 0) { ret = kIOReturnIPCError; break; };
            if (IOUserServer_Exit_Rpl_ObjRefs   != replyContent.__hdr.objectRefs) { ret = kIOReturnIPCError; break; };
        }
    }
    while (false);
    if (kIOReturnSuccess == ret)
    {
    }


    return (ret);
}

kern_return_t
IOUserServer::LoadModule(
        const char * path,
        OSDispatchMethod supermethod)
{
    kern_return_t ret;
    union
    {
        IOUserServer_LoadModule_Msg_With_Content msg;
        struct
        {
            IOUserServer_LoadModule_Rpl_With_Content rpl;
            mach_msg_max_trailer_t trailer;
        } rpl;
    } buf;
    struct IOUserServer_LoadModule_Msg_With_Content * msg = &buf.msg;
    struct IOUserServer_LoadModule_Rpl_With_Content * rpl = &buf.rpl.rpl;

    IOUserServer_LoadModule_Msg_Content requestContent = {};
    IOUserServer_LoadModule_Rpl_Content replyContent = {};
    memset(msg, 0, sizeof(*msg));
    msg->mach.msgh.msgh_id   = kIORPCVersion190615;
    msg->mach.msgh.msgh_size = sizeof(*msg);
    requestContent.__hdr.flags = 0*kIORPCMessageOneway
                             | 1*kIORPCMessageSimpleReply
                             | 0*kIORPCMessageLocalHost
                             | 0*kIORPCMessageOnqueue;
    requestContent.__hdr.msgid = IOUserServer_LoadModule_ID;
    requestContent.__object = (OSObjectRef) this;
    requestContent.__hdr.objectRefs = IOUserServer_LoadModule_Msg_ObjRefs;
    msg->mach.msgh_body.msgh_descriptor_count = 1;

    msg->__object__descriptor.type = MACH_MSG_PORT_DESCRIPTOR;

    requestContent.path = NULL;

    if (!path) return kIOReturnBadArgument;
    strlcpy(&requestContent.__path[0], path, sizeof(requestContent.__path));

    __builtin_memcpy(msg->content, &requestContent, sizeof(requestContent));
    IORPC rpc = { .message = &buf.msg.mach, .reply = &buf.rpl.rpl.mach, .sendSize = sizeof(buf.msg), .replySize = sizeof(buf.rpl) };
    if (supermethod) ret = supermethod((OSObject *)this, rpc);
    else             ret = ((OSObject *)this)->Invoke(rpc);

    if (kIOReturnSuccess == ret) {
        XnuWireView view = {};
        if (!xnu_wire_read(rpl, sizeof(buf.rpl), true, nullptr, 0, view) ||
            view.descriptorCount != 0 || view.wireSize != sizeof(*rpl) ||
            view.contentOffset != __builtin_offsetof(IOUserServer_LoadModule_Rpl_With_Content, content))
            return kIOReturnIPCError;
        __builtin_memcpy(&replyContent, rpl->content, sizeof(replyContent));
    }
    if (kIOReturnSuccess == ret)
    do {
        {
            if (rpl->mach.msgh.msgh_size                  != sizeof(*rpl)) { ret = kIOReturnIPCError; break; };
            if (replyContent.__hdr.msgid                  != IOUserServer_LoadModule_ID) { ret = kIOReturnIPCError; break; };
            if (rpl->mach.msgh_body.msgh_descriptor_count != 0) { ret = kIOReturnIPCError; break; };
            if (IOUserServer_LoadModule_Rpl_ObjRefs   != replyContent.__hdr.objectRefs) { ret = kIOReturnIPCError; break; };
        }
    }
    while (false);
    if (kIOReturnSuccess == ret)
    {
    }


    return (ret);
}

kern_return_t
IOUserServer::Create_Invoke(const IORPC _rpc,
        Create_Handler func)
{
    const IORPC &rpc = _rpc;
    const unsigned char requestTypes[] = {MACH_MSG_PORT_DESCRIPTOR, MACH_MSG_OOL_DESCRIPTOR};
    XnuWireView view = {};
    if (!func || !rpc.message || (reinterpret_cast<uintptr_t>(rpc.message) % 4) ||
        !rpc.reply || (reinterpret_cast<uintptr_t>(rpc.reply) % 4) ||
        rpc.replySize < sizeof(IOUserServer_Create_Rpl_With_Content) ||
        !xnu_wire_read(rpc.message, rpc.sendSize, false, requestTypes, 2, view) ||
        view.wireSize < sizeof(IOUserServer_Create_Msg_With_Content) ||
        view.contentOffset != __builtin_offsetof(IOUserServer_Create_Msg_With_Content, content) ||
        view.header.objectRefs != IOUserServer_Create_Msg_ObjRefs ||
        view.header.msgid != IOUserServer_Create_ID || (view.header.flags & kIORPCMessageOneway))
        return kIOReturnIPCError;
    const auto *message = reinterpret_cast<const IOUserServer_Create_Msg_With_Content *>(rpc.message);
    IOUserServer_Create_Msg_Content requestContent;
    __builtin_memcpy(&requestContent, message->content, sizeof(requestContent));
    auto *reply = reinterpret_cast<IOUserServer_Create_Rpl_With_Content *>(rpc.reply);
    IOUserServer_Create_Rpl_Content replyContent = {};
    kern_return_t ret;

    if (((OSObject *) MESSAGE_CONTENT(bundleID)) != NULL && OSDynamicCast(OSString, (OSObject *) MESSAGE_CONTENT(bundleID)) == NULL) { return kIOReturnBadArgument; } 
    if (strnlen(&MESSAGE_CONTENT(__name[0]), sizeof(MESSAGE_CONTENT(__name))) >= sizeof(MESSAGE_CONTENT(__name))) return kIOReturnBadArgument;

    IOUserServer *resultObject = nullptr;
    ret = (*func)(        &MESSAGE_CONTENT(__name[0]),
        MESSAGE_CONTENT(tag),
        MESSAGE_CONTENT(options),
        MESSAGE_CONTENT(bundleID),
        &resultObject);

    if (kIOReturnSuccess != ret) return (ret);

    replyContent.server = (OSObjectRef) resultObject;
    replyContent.__hdr.msgid = IOUserServer_Create_ID;
    replyContent.__hdr.flags = kIORPCMessageOneway;
    reply->mach.msgh.msgh_id   = kIORPCVersion190615Reply;
    reply->mach.msgh.msgh_size = sizeof(*reply);
    reply->mach.msgh_body.msgh_descriptor_count = 1;
    replyContent.__hdr.objectRefs = IOUserServer_Create_Rpl_ObjRefs;
    reply->server__descriptor = {};
    reply->server__descriptor.type = MACH_MSG_PORT_DESCRIPTOR;

    __builtin_memcpy(reply->content, &replyContent, sizeof(replyContent));
    return (ret);
}

kern_return_t
IOUserServer::Exit_Invoke(const IORPC _rpc,
        OSMetaClassBase * target,
        Exit_Handler func)
{
    const IORPC &rpc = _rpc;
    const unsigned char requestTypes[] = {MACH_MSG_PORT_DESCRIPTOR};
    XnuWireView view = {};
    if (!target || !func || !rpc.message || (reinterpret_cast<uintptr_t>(rpc.message) % 4) ||
        !rpc.reply || (reinterpret_cast<uintptr_t>(rpc.reply) % 4) ||
        rpc.replySize < sizeof(IOUserServer_Exit_Rpl_With_Content) ||
        !xnu_wire_read(rpc.message, rpc.sendSize, false, requestTypes, 1, view) ||
        view.wireSize < sizeof(IOUserServer_Exit_Msg_With_Content) ||
        view.contentOffset != __builtin_offsetof(IOUserServer_Exit_Msg_With_Content, content) ||
        view.header.objectRefs != IOUserServer_Exit_Msg_ObjRefs ||
        view.header.msgid != IOUserServer_Exit_ID || (view.header.flags & kIORPCMessageOneway))
        return kIOReturnIPCError;
    const auto *message = reinterpret_cast<const IOUserServer_Exit_Msg_With_Content *>(rpc.message);
    IOUserServer_Exit_Msg_Content requestContent;
    __builtin_memcpy(&requestContent, message->content, sizeof(requestContent));
    auto *reply = reinterpret_cast<IOUserServer_Exit_Rpl_With_Content *>(rpc.reply);
    IOUserServer_Exit_Rpl_Content replyContent = {};
    kern_return_t ret;

    if (strnlen(&MESSAGE_CONTENT(__reason[0]), sizeof(MESSAGE_CONTENT(__reason))) >= sizeof(MESSAGE_CONTENT(__reason))) return kIOReturnBadArgument;

    ret = (*func)(target,
        &MESSAGE_CONTENT(__reason[0]));

    if (kIOReturnSuccess != ret) return (ret);

    replyContent.__hdr.msgid = IOUserServer_Exit_ID;
    replyContent.__hdr.flags = kIORPCMessageOneway;
    reply->mach.msgh.msgh_id   = kIORPCVersion190615Reply;
    reply->mach.msgh.msgh_size = sizeof(*reply);
    reply->mach.msgh_body.msgh_descriptor_count = 0;
    replyContent.__hdr.objectRefs = IOUserServer_Exit_Rpl_ObjRefs;

    __builtin_memcpy(reply->content, &replyContent, sizeof(replyContent));
    return (ret);
}

kern_return_t
IOUserServer::LoadModule_Invoke(const IORPC _rpc,
        OSMetaClassBase * target,
        LoadModule_Handler func)
{
    const IORPC &rpc = _rpc;
    const unsigned char requestTypes[] = {MACH_MSG_PORT_DESCRIPTOR};
    XnuWireView view = {};
    if (!target || !func || !rpc.message || (reinterpret_cast<uintptr_t>(rpc.message) % 4) ||
        !rpc.reply || (reinterpret_cast<uintptr_t>(rpc.reply) % 4) ||
        rpc.replySize < sizeof(IOUserServer_LoadModule_Rpl_With_Content) ||
        !xnu_wire_read(rpc.message, rpc.sendSize, false, requestTypes, 1, view) ||
        view.wireSize < sizeof(IOUserServer_LoadModule_Msg_With_Content) ||
        view.contentOffset != __builtin_offsetof(IOUserServer_LoadModule_Msg_With_Content, content) ||
        view.header.objectRefs != IOUserServer_LoadModule_Msg_ObjRefs ||
        view.header.msgid != IOUserServer_LoadModule_ID || (view.header.flags & kIORPCMessageOneway))
        return kIOReturnIPCError;
    const auto *message = reinterpret_cast<const IOUserServer_LoadModule_Msg_With_Content *>(rpc.message);
    IOUserServer_LoadModule_Msg_Content requestContent;
    __builtin_memcpy(&requestContent, message->content, sizeof(requestContent));
    auto *reply = reinterpret_cast<IOUserServer_LoadModule_Rpl_With_Content *>(rpc.reply);
    IOUserServer_LoadModule_Rpl_Content replyContent = {};
    kern_return_t ret;

    if (strnlen(&MESSAGE_CONTENT(__path[0]), sizeof(MESSAGE_CONTENT(__path))) >= sizeof(MESSAGE_CONTENT(__path))) return kIOReturnBadArgument;

    ret = (*func)(target,
        &MESSAGE_CONTENT(__path[0]));

    if (kIOReturnSuccess != ret) return (ret);

    replyContent.__hdr.msgid = IOUserServer_LoadModule_ID;
    replyContent.__hdr.flags = kIORPCMessageOneway;
    reply->mach.msgh.msgh_id   = kIORPCVersion190615Reply;
    reply->mach.msgh.msgh_size = sizeof(*reply);
    reply->mach.msgh_body.msgh_descriptor_count = 0;
    replyContent.__hdr.objectRefs = IOUserServer_LoadModule_Rpl_ObjRefs;

    __builtin_memcpy(reply->content, &replyContent, sizeof(replyContent));
    return (ret);
}



