/* iig(DriverKit-440 portable Jan  9 2026 10:49:41) generated from OSObject.iig */

#undef	IIG_IMPLEMENTATION
#define	IIG_IMPLEMENTATION 	OSObject.iig

#if KERNEL
#include <libkern/c++/OSString.h>
#else
#include <DriverKit/DriverKit.h>
#endif /* KERNEL */
#include <DriverKit/IOReturn.h>
#include <DriverKit/OSObject.h>

/* @iig implementation */
#include <DriverKit/IODispatchQueue.h>
/* @iig end */



#if KERNEL
#include "wire.h"
#endif

#if __has_builtin(__builtin_load_member_function_pointer)
#define SimpleMemberFunctionCast(cfnty, self, func) (cfnty)__builtin_load_member_function_pointer(self, func)
#else
#define SimpleMemberFunctionCast(cfnty, self, func) ({ union { typeof(func) memfun; cfnty cfun; } pair; pair.memfun = func; pair.cfun; })
#endif


struct OSObject_SetDispatchQueue_Msg_Content
{
    IORPCMessage __hdr;
    OSObjectRef  __object;
    OSObjectRef  queue;
    const char *  name;
#if !defined(__LP64__)
    uint32_t __namePad;
#endif /* !defined(__LP64__) */
    char __name[256];
};
#pragma pack(4)
struct OSObject_SetDispatchQueue_Msg
{
    IORPCMessageMach           mach;
    mach_msg_port_descriptor_t __object__descriptor;
    mach_msg_port_descriptor_t queue__descriptor;
};
struct OSObject_SetDispatchQueue_Msg_With_Content
{
    IORPCMessageMach           mach;
    mach_msg_port_descriptor_t __object__descriptor;
    mach_msg_port_descriptor_t queue__descriptor;
    unsigned char content[sizeof(OSObject_SetDispatchQueue_Msg_Content)];
};
#pragma pack()
#define OSObject_SetDispatchQueue_Msg_ObjRefs (2)

struct OSObject_SetDispatchQueue_Rpl_Content
{
    IORPCMessage __hdr;
};
#pragma pack(4)
struct OSObject_SetDispatchQueue_Rpl
{
    IORPCMessageMach           mach;
};
struct OSObject_SetDispatchQueue_Rpl_With_Content
{
    IORPCMessageMach           mach;
    unsigned char content[sizeof(OSObject_SetDispatchQueue_Rpl_Content)];
};
#pragma pack()
#define OSObject_SetDispatchQueue_Rpl_ObjRefs (0)


typedef union
{
    const IORPC rpc;
    struct
    {
        const struct OSObject_SetDispatchQueue_Msg_With_Content * message;
        struct OSObject_SetDispatchQueue_Rpl_With_Content       * reply;
        uint32_t sendSize;
        uint32_t replySize;
    };
} OSObject_SetDispatchQueue_Invocation;
struct OSObject_CopyDispatchQueue_Msg_Content
{
    IORPCMessage __hdr;
    OSObjectRef  __object;
    const char *  name;
#if !defined(__LP64__)
    uint32_t __namePad;
#endif /* !defined(__LP64__) */
    char __name[256];
};
#pragma pack(4)
struct OSObject_CopyDispatchQueue_Msg
{
    IORPCMessageMach           mach;
    mach_msg_port_descriptor_t __object__descriptor;
};
struct OSObject_CopyDispatchQueue_Msg_With_Content
{
    IORPCMessageMach           mach;
    mach_msg_port_descriptor_t __object__descriptor;
    unsigned char content[sizeof(OSObject_CopyDispatchQueue_Msg_Content)];
};
#pragma pack()
#define OSObject_CopyDispatchQueue_Msg_ObjRefs (1)

struct OSObject_CopyDispatchQueue_Rpl_Content
{
    IORPCMessage __hdr;
    OSObjectRef  queue;
};
#pragma pack(4)
struct OSObject_CopyDispatchQueue_Rpl
{
    IORPCMessageMach           mach;
    mach_msg_port_descriptor_t queue__descriptor;
};
struct OSObject_CopyDispatchQueue_Rpl_With_Content
{
    IORPCMessageMach           mach;
    mach_msg_port_descriptor_t queue__descriptor;
    unsigned char content[sizeof(OSObject_CopyDispatchQueue_Rpl_Content)];
};
#pragma pack()
#define OSObject_CopyDispatchQueue_Rpl_ObjRefs (1)


typedef union
{
    const IORPC rpc;
    struct
    {
        const struct OSObject_CopyDispatchQueue_Msg_With_Content * message;
        struct OSObject_CopyDispatchQueue_Rpl_With_Content       * reply;
        uint32_t sendSize;
        uint32_t replySize;
    };
} OSObject_CopyDispatchQueue_Invocation;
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

#define OSObject_QueueNames  ""

#define OSObject_MethodNames  ""

#define OSObjectMetaClass_MethodNames  ""

struct OSClassDescription_OSObject_t
{
    OSClassDescription base;
    uint64_t           methodOptions[2 * 0];
    uint64_t           metaMethodOptions[2 * 0];
    char               queueNames[sizeof(OSObject_QueueNames)];
    char               methodNames[sizeof(OSObject_MethodNames)];
    char               metaMethodNames[sizeof(OSObjectMetaClass_MethodNames)];
};

const struct OSClassDescription_OSObject_t
OSClassDescription_OSObject =
{
    .base =
    {
        .descriptionSize         = sizeof(OSClassDescription_OSObject_t),
        .name                    = "OSObject",
        .superName               = "OSMetaClassBase",
        .methodOptionsSize       = 2 * sizeof(uint64_t) * 0,
        .methodOptionsOffset     = __builtin_offsetof(struct OSClassDescription_OSObject_t, methodOptions),
        .metaMethodOptionsSize   = 2 * sizeof(uint64_t) * 0,
        .metaMethodOptionsOffset = __builtin_offsetof(struct OSClassDescription_OSObject_t, metaMethodOptions),
        .queueNamesSize       = sizeof(OSObject_QueueNames),
        .queueNamesOffset     = __builtin_offsetof(struct OSClassDescription_OSObject_t, queueNames),
        .methodNamesSize         = sizeof(OSObject_MethodNames),
        .methodNamesOffset       = __builtin_offsetof(struct OSClassDescription_OSObject_t, methodNames),
        .metaMethodNamesSize     = sizeof(OSObjectMetaClass_MethodNames),
        .metaMethodNamesOffset   = __builtin_offsetof(struct OSClassDescription_OSObject_t, metaMethodNames),
        .flags                   = 0*kOSClassCanRemote,
        .resv1                   = {0},
    },
    .methodOptions =
    {
    },
    .metaMethodOptions =
    {
    },
    .queueNames      = OSObject_QueueNames,
    .methodNames     = OSObject_MethodNames,
    .metaMethodNames = OSObjectMetaClass_MethodNames,
};

OSMetaClass * gOSObjectMetaClass;

static kern_return_t
OSObject_New(OSMetaClass * instance);

const OSClassLoadInformation
OSObject_Class = 
{
    .description       = &OSClassDescription_OSObject.base,
    .metaPointer       = &gOSObjectMetaClass,
    .version           = 1,
    .instanceSize      = sizeof(OSObject),

    .resv2             = {0},

    .New               = &OSObject_New,
    .resv3             = {0},

};

extern const void * const
gOSObject_Declaration;
const void * const
gOSObject_Declaration
__attribute__((used,visibility("hidden"),section("__DATA_CONST,__osclassinfo,regular,no_dead_strip"),no_sanitize("address")))
    = &OSObject_Class;

static kern_return_t
OSObject_New(OSMetaClass * instance)
{
    if (!new(instance) OSObjectMetaClass) return (kIOReturnNoMemory);
    return (kIOReturnSuccess);
}

kern_return_t
OSObjectMetaClass::New(OSObject * instance)
{
    if (!new(instance) OSObject) return (kIOReturnNoMemory);
    return (kIOReturnSuccess);
}

#endif /* !KERNEL */

#if !KERNEL
#error Kernel-only experimental implementation
#endif
static_assert(sizeof(OSObject_SetDispatchQueue_Msg_With_Content) == 372, "wire layout");
static_assert(alignof(OSObject_SetDispatchQueue_Msg_With_Content) == 4, "wire layout");
static_assert(__builtin_offsetof(OSObject_SetDispatchQueue_Msg_With_Content,content) == 68, "wire layout");
static_assert(sizeof(OSObject_SetDispatchQueue_Rpl_With_Content) == 60, "wire layout");
static_assert(alignof(OSObject_SetDispatchQueue_Rpl_With_Content) == 4, "wire layout");
static_assert(__builtin_offsetof(OSObject_SetDispatchQueue_Rpl_With_Content,content) == 36, "wire layout");
static_assert(sizeof(OSObject_CopyDispatchQueue_Msg_With_Content) == 348, "wire layout");
static_assert(alignof(OSObject_CopyDispatchQueue_Msg_With_Content) == 4, "wire layout");
static_assert(__builtin_offsetof(OSObject_CopyDispatchQueue_Msg_With_Content,content) == 52, "wire layout");
static_assert(sizeof(OSObject_CopyDispatchQueue_Rpl_With_Content) == 84, "wire layout");
static_assert(alignof(OSObject_CopyDispatchQueue_Rpl_With_Content) == 4, "wire layout");
static_assert(__builtin_offsetof(OSObject_CopyDispatchQueue_Rpl_With_Content,content) == 52, "wire layout");
#define MESSAGE_CONTENT(__field) (requestContent.__field)

kern_return_t
OSObject::Dispatch(const IORPC rpc)
{
    return _Dispatch(this, rpc);
}

kern_return_t
OSObject::_Dispatch(OSObject * self, const IORPC rpc)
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

        default:
            ret = self->OSMetaClassBase::Dispatch(rpc);
            break;
    }

    return (ret);
}

#if KERNEL
kern_return_t
OSObject::MetaClass::Dispatch(const IORPC rpc)
{
#else /* KERNEL */
kern_return_t
OSObjectMetaClass::Dispatch(const IORPC rpc)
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
OSObject::SetDispatchQueue(
        const char * name,
        IODispatchQueue * queue,
        OSDispatchMethod supermethod)
{
    kern_return_t ret;
    union
    {
        OSObject_SetDispatchQueue_Msg_With_Content msg;
        struct
        {
            OSObject_SetDispatchQueue_Rpl_With_Content rpl;
            mach_msg_max_trailer_t trailer;
        } rpl;
    } buf;
    struct OSObject_SetDispatchQueue_Msg_With_Content * msg = &buf.msg;
    struct OSObject_SetDispatchQueue_Rpl_With_Content * rpl = &buf.rpl.rpl;

    OSObject_SetDispatchQueue_Msg_Content requestContent = {};
    OSObject_SetDispatchQueue_Rpl_Content replyContent = {};
    memset(msg, 0, sizeof(*msg));
    msg->mach.msgh.msgh_id   = kIORPCVersion190615;
    msg->mach.msgh.msgh_size = sizeof(*msg);
    requestContent.__hdr.flags = 0*kIORPCMessageOneway
                             | 1*kIORPCMessageSimpleReply
                             | 0*kIORPCMessageLocalHost
                             | 0*kIORPCMessageOnqueue;
    requestContent.__hdr.msgid = OSObject_SetDispatchQueue_ID;
    requestContent.__object = (OSObjectRef) this;
    requestContent.__hdr.objectRefs = OSObject_SetDispatchQueue_Msg_ObjRefs;
    msg->mach.msgh_body.msgh_descriptor_count = 2;

    msg->__object__descriptor.type = MACH_MSG_PORT_DESCRIPTOR;

    requestContent.name = NULL;

    if (!name) return kIOReturnBadArgument;
    strlcpy(&requestContent.__name[0], name, sizeof(requestContent.__name));

    msg->queue__descriptor.type = MACH_MSG_PORT_DESCRIPTOR;
    requestContent.queue = (OSObjectRef) queue;

    if (!queue) return kIOReturnBadArgument;
    __builtin_memcpy(msg->content, &requestContent, sizeof(requestContent));
    IORPC rpc = { .message = &buf.msg.mach, .reply = &buf.rpl.rpl.mach, .sendSize = sizeof(buf.msg), .replySize = sizeof(buf.rpl) };
    if (supermethod) ret = supermethod((OSObject *)this, rpc);
    else             ret = ((OSObject *)this)->Invoke(rpc);

    if (kIOReturnSuccess == ret) {
        XnuWireView view = {};
        if (!xnu_wire_read(rpl, sizeof(buf.rpl), true, nullptr, 0, view) ||
            view.descriptorCount != 0 || view.wireSize != sizeof(*rpl) ||
            view.contentOffset != __builtin_offsetof(OSObject_SetDispatchQueue_Rpl_With_Content, content))
            return kIOReturnIPCError;
        __builtin_memcpy(&replyContent, rpl->content, sizeof(replyContent));
    }
    if (kIOReturnSuccess == ret)
    do {
        {
            if (rpl->mach.msgh.msgh_size                  != sizeof(*rpl)) { ret = kIOReturnIPCError; break; };
            if (replyContent.__hdr.msgid                  != OSObject_SetDispatchQueue_ID) { ret = kIOReturnIPCError; break; };
            if (rpl->mach.msgh_body.msgh_descriptor_count != 0) { ret = kIOReturnIPCError; break; };
            if (OSObject_SetDispatchQueue_Rpl_ObjRefs   != replyContent.__hdr.objectRefs) { ret = kIOReturnIPCError; break; };
        }
    }
    while (false);
    if (kIOReturnSuccess == ret)
    {
    }


    return (ret);
}

kern_return_t
OSObject::CopyDispatchQueue(
        const char * name,
        IODispatchQueue ** queue,
        OSDispatchMethod supermethod)
{
    kern_return_t ret;
    union
    {
        OSObject_CopyDispatchQueue_Msg_With_Content msg;
        struct
        {
            OSObject_CopyDispatchQueue_Rpl_With_Content rpl;
            mach_msg_max_trailer_t trailer;
        } rpl;
    } buf;
    struct OSObject_CopyDispatchQueue_Msg_With_Content * msg = &buf.msg;
    struct OSObject_CopyDispatchQueue_Rpl_With_Content * rpl = &buf.rpl.rpl;

    OSObject_CopyDispatchQueue_Msg_Content requestContent = {};
    OSObject_CopyDispatchQueue_Rpl_Content replyContent = {};
    memset(msg, 0, sizeof(*msg));
    msg->mach.msgh.msgh_id   = kIORPCVersion190615;
    msg->mach.msgh.msgh_size = sizeof(*msg);
    requestContent.__hdr.flags = 0*kIORPCMessageOneway
                             | 0*kIORPCMessageSimpleReply
                             | 0*kIORPCMessageLocalHost
                             | 0*kIORPCMessageOnqueue;
    requestContent.__hdr.msgid = OSObject_CopyDispatchQueue_ID;
    requestContent.__object = (OSObjectRef) this;
    requestContent.__hdr.objectRefs = OSObject_CopyDispatchQueue_Msg_ObjRefs;
    msg->mach.msgh_body.msgh_descriptor_count = 1;

    msg->__object__descriptor.type = MACH_MSG_PORT_DESCRIPTOR;

    requestContent.name = NULL;

    if (!name) return kIOReturnBadArgument;
    strlcpy(&requestContent.__name[0], name, sizeof(requestContent.__name));

    if (!queue) return kIOReturnBadArgument;
    __builtin_memcpy(msg->content, &requestContent, sizeof(requestContent));
    IORPC rpc = { .message = &buf.msg.mach, .reply = &buf.rpl.rpl.mach, .sendSize = sizeof(buf.msg), .replySize = sizeof(buf.rpl) };
    if (supermethod) ret = supermethod((OSObject *)this, rpc);
    else             ret = ((OSObject *)this)->Invoke(rpc);

    if (kIOReturnSuccess == ret) {
        XnuWireView view = {};
        const unsigned char replyTypes[] = {MACH_MSG_PORT_DESCRIPTOR};
        if (!xnu_wire_read(rpl, sizeof(buf.rpl), true, replyTypes, 1, view) ||
            view.descriptorCount != 1 || view.wireSize != sizeof(*rpl) ||
            view.contentOffset != __builtin_offsetof(OSObject_CopyDispatchQueue_Rpl_With_Content, content))
            return kIOReturnIPCError;
        __builtin_memcpy(&replyContent, rpl->content, sizeof(replyContent));
    }
    if (kIOReturnSuccess == ret)
    do {
        {
            if (rpl->mach.msgh.msgh_size                  != sizeof(*rpl)) { ret = kIOReturnIPCError; break; };
            if (replyContent.__hdr.msgid                  != OSObject_CopyDispatchQueue_ID) { ret = kIOReturnIPCError; break; };
            if (rpl->mach.msgh_body.msgh_descriptor_count != 1) { ret = kIOReturnIPCError; break; };
            if (OSObject_CopyDispatchQueue_Rpl_ObjRefs   != replyContent.__hdr.objectRefs) { ret = kIOReturnIPCError; break; };
        }
    }
    while (false);
    if (kIOReturnSuccess == ret)
    {
        *queue = OSDynamicCast(IODispatchQueue, (OSObject *) replyContent.queue);
        if (replyContent.queue && !*queue) ret = kIOReturnBadArgument;
    }


    return (ret);
}

kern_return_t
OSObject::SetDispatchQueue_Invoke(const IORPC _rpc,
        OSMetaClassBase * target,
        SetDispatchQueue_Handler func)
{
    const IORPC &rpc = _rpc;
    const unsigned char requestTypes[] = {MACH_MSG_PORT_DESCRIPTOR, MACH_MSG_PORT_DESCRIPTOR};
    XnuWireView view = {};
    if (!target || !func || !rpc.message || (reinterpret_cast<uintptr_t>(rpc.message) % 4) ||
        !rpc.reply || (reinterpret_cast<uintptr_t>(rpc.reply) % 4) ||
        rpc.replySize < sizeof(OSObject_SetDispatchQueue_Rpl_With_Content) ||
        !xnu_wire_read(rpc.message, rpc.sendSize, false, requestTypes, 2, view) ||
        view.wireSize < sizeof(OSObject_SetDispatchQueue_Msg_With_Content) ||
        view.contentOffset != __builtin_offsetof(OSObject_SetDispatchQueue_Msg_With_Content, content) ||
        view.header.objectRefs != OSObject_SetDispatchQueue_Msg_ObjRefs ||
        view.header.msgid != OSObject_SetDispatchQueue_ID || (view.header.flags & kIORPCMessageOneway))
        return kIOReturnIPCError;
    const auto *message = reinterpret_cast<const OSObject_SetDispatchQueue_Msg_With_Content *>(rpc.message);
    OSObject_SetDispatchQueue_Msg_Content requestContent;
    __builtin_memcpy(&requestContent, message->content, sizeof(requestContent));
    auto *reply = reinterpret_cast<OSObject_SetDispatchQueue_Rpl_With_Content *>(rpc.reply);
    OSObject_SetDispatchQueue_Rpl_Content replyContent = {};
    kern_return_t ret;
    IODispatchQueue * queue;
    queue = OSDynamicCast(IODispatchQueue, (OSObject *) MESSAGE_CONTENT(queue));
    if (!queue) return (kIOReturnBadArgument);
    if (strnlen(&MESSAGE_CONTENT(__name[0]), sizeof(MESSAGE_CONTENT(__name))) >= sizeof(MESSAGE_CONTENT(__name))) return kIOReturnBadArgument;

    ret = (*func)(target,
        &MESSAGE_CONTENT(__name[0]),
        queue);

    if (kIOReturnSuccess != ret) return (ret);

    replyContent.__hdr.msgid = OSObject_SetDispatchQueue_ID;
    replyContent.__hdr.flags = kIORPCMessageOneway;
    reply->mach.msgh.msgh_id   = kIORPCVersion190615Reply;
    reply->mach.msgh.msgh_size = sizeof(*reply);
    reply->mach.msgh_body.msgh_descriptor_count = 0;
    replyContent.__hdr.objectRefs = OSObject_SetDispatchQueue_Rpl_ObjRefs;

    __builtin_memcpy(reply->content, &replyContent, sizeof(replyContent));
    return (ret);
}

kern_return_t
OSObject::CopyDispatchQueue_Invoke(const IORPC _rpc,
        OSMetaClassBase * target,
        CopyDispatchQueue_Handler func)
{
    const IORPC &rpc = _rpc;
    const unsigned char requestTypes[] = {MACH_MSG_PORT_DESCRIPTOR};
    XnuWireView view = {};
    if (!target || !func || !rpc.message || (reinterpret_cast<uintptr_t>(rpc.message) % 4) ||
        !rpc.reply || (reinterpret_cast<uintptr_t>(rpc.reply) % 4) ||
        rpc.replySize < sizeof(OSObject_CopyDispatchQueue_Rpl_With_Content) ||
        !xnu_wire_read(rpc.message, rpc.sendSize, false, requestTypes, 1, view) ||
        view.wireSize < sizeof(OSObject_CopyDispatchQueue_Msg_With_Content) ||
        view.contentOffset != __builtin_offsetof(OSObject_CopyDispatchQueue_Msg_With_Content, content) ||
        view.header.objectRefs != OSObject_CopyDispatchQueue_Msg_ObjRefs ||
        view.header.msgid != OSObject_CopyDispatchQueue_ID || (view.header.flags & kIORPCMessageOneway))
        return kIOReturnIPCError;
    const auto *message = reinterpret_cast<const OSObject_CopyDispatchQueue_Msg_With_Content *>(rpc.message);
    OSObject_CopyDispatchQueue_Msg_Content requestContent;
    __builtin_memcpy(&requestContent, message->content, sizeof(requestContent));
    auto *reply = reinterpret_cast<OSObject_CopyDispatchQueue_Rpl_With_Content *>(rpc.reply);
    OSObject_CopyDispatchQueue_Rpl_Content replyContent = {};
    kern_return_t ret;

    if (strnlen(&MESSAGE_CONTENT(__name[0]), sizeof(MESSAGE_CONTENT(__name))) >= sizeof(MESSAGE_CONTENT(__name))) return kIOReturnBadArgument;

    IODispatchQueue *resultObject = nullptr;
    ret = (*func)(target,
        &MESSAGE_CONTENT(__name[0]),
        &resultObject);

    if (kIOReturnSuccess != ret) return (ret);

    replyContent.queue = (OSObjectRef) resultObject;
    replyContent.__hdr.msgid = OSObject_CopyDispatchQueue_ID;
    replyContent.__hdr.flags = kIORPCMessageOneway;
    reply->mach.msgh.msgh_id   = kIORPCVersion190615Reply;
    reply->mach.msgh.msgh_size = sizeof(*reply);
    reply->mach.msgh_body.msgh_descriptor_count = 1;
    replyContent.__hdr.objectRefs = OSObject_CopyDispatchQueue_Rpl_ObjRefs;
    reply->queue__descriptor = {};
    reply->queue__descriptor.type = MACH_MSG_PORT_DESCRIPTOR;

    __builtin_memcpy(reply->content, &replyContent, sizeof(replyContent));
    return (ret);
}



