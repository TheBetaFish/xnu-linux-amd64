/* iig(DriverKit-440 portable Jan  9 2026 10:49:41) generated from OSAction.iig */

#undef	IIG_IMPLEMENTATION
#define	IIG_IMPLEMENTATION 	OSAction.iig

#if KERNEL
#include <libkern/c++/OSString.h>
#else
#include <DriverKit/DriverKit.h>
#endif /* KERNEL */
#include <DriverKit/IOReturn.h>
#include <DriverKit/OSAction.h>



#if KERNEL
#include "wire.h"
#endif

#if __has_builtin(__builtin_load_member_function_pointer)
#define SimpleMemberFunctionCast(cfnty, self, func) (cfnty)__builtin_load_member_function_pointer(self, func)
#else
#define SimpleMemberFunctionCast(cfnty, self, func) ({ union { typeof(func) memfun; cfnty cfun; } pair; pair.memfun = func; pair.cfun; })
#endif


struct OSAction_Create_Msg_Content
{
    IORPCMessage __hdr;
    OSObjectRef  __object;
    OSObjectRef  target;
    uint64_t  targetmsgid;
    uint64_t  msgid;
    size_t  referenceSize;
};
#pragma pack(4)
struct OSAction_Create_Msg
{
    IORPCMessageMach           mach;
    mach_msg_port_descriptor_t __object__descriptor;
    mach_msg_port_descriptor_t target__descriptor;
};
struct OSAction_Create_Msg_With_Content
{
    IORPCMessageMach           mach;
    mach_msg_port_descriptor_t __object__descriptor;
    mach_msg_port_descriptor_t target__descriptor;
    unsigned char content[sizeof(OSAction_Create_Msg_Content)];
};
#pragma pack()
#define OSAction_Create_Msg_ObjRefs (2)

struct OSAction_Create_Rpl_Content
{
    IORPCMessage __hdr;
    OSObjectRef  action;
};
#pragma pack(4)
struct OSAction_Create_Rpl
{
    IORPCMessageMach           mach;
    mach_msg_port_descriptor_t action__descriptor;
};
struct OSAction_Create_Rpl_With_Content
{
    IORPCMessageMach           mach;
    mach_msg_port_descriptor_t action__descriptor;
    unsigned char content[sizeof(OSAction_Create_Rpl_Content)];
};
#pragma pack()
#define OSAction_Create_Rpl_ObjRefs (1)


typedef union
{
    const IORPC rpc;
    struct
    {
        const struct OSAction_Create_Msg_With_Content * message;
        struct OSAction_Create_Rpl_With_Content       * reply;
        uint32_t sendSize;
        uint32_t replySize;
    };
} OSAction_Create_Invocation;
struct OSAction_CreateWithTypeName_Msg_Content
{
    IORPCMessage __hdr;
    OSObjectRef  __object;
    OSObjectRef  target;
    OSString * typeName;
#if !defined(__LP64__)
    uint32_t __typeNamePad;
#endif /* !defined(__LP64__) */
    uint64_t  targetmsgid;
    uint64_t  msgid;
    size_t  referenceSize;
};
#pragma pack(4)
struct OSAction_CreateWithTypeName_Msg
{
    IORPCMessageMach           mach;
    mach_msg_port_descriptor_t __object__descriptor;
    mach_msg_port_descriptor_t target__descriptor;
    mach_msg_ool_descriptor_t  typeName__descriptor;
};
struct OSAction_CreateWithTypeName_Msg_With_Content
{
    IORPCMessageMach           mach;
    mach_msg_port_descriptor_t __object__descriptor;
    mach_msg_port_descriptor_t target__descriptor;
    mach_msg_ool_descriptor_t  typeName__descriptor;
    unsigned char content[sizeof(OSAction_CreateWithTypeName_Msg_Content)];
};
#pragma pack()
#define OSAction_CreateWithTypeName_Msg_ObjRefs (3)

struct OSAction_CreateWithTypeName_Rpl_Content
{
    IORPCMessage __hdr;
    OSObjectRef  action;
};
#pragma pack(4)
struct OSAction_CreateWithTypeName_Rpl
{
    IORPCMessageMach           mach;
    mach_msg_port_descriptor_t action__descriptor;
};
struct OSAction_CreateWithTypeName_Rpl_With_Content
{
    IORPCMessageMach           mach;
    mach_msg_port_descriptor_t action__descriptor;
    unsigned char content[sizeof(OSAction_CreateWithTypeName_Rpl_Content)];
};
#pragma pack()
#define OSAction_CreateWithTypeName_Rpl_ObjRefs (1)


typedef union
{
    const IORPC rpc;
    struct
    {
        const struct OSAction_CreateWithTypeName_Msg_With_Content * message;
        struct OSAction_CreateWithTypeName_Rpl_With_Content       * reply;
        uint32_t sendSize;
        uint32_t replySize;
    };
} OSAction_CreateWithTypeName_Invocation;
struct OSAction_Aborted_Msg_Content
{
    IORPCMessage __hdr;
    OSObjectRef  __object;
};
#pragma pack(4)
struct OSAction_Aborted_Msg
{
    IORPCMessageMach           mach;
    mach_msg_port_descriptor_t __object__descriptor;
};
struct OSAction_Aborted_Msg_With_Content
{
    IORPCMessageMach           mach;
    mach_msg_port_descriptor_t __object__descriptor;
    unsigned char content[sizeof(OSAction_Aborted_Msg_Content)];
};
#pragma pack()
#define OSAction_Aborted_Msg_ObjRefs (1)

struct OSAction_Aborted_Rpl_Content
{
    IORPCMessage __hdr;
};
#pragma pack(4)
struct OSAction_Aborted_Rpl
{
    IORPCMessageMach           mach;
};
struct OSAction_Aborted_Rpl_With_Content
{
    IORPCMessageMach           mach;
    unsigned char content[sizeof(OSAction_Aborted_Rpl_Content)];
};
#pragma pack()
#define OSAction_Aborted_Rpl_ObjRefs (0)


typedef union
{
    const IORPC rpc;
    struct
    {
        const struct OSAction_Aborted_Msg_With_Content * message;
        struct OSAction_Aborted_Rpl_With_Content       * reply;
        uint32_t sendSize;
        uint32_t replySize;
    };
} OSAction_Aborted_Invocation;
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
#endif /* !KERNEL */

#if KERNEL
OSDefineMetaClassAndStructors(OSAction, OSObject);
#endif /* KERNEL */

#if !KERNEL

#define OSAction_QueueNames  ""

#define OSAction_MethodNames  ""

#define OSActionMetaClass_MethodNames  ""

struct OSClassDescription_OSAction_t
{
    OSClassDescription base;
    uint64_t           methodOptions[2 * 0];
    uint64_t           metaMethodOptions[2 * 0];
    char               queueNames[sizeof(OSAction_QueueNames)];
    char               methodNames[sizeof(OSAction_MethodNames)];
    char               metaMethodNames[sizeof(OSActionMetaClass_MethodNames)];
};

const struct OSClassDescription_OSAction_t
OSClassDescription_OSAction =
{
    .base =
    {
        .descriptionSize         = sizeof(OSClassDescription_OSAction_t),
        .name                    = "OSAction",
        .superName               = "OSObject",
        .methodOptionsSize       = 2 * sizeof(uint64_t) * 0,
        .methodOptionsOffset     = __builtin_offsetof(struct OSClassDescription_OSAction_t, methodOptions),
        .metaMethodOptionsSize   = 2 * sizeof(uint64_t) * 0,
        .metaMethodOptionsOffset = __builtin_offsetof(struct OSClassDescription_OSAction_t, metaMethodOptions),
        .queueNamesSize       = sizeof(OSAction_QueueNames),
        .queueNamesOffset     = __builtin_offsetof(struct OSClassDescription_OSAction_t, queueNames),
        .methodNamesSize         = sizeof(OSAction_MethodNames),
        .methodNamesOffset       = __builtin_offsetof(struct OSClassDescription_OSAction_t, methodNames),
        .metaMethodNamesSize     = sizeof(OSActionMetaClass_MethodNames),
        .metaMethodNamesOffset   = __builtin_offsetof(struct OSClassDescription_OSAction_t, metaMethodNames),
        .flags                   = 1*kOSClassCanRemote,
        .resv1                   = {0},
    },
    .methodOptions =
    {
    },
    .metaMethodOptions =
    {
    },
    .queueNames      = OSAction_QueueNames,
    .methodNames     = OSAction_MethodNames,
    .metaMethodNames = OSActionMetaClass_MethodNames,
};

OSMetaClass * gOSActionMetaClass;

static kern_return_t
OSAction_New(OSMetaClass * instance);

const OSClassLoadInformation
OSAction_Class = 
{
    .description       = &OSClassDescription_OSAction.base,
    .metaPointer       = &gOSActionMetaClass,
    .version           = 1,
    .instanceSize      = sizeof(OSAction),

    .resv2             = {0},

    .New               = &OSAction_New,
    .resv3             = {0},

};

extern const void * const
gOSAction_Declaration;
const void * const
gOSAction_Declaration
__attribute__((used,visibility("hidden"),section("__DATA_CONST,__osclassinfo,regular,no_dead_strip"),no_sanitize("address")))
    = &OSAction_Class;

static kern_return_t
OSAction_New(OSMetaClass * instance)
{
    if (!new(instance) OSActionMetaClass) return (kIOReturnNoMemory);
    return (kIOReturnSuccess);
}

kern_return_t
OSActionMetaClass::New(OSObject * instance)
{
    if (!new(instance) OSAction) return (kIOReturnNoMemory);
    return (kIOReturnSuccess);
}

#endif /* !KERNEL */

#if !KERNEL
#error Kernel-only experimental implementation
#endif
static_assert(sizeof(OSAction_Create_Msg_With_Content) == 132, "wire layout");
static_assert(alignof(OSAction_Create_Msg_With_Content) == 4, "wire layout");
static_assert(__builtin_offsetof(OSAction_Create_Msg_With_Content,content) == 68, "wire layout");
static_assert(sizeof(OSAction_Create_Rpl_With_Content) == 84, "wire layout");
static_assert(alignof(OSAction_Create_Rpl_With_Content) == 4, "wire layout");
static_assert(__builtin_offsetof(OSAction_Create_Rpl_With_Content,content) == 52, "wire layout");
static_assert(sizeof(OSAction_CreateWithTypeName_Msg_With_Content) == 156, "wire layout");
static_assert(alignof(OSAction_CreateWithTypeName_Msg_With_Content) == 4, "wire layout");
static_assert(__builtin_offsetof(OSAction_CreateWithTypeName_Msg_With_Content,content) == 84, "wire layout");
static_assert(sizeof(OSAction_CreateWithTypeName_Rpl_With_Content) == 84, "wire layout");
static_assert(alignof(OSAction_CreateWithTypeName_Rpl_With_Content) == 4, "wire layout");
static_assert(__builtin_offsetof(OSAction_CreateWithTypeName_Rpl_With_Content,content) == 52, "wire layout");
static_assert(sizeof(OSAction_Aborted_Msg_With_Content) == 84, "wire layout");
static_assert(alignof(OSAction_Aborted_Msg_With_Content) == 4, "wire layout");
static_assert(__builtin_offsetof(OSAction_Aborted_Msg_With_Content,content) == 52, "wire layout");
static_assert(sizeof(OSAction_Aborted_Rpl_With_Content) == 60, "wire layout");
static_assert(alignof(OSAction_Aborted_Rpl_With_Content) == 4, "wire layout");
static_assert(__builtin_offsetof(OSAction_Aborted_Rpl_With_Content,content) == 36, "wire layout");
#define MESSAGE_CONTENT(__field) (requestContent.__field)

kern_return_t
OSAction::Dispatch(const IORPC rpc)
{
    return _Dispatch(this, rpc);
}

kern_return_t
OSAction::_Dispatch(OSAction * self, const IORPC rpc)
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
        case OSAction_Aborted_ID:
        {
            ret = OSAction::Aborted_Invoke(rpc, self, +[](OSMetaClassBase *target) -> void { return static_cast<OSAction *>(target)->Aborted_Impl(); });
            break;
        }

        default:
            ret = OSObject::_Dispatch(self, rpc);
            break;
    }

    return (ret);
}

#if KERNEL
kern_return_t
OSAction::MetaClass::Dispatch(const IORPC rpc)
{
#else /* KERNEL */
kern_return_t
OSActionMetaClass::Dispatch(const IORPC rpc)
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
        case OSAction_Create_ID:
            ret = OSAction::Create_Invoke(rpc, &OSAction::Create_Impl);
            break;
#endif /* !KERNEL */
#if KERNEL
        case OSAction_CreateWithTypeName_ID:
            ret = OSAction::CreateWithTypeName_Invoke(rpc, &OSAction::CreateWithTypeName_Impl);
            break;
#endif /* !KERNEL */

        default:
            ret = OSMetaClassBase::Dispatch(rpc);
            break;
    }

    return (ret);
}

kern_return_t
OSAction::Create_Call(
        OSObject * target,
        uint64_t targetmsgid,
        uint64_t msgid,
        size_t referenceSize,
        OSAction ** action)
{
    kern_return_t ret;
    union
    {
        OSAction_Create_Msg_With_Content msg;
        struct
        {
            OSAction_Create_Rpl_With_Content rpl;
            mach_msg_max_trailer_t trailer;
        } rpl;
    } buf;
    struct OSAction_Create_Msg_With_Content * msg = &buf.msg;
    struct OSAction_Create_Rpl_With_Content * rpl = &buf.rpl.rpl;

    OSAction_Create_Msg_Content requestContent = {};
    OSAction_Create_Rpl_Content replyContent = {};
    memset(msg, 0, sizeof(*msg));
    msg->mach.msgh.msgh_id   = kIORPCVersion190615;
    msg->mach.msgh.msgh_size = sizeof(*msg);
    requestContent.__hdr.flags = 0*kIORPCMessageOneway
                             | 0*kIORPCMessageSimpleReply
                             | 0*kIORPCMessageLocalHost
                             | 0*kIORPCMessageOnqueue;
    requestContent.__hdr.msgid = OSAction_Create_ID;
    requestContent.__object = (OSObjectRef) OSTypeID(OSAction);
    requestContent.__hdr.objectRefs = OSAction_Create_Msg_ObjRefs;
    msg->mach.msgh_body.msgh_descriptor_count = 2;

    msg->__object__descriptor.type = MACH_MSG_PORT_DESCRIPTOR;

    msg->target__descriptor.type = MACH_MSG_PORT_DESCRIPTOR;
    requestContent.target = (OSObjectRef) target;

    requestContent.targetmsgid = targetmsgid;

    requestContent.msgid = msgid;

    requestContent.referenceSize = referenceSize;

    __builtin_memcpy(msg->content, &requestContent, sizeof(requestContent));
    IORPC rpc = { .message = &buf.msg.mach, .reply = &buf.rpl.rpl.mach, .sendSize = sizeof(buf.msg), .replySize = sizeof(buf.rpl) };
    ret = OSMTypeID(OSAction)->Invoke(rpc);

    if (kIOReturnSuccess == ret) {
        XnuWireView view = {};
        const unsigned char replyTypes[] = {MACH_MSG_PORT_DESCRIPTOR};
        if (!xnu_wire_read(rpl, sizeof(buf.rpl), true, replyTypes, 1, view) ||
            view.descriptorCount != 1 || view.wireSize != sizeof(*rpl) ||
            view.contentOffset != __builtin_offsetof(OSAction_Create_Rpl_With_Content, content))
            return kIOReturnIPCError;
        __builtin_memcpy(&replyContent, rpl->content, sizeof(replyContent));
    }
    if (kIOReturnSuccess == ret)
    do {
        {
            if (rpl->mach.msgh.msgh_size                  != sizeof(*rpl)) { ret = kIOReturnIPCError; break; };
            if (replyContent.__hdr.msgid                  != OSAction_Create_ID) { ret = kIOReturnIPCError; break; };
            if (rpl->mach.msgh_body.msgh_descriptor_count != 1) { ret = kIOReturnIPCError; break; };
            if (OSAction_Create_Rpl_ObjRefs   != replyContent.__hdr.objectRefs) { ret = kIOReturnIPCError; break; };
        }
    }
    while (false);
    if (kIOReturnSuccess == ret)
    {
        *action = OSDynamicCast(OSAction, (OSObject *) replyContent.action);
        if (replyContent.action && !*action) ret = kIOReturnBadArgument;
    }


    return (ret);
}

kern_return_t
OSAction::CreateWithTypeName_Call(
        OSObject * target,
        uint64_t targetmsgid,
        uint64_t msgid,
        size_t referenceSize,
        OSString * typeName,
        OSAction ** action)
{
    kern_return_t ret;
    union
    {
        OSAction_CreateWithTypeName_Msg_With_Content msg;
        struct
        {
            OSAction_CreateWithTypeName_Rpl_With_Content rpl;
            mach_msg_max_trailer_t trailer;
        } rpl;
    } buf;
    struct OSAction_CreateWithTypeName_Msg_With_Content * msg = &buf.msg;
    struct OSAction_CreateWithTypeName_Rpl_With_Content * rpl = &buf.rpl.rpl;

    OSAction_CreateWithTypeName_Msg_Content requestContent = {};
    OSAction_CreateWithTypeName_Rpl_Content replyContent = {};
    memset(msg, 0, sizeof(*msg));
    msg->mach.msgh.msgh_id   = kIORPCVersion190615;
    msg->mach.msgh.msgh_size = sizeof(*msg);
    requestContent.__hdr.flags = 0*kIORPCMessageOneway
                             | 0*kIORPCMessageSimpleReply
                             | 0*kIORPCMessageLocalHost
                             | 0*kIORPCMessageOnqueue;
    requestContent.__hdr.msgid = OSAction_CreateWithTypeName_ID;
    requestContent.__object = (OSObjectRef) OSTypeID(OSAction);
    requestContent.__hdr.objectRefs = OSAction_CreateWithTypeName_Msg_ObjRefs;
    msg->mach.msgh_body.msgh_descriptor_count = 3;

    msg->__object__descriptor.type = MACH_MSG_PORT_DESCRIPTOR;

    msg->target__descriptor.type = MACH_MSG_PORT_DESCRIPTOR;
    requestContent.target = (OSObjectRef) target;

    requestContent.targetmsgid = targetmsgid;

    requestContent.msgid = msgid;

    requestContent.referenceSize = referenceSize;

    msg->typeName__descriptor.type = MACH_MSG_OOL_DESCRIPTOR;
    msg->typeName__descriptor.copy = MACH_MSG_VIRTUAL_COPY;
    msg->typeName__descriptor.address = (void *) __builtin_offsetof(OSAction_CreateWithTypeName_Msg_Content, typeName);
    requestContent.typeName = typeName;

    __builtin_memcpy(msg->content, &requestContent, sizeof(requestContent));
    IORPC rpc = { .message = &buf.msg.mach, .reply = &buf.rpl.rpl.mach, .sendSize = sizeof(buf.msg), .replySize = sizeof(buf.rpl) };
    ret = OSMTypeID(OSAction)->Invoke(rpc);

    if (kIOReturnSuccess == ret) {
        XnuWireView view = {};
        const unsigned char replyTypes[] = {MACH_MSG_PORT_DESCRIPTOR};
        if (!xnu_wire_read(rpl, sizeof(buf.rpl), true, replyTypes, 1, view) ||
            view.descriptorCount != 1 || view.wireSize != sizeof(*rpl) ||
            view.contentOffset != __builtin_offsetof(OSAction_CreateWithTypeName_Rpl_With_Content, content))
            return kIOReturnIPCError;
        __builtin_memcpy(&replyContent, rpl->content, sizeof(replyContent));
    }
    if (kIOReturnSuccess == ret)
    do {
        {
            if (rpl->mach.msgh.msgh_size                  != sizeof(*rpl)) { ret = kIOReturnIPCError; break; };
            if (replyContent.__hdr.msgid                  != OSAction_CreateWithTypeName_ID) { ret = kIOReturnIPCError; break; };
            if (rpl->mach.msgh_body.msgh_descriptor_count != 1) { ret = kIOReturnIPCError; break; };
            if (OSAction_CreateWithTypeName_Rpl_ObjRefs   != replyContent.__hdr.objectRefs) { ret = kIOReturnIPCError; break; };
        }
    }
    while (false);
    if (kIOReturnSuccess == ret)
    {
        *action = OSDynamicCast(OSAction, (OSObject *) replyContent.action);
        if (replyContent.action && !*action) ret = kIOReturnBadArgument;
    }


    return (ret);
}

void
OSAction::Aborted(        OSDispatchMethod supermethod)
{
    kern_return_t ret;
    union
    {
        OSAction_Aborted_Msg_With_Content msg;
    } buf;
    struct OSAction_Aborted_Msg_With_Content * msg = &buf.msg;

    OSAction_Aborted_Msg_Content requestContent = {};
    memset(msg, 0, sizeof(*msg));
    msg->mach.msgh.msgh_id   = kIORPCVersion190615;
    msg->mach.msgh.msgh_size = sizeof(*msg);
    requestContent.__hdr.flags = 1*kIORPCMessageOneway
                             | 1*kIORPCMessageSimpleReply
                             | 0*kIORPCMessageLocalHost
                             | 0*kIORPCMessageOnqueue;
    requestContent.__hdr.msgid = OSAction_Aborted_ID;
    requestContent.__object = (OSObjectRef) this;
    requestContent.__hdr.objectRefs = OSAction_Aborted_Msg_ObjRefs;
    msg->mach.msgh_body.msgh_descriptor_count = 1;

    msg->__object__descriptor.type = MACH_MSG_PORT_DESCRIPTOR;

    __builtin_memcpy(msg->content, &requestContent, sizeof(requestContent));
    IORPC rpc = { .message = &buf.msg.mach, .reply = NULL, .sendSize = sizeof(*msg), .replySize = 0 };
    if (supermethod) ret = supermethod((OSObject *)this, rpc);
    else             ret = ((OSObject *)this)->Invoke(rpc);

}

kern_return_t
OSAction::Create_Invoke(const IORPC _rpc,
        Create_Handler func)
{
    const IORPC &rpc = _rpc;
    const unsigned char requestTypes[] = {MACH_MSG_PORT_DESCRIPTOR, MACH_MSG_PORT_DESCRIPTOR};
    XnuWireView view = {};
    if (!func || !rpc.message || (reinterpret_cast<uintptr_t>(rpc.message) % 4) ||
        !rpc.reply || (reinterpret_cast<uintptr_t>(rpc.reply) % 4) ||
        rpc.replySize < sizeof(OSAction_Create_Rpl_With_Content) ||
        !xnu_wire_read(rpc.message, rpc.sendSize, false, requestTypes, 2, view) ||
        view.wireSize < sizeof(OSAction_Create_Msg_With_Content) ||
        view.contentOffset != __builtin_offsetof(OSAction_Create_Msg_With_Content, content) ||
        view.header.objectRefs != OSAction_Create_Msg_ObjRefs ||
        view.header.msgid != OSAction_Create_ID || (view.header.flags & kIORPCMessageOneway))
        return kIOReturnIPCError;
    const auto *message = reinterpret_cast<const OSAction_Create_Msg_With_Content *>(rpc.message);
    OSAction_Create_Msg_Content requestContent;
    __builtin_memcpy(&requestContent, message->content, sizeof(requestContent));
    auto *reply = reinterpret_cast<OSAction_Create_Rpl_With_Content *>(rpc.reply);
    OSAction_Create_Rpl_Content replyContent = {};
    kern_return_t ret;
    OSObject * target;
    target = OSDynamicCast(OSObject, (OSObject *) MESSAGE_CONTENT(target));
    if (!target && MESSAGE_CONTENT(target)) return (kIOReturnBadArgument);

    OSAction *resultObject = nullptr;
    ret = (*func)(        target,
        MESSAGE_CONTENT(targetmsgid),
        MESSAGE_CONTENT(msgid),
        MESSAGE_CONTENT(referenceSize),
        &resultObject);

    if (kIOReturnSuccess != ret) return (ret);

    replyContent.action = (OSObjectRef) resultObject;
    replyContent.__hdr.msgid = OSAction_Create_ID;
    replyContent.__hdr.flags = kIORPCMessageOneway;
    reply->mach.msgh.msgh_id   = kIORPCVersion190615Reply;
    reply->mach.msgh.msgh_size = sizeof(*reply);
    reply->mach.msgh_body.msgh_descriptor_count = 1;
    replyContent.__hdr.objectRefs = OSAction_Create_Rpl_ObjRefs;
    reply->action__descriptor = {};
    reply->action__descriptor.type = MACH_MSG_PORT_DESCRIPTOR;

    __builtin_memcpy(reply->content, &replyContent, sizeof(replyContent));
    return (ret);
}

kern_return_t
OSAction::CreateWithTypeName_Invoke(const IORPC _rpc,
        CreateWithTypeName_Handler func)
{
    const IORPC &rpc = _rpc;
    const unsigned char requestTypes[] = {MACH_MSG_PORT_DESCRIPTOR, MACH_MSG_PORT_DESCRIPTOR, MACH_MSG_OOL_DESCRIPTOR};
    XnuWireView view = {};
    if (!func || !rpc.message || (reinterpret_cast<uintptr_t>(rpc.message) % 4) ||
        !rpc.reply || (reinterpret_cast<uintptr_t>(rpc.reply) % 4) ||
        rpc.replySize < sizeof(OSAction_CreateWithTypeName_Rpl_With_Content) ||
        !xnu_wire_read(rpc.message, rpc.sendSize, false, requestTypes, 3, view) ||
        view.wireSize < sizeof(OSAction_CreateWithTypeName_Msg_With_Content) ||
        view.contentOffset != __builtin_offsetof(OSAction_CreateWithTypeName_Msg_With_Content, content) ||
        view.header.objectRefs != OSAction_CreateWithTypeName_Msg_ObjRefs ||
        view.header.msgid != OSAction_CreateWithTypeName_ID || (view.header.flags & kIORPCMessageOneway))
        return kIOReturnIPCError;
    const auto *message = reinterpret_cast<const OSAction_CreateWithTypeName_Msg_With_Content *>(rpc.message);
    OSAction_CreateWithTypeName_Msg_Content requestContent;
    __builtin_memcpy(&requestContent, message->content, sizeof(requestContent));
    auto *reply = reinterpret_cast<OSAction_CreateWithTypeName_Rpl_With_Content *>(rpc.reply);
    OSAction_CreateWithTypeName_Rpl_Content replyContent = {};
    kern_return_t ret;
    OSObject * target;
    if (((OSObject *) MESSAGE_CONTENT(typeName)) != NULL && OSDynamicCast(OSString, (OSObject *) MESSAGE_CONTENT(typeName)) == NULL) { return kIOReturnBadArgument; } 
    target = OSDynamicCast(OSObject, (OSObject *) MESSAGE_CONTENT(target));
    if (!target && MESSAGE_CONTENT(target)) return (kIOReturnBadArgument);

    OSAction *resultObject = nullptr;
    ret = (*func)(        target,
        MESSAGE_CONTENT(targetmsgid),
        MESSAGE_CONTENT(msgid),
        MESSAGE_CONTENT(referenceSize),
        MESSAGE_CONTENT(typeName),
        &resultObject);

    if (kIOReturnSuccess != ret) return (ret);

    replyContent.action = (OSObjectRef) resultObject;
    replyContent.__hdr.msgid = OSAction_CreateWithTypeName_ID;
    replyContent.__hdr.flags = kIORPCMessageOneway;
    reply->mach.msgh.msgh_id   = kIORPCVersion190615Reply;
    reply->mach.msgh.msgh_size = sizeof(*reply);
    reply->mach.msgh_body.msgh_descriptor_count = 1;
    replyContent.__hdr.objectRefs = OSAction_CreateWithTypeName_Rpl_ObjRefs;
    reply->action__descriptor = {};
    reply->action__descriptor.type = MACH_MSG_PORT_DESCRIPTOR;

    __builtin_memcpy(reply->content, &replyContent, sizeof(replyContent));
    return (ret);
}

kern_return_t
OSAction::Aborted_Invoke(const IORPC _rpc,
        OSMetaClassBase * target,
        Aborted_Handler func)
{
    const IORPC &rpc = _rpc;
    const unsigned char requestTypes[] = {MACH_MSG_PORT_DESCRIPTOR};
    XnuWireView view = {};
    if (!target || !func || !rpc.message || (reinterpret_cast<uintptr_t>(rpc.message) % 4) ||
        !xnu_wire_read(rpc.message, rpc.sendSize, false, requestTypes, 1, view) ||
        view.wireSize < sizeof(OSAction_Aborted_Msg_With_Content) ||
        view.contentOffset != __builtin_offsetof(OSAction_Aborted_Msg_With_Content, content) ||
        view.header.objectRefs != OSAction_Aborted_Msg_ObjRefs ||
        view.header.msgid != OSAction_Aborted_ID || !(view.header.flags & kIORPCMessageOneway))
        return kIOReturnIPCError;
    (*func)(target);


    return (kIOReturnSuccess);
}



