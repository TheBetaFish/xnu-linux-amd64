/* iig(DriverKit-440 portable Jan  9 2026 10:49:41) generated from IODispatchSource.iig */

#undef	IIG_IMPLEMENTATION
#define	IIG_IMPLEMENTATION 	IODispatchSource.iig

#if KERNEL
#include <libkern/c++/OSString.h>
#else
#include <DriverKit/DriverKit.h>
#endif /* KERNEL */
#include <DriverKit/IOReturn.h>
#include <DriverKit/IODispatchSource.h>


#include "reply-reuse.h"
#if __has_builtin(__builtin_load_member_function_pointer)
#define SimpleMemberFunctionCast(cfnty, self, func) (cfnty)__builtin_load_member_function_pointer(self, func)
#else
#define SimpleMemberFunctionCast(cfnty, self, func) ({ union { typeof(func) memfun; cfnty cfun; } pair; pair.memfun = func; pair.cfun; })
#endif


struct IODispatchSource_Cancel_Msg_Content
{
    IORPCMessage __hdr;
    OSObjectRef  __object;
    IODispatchSourceCancelHandler  handler;
};
#pragma pack(4)
struct IODispatchSource_Cancel_Msg
{
    IORPCMessageMach           mach;
    mach_msg_port_descriptor_t __object__descriptor;
};
struct IODispatchSource_Cancel_Msg_With_Content
{
    IORPCMessageMach           mach;
    mach_msg_port_descriptor_t __object__descriptor;
    unsigned char content[sizeof(IODispatchSource_Cancel_Msg_Content)];
};
#pragma pack()
#define IODispatchSource_Cancel_Msg_ObjRefs (1)

struct IODispatchSource_Cancel_Rpl_Content
{
    IORPCMessage __hdr;
};
#pragma pack(4)
struct IODispatchSource_Cancel_Rpl
{
    IORPCMessageMach           mach;
};
struct IODispatchSource_Cancel_Rpl_With_Content
{
    IORPCMessageMach           mach;
    unsigned char content[sizeof(IODispatchSource_Cancel_Rpl_Content)];
};
#pragma pack()
#define IODispatchSource_Cancel_Rpl_ObjRefs (0)


typedef union
{
    const IORPC rpc;
    struct
    {
        const struct IODispatchSource_Cancel_Msg_With_Content * message;
        struct IODispatchSource_Cancel_Rpl_With_Content       * reply;
        uint32_t sendSize;
        uint32_t replySize;
    };
} IODispatchSource_Cancel_Invocation;
struct IODispatchSource_SetEnableWithCompletion_Msg_Content
{
    IORPCMessage __hdr;
    OSObjectRef  __object;
    bool  enable;
    IODispatchSourceCancelHandler  handler;
};
#pragma pack(4)
struct IODispatchSource_SetEnableWithCompletion_Msg
{
    IORPCMessageMach           mach;
    mach_msg_port_descriptor_t __object__descriptor;
};
struct IODispatchSource_SetEnableWithCompletion_Msg_With_Content
{
    IORPCMessageMach           mach;
    mach_msg_port_descriptor_t __object__descriptor;
    unsigned char content[sizeof(IODispatchSource_SetEnableWithCompletion_Msg_Content)];
};
#pragma pack()
#define IODispatchSource_SetEnableWithCompletion_Msg_ObjRefs (1)

struct IODispatchSource_SetEnableWithCompletion_Rpl_Content
{
    IORPCMessage __hdr;
};
#pragma pack(4)
struct IODispatchSource_SetEnableWithCompletion_Rpl
{
    IORPCMessageMach           mach;
};
struct IODispatchSource_SetEnableWithCompletion_Rpl_With_Content
{
    IORPCMessageMach           mach;
    unsigned char content[sizeof(IODispatchSource_SetEnableWithCompletion_Rpl_Content)];
};
#pragma pack()
#define IODispatchSource_SetEnableWithCompletion_Rpl_ObjRefs (0)


typedef union
{
    const IORPC rpc;
    struct
    {
        const struct IODispatchSource_SetEnableWithCompletion_Msg_With_Content * message;
        struct IODispatchSource_SetEnableWithCompletion_Rpl_With_Content       * reply;
        uint32_t sendSize;
        uint32_t replySize;
    };
} IODispatchSource_SetEnableWithCompletion_Invocation;
struct IODispatchSource_CheckForWork_Msg_Content
{
    IORPCMessage __hdr;
    OSObjectRef  __object;
    bool  synchronous;
};
#pragma pack(4)
struct IODispatchSource_CheckForWork_Msg
{
    IORPCMessageMach           mach;
    mach_msg_port_descriptor_t __object__descriptor;
};
struct IODispatchSource_CheckForWork_Msg_With_Content
{
    IORPCMessageMach           mach;
    mach_msg_port_descriptor_t __object__descriptor;
    unsigned char content[sizeof(IODispatchSource_CheckForWork_Msg_Content)];
};
#pragma pack()
#define IODispatchSource_CheckForWork_Msg_ObjRefs (1)

struct IODispatchSource_CheckForWork_Rpl_Content
{
    IORPCMessage __hdr;
    uint64_t __replyBuffer[8];
};
#pragma pack(4)
struct IODispatchSource_CheckForWork_Rpl
{
    IORPCMessageMach           mach;
};
struct IODispatchSource_CheckForWork_Rpl_With_Content
{
    IORPCMessageMach           mach;
    unsigned char content[sizeof(IODispatchSource_CheckForWork_Rpl_Content)];
};
#pragma pack()
#define IODispatchSource_CheckForWork_Rpl_ObjRefs (0)


typedef union
{
    const IORPC rpc;
    struct
    {
        const struct IODispatchSource_CheckForWork_Msg_With_Content * message;
        struct IODispatchSource_CheckForWork_Rpl_With_Content       * reply;
        uint32_t sendSize;
        uint32_t replySize;
    };
} IODispatchSource_CheckForWork_Invocation;
struct IODispatchSource_SetEnable_Msg_Content
{
    IORPCMessage __hdr;
    OSObjectRef  __object;
    bool  enable;
};
#pragma pack(4)
struct IODispatchSource_SetEnable_Msg
{
    IORPCMessageMach           mach;
    mach_msg_port_descriptor_t __object__descriptor;
};
struct IODispatchSource_SetEnable_Msg_With_Content
{
    IORPCMessageMach           mach;
    mach_msg_port_descriptor_t __object__descriptor;
    unsigned char content[sizeof(IODispatchSource_SetEnable_Msg_Content)];
};
#pragma pack()
#define IODispatchSource_SetEnable_Msg_ObjRefs (1)

struct IODispatchSource_SetEnable_Rpl_Content
{
    IORPCMessage __hdr;
};
#pragma pack(4)
struct IODispatchSource_SetEnable_Rpl
{
    IORPCMessageMach           mach;
};
struct IODispatchSource_SetEnable_Rpl_With_Content
{
    IORPCMessageMach           mach;
    unsigned char content[sizeof(IODispatchSource_SetEnable_Rpl_Content)];
};
#pragma pack()
#define IODispatchSource_SetEnable_Rpl_ObjRefs (0)


typedef union
{
    const IORPC rpc;
    struct
    {
        const struct IODispatchSource_SetEnable_Msg_With_Content * message;
        struct IODispatchSource_SetEnable_Rpl_With_Content       * reply;
        uint32_t sendSize;
        uint32_t replySize;
    };
} IODispatchSource_SetEnable_Invocation;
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

#if KERNEL
OSDefineMetaClassAndStructors(IODispatchSource, OSObject);
#endif /* KERNEL */

#if !KERNEL

#define IODispatchSource_QueueNames  ""

#define IODispatchSource_MethodNames  ""

#define IODispatchSourceMetaClass_MethodNames  ""

struct OSClassDescription_IODispatchSource_t
{
    OSClassDescription base;
    uint64_t           methodOptions[2 * 0];
    uint64_t           metaMethodOptions[2 * 0];
    char               queueNames[sizeof(IODispatchSource_QueueNames)];
    char               methodNames[sizeof(IODispatchSource_MethodNames)];
    char               metaMethodNames[sizeof(IODispatchSourceMetaClass_MethodNames)];
};

const struct OSClassDescription_IODispatchSource_t
OSClassDescription_IODispatchSource =
{
    .base =
    {
        .descriptionSize         = sizeof(OSClassDescription_IODispatchSource_t),
        .name                    = "IODispatchSource",
        .superName               = "OSObject",
        .methodOptionsSize       = 2 * sizeof(uint64_t) * 0,
        .methodOptionsOffset     = __builtin_offsetof(struct OSClassDescription_IODispatchSource_t, methodOptions),
        .metaMethodOptionsSize   = 2 * sizeof(uint64_t) * 0,
        .metaMethodOptionsOffset = __builtin_offsetof(struct OSClassDescription_IODispatchSource_t, metaMethodOptions),
        .queueNamesSize       = sizeof(IODispatchSource_QueueNames),
        .queueNamesOffset     = __builtin_offsetof(struct OSClassDescription_IODispatchSource_t, queueNames),
        .methodNamesSize         = sizeof(IODispatchSource_MethodNames),
        .methodNamesOffset       = __builtin_offsetof(struct OSClassDescription_IODispatchSource_t, methodNames),
        .metaMethodNamesSize     = sizeof(IODispatchSourceMetaClass_MethodNames),
        .metaMethodNamesOffset   = __builtin_offsetof(struct OSClassDescription_IODispatchSource_t, metaMethodNames),
        .flags                   = 1*kOSClassCanRemote,
        .resv1                   = {0},
    },
    .methodOptions =
    {
    },
    .metaMethodOptions =
    {
    },
    .queueNames      = IODispatchSource_QueueNames,
    .methodNames     = IODispatchSource_MethodNames,
    .metaMethodNames = IODispatchSourceMetaClass_MethodNames,
};

OSMetaClass * gIODispatchSourceMetaClass;

static kern_return_t
IODispatchSource_New(OSMetaClass * instance);

const OSClassLoadInformation
IODispatchSource_Class = 
{
    .description       = &OSClassDescription_IODispatchSource.base,
    .metaPointer       = &gIODispatchSourceMetaClass,
    .version           = 1,
    .instanceSize      = sizeof(IODispatchSource),

    .resv2             = {0},

    .New               = &IODispatchSource_New,
    .resv3             = {0},

};

extern const void * const
gIODispatchSource_Declaration;
const void * const
gIODispatchSource_Declaration
__attribute__((used,visibility("hidden"),section("__DATA_CONST,__osclassinfo,regular,no_dead_strip"),no_sanitize("address")))
    = &IODispatchSource_Class;

static kern_return_t
IODispatchSource_New(OSMetaClass * instance)
{
    if (!new(instance) IODispatchSourceMetaClass) return (kIOReturnNoMemory);
    return (kIOReturnSuccess);
}

kern_return_t
IODispatchSourceMetaClass::New(OSObject * instance)
{
    if (!new(instance) IODispatchSource) return (kIOReturnNoMemory);
    return (kIOReturnSuccess);
}

#endif /* !KERNEL */

#if !KERNEL
#error Kernel-only experimental implementation
#endif
static_assert(sizeof(IODispatchSource_Cancel_Msg_With_Content) == 92, "wire layout");
static_assert(alignof(IODispatchSource_Cancel_Msg_With_Content) == 4, "wire layout");
static_assert(__builtin_offsetof(IODispatchSource_Cancel_Msg_With_Content,content) == 52, "wire layout");
static_assert(sizeof(IODispatchSource_Cancel_Rpl_With_Content) == 60, "wire layout");
static_assert(alignof(IODispatchSource_Cancel_Rpl_With_Content) == 4, "wire layout");
static_assert(__builtin_offsetof(IODispatchSource_Cancel_Rpl_With_Content,content) == 36, "wire layout");
static_assert(sizeof(IODispatchSource_SetEnableWithCompletion_Msg_With_Content) == 100, "wire layout");
static_assert(alignof(IODispatchSource_SetEnableWithCompletion_Msg_With_Content) == 4, "wire layout");
static_assert(__builtin_offsetof(IODispatchSource_SetEnableWithCompletion_Msg_With_Content,content) == 52, "wire layout");
static_assert(sizeof(IODispatchSource_SetEnableWithCompletion_Rpl_With_Content) == 60, "wire layout");
static_assert(alignof(IODispatchSource_SetEnableWithCompletion_Rpl_With_Content) == 4, "wire layout");
static_assert(__builtin_offsetof(IODispatchSource_SetEnableWithCompletion_Rpl_With_Content,content) == 36, "wire layout");
static_assert(sizeof(IODispatchSource_CheckForWork_Msg_With_Content) == 92, "wire layout");
static_assert(alignof(IODispatchSource_CheckForWork_Msg_With_Content) == 4, "wire layout");
static_assert(__builtin_offsetof(IODispatchSource_CheckForWork_Msg_With_Content,content) == 52, "wire layout");
static_assert(sizeof(IODispatchSource_CheckForWork_Rpl_With_Content) == 124, "wire layout");
static_assert(alignof(IODispatchSource_CheckForWork_Rpl_With_Content) == 4, "wire layout");
static_assert(__builtin_offsetof(IODispatchSource_CheckForWork_Rpl_With_Content,content) == 36, "wire layout");
static_assert(sizeof(IODispatchSource_SetEnable_Msg_With_Content) == 92, "wire layout");
static_assert(alignof(IODispatchSource_SetEnable_Msg_With_Content) == 4, "wire layout");
static_assert(__builtin_offsetof(IODispatchSource_SetEnable_Msg_With_Content,content) == 52, "wire layout");
static_assert(sizeof(IODispatchSource_SetEnable_Rpl_With_Content) == 60, "wire layout");
static_assert(alignof(IODispatchSource_SetEnable_Rpl_With_Content) == 4, "wire layout");
static_assert(__builtin_offsetof(IODispatchSource_SetEnable_Rpl_With_Content,content) == 36, "wire layout");
#define MESSAGE_CONTENT(__field) (requestContent.__field)

kern_return_t
IODispatchSource::Dispatch(const IORPC rpc)
{
    return _Dispatch(this, rpc);
}

kern_return_t
IODispatchSource::_Dispatch(IODispatchSource * self, const IORPC rpc)
{
    kern_return_t ret = kIOReturnUnsupported;
    XnuWireView view = {};
    if (!xnu_wire_read(rpc.message,rpc.sendSize,false,nullptr,0,view)) return kIOReturnIPCError;
    switch (view.header.msgid)
    {
        case IODispatchSource_SetEnable_ID:
        {
            ret = IODispatchSource::SetEnable_Invoke(rpc, self, +[](OSMetaClassBase *target, bool enable) -> kern_return_t { return static_cast<IODispatchSource *>(target)->SetEnable_Impl(enable); });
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
IODispatchSource::MetaClass::Dispatch(const IORPC rpc)
{
#else /* KERNEL */
kern_return_t
IODispatchSourceMetaClass::Dispatch(const IORPC rpc)
{
#endif /* !KERNEL */

    kern_return_t ret = kIOReturnUnsupported;
    XnuWireView view = {};
    if (!xnu_wire_read(rpc.message,rpc.sendSize,false,nullptr,0,view)) return kIOReturnIPCError;
    switch (view.header.msgid)
    {

        default:
            ret = OSMetaClassBase::Dispatch(rpc);
            break;
    }

    return (ret);
}

kern_return_t
IODispatchSource::Cancel(
        IODispatchSourceCancelHandler handler,
        OSDispatchMethod supermethod)
{
    kern_return_t ret;
    union
    {
        IODispatchSource_Cancel_Msg_With_Content msg;
        struct
        {
            IODispatchSource_Cancel_Rpl_With_Content rpl;
            mach_msg_max_trailer_t trailer;
        } rpl;
    } buf;
    struct IODispatchSource_Cancel_Msg_With_Content * msg = &buf.msg;
    struct IODispatchSource_Cancel_Rpl_With_Content * rpl = &buf.rpl.rpl;

    IODispatchSource_Cancel_Msg_Content requestContent = {};
    IODispatchSource_Cancel_Rpl_Content replyContent = {};
    memset(msg, 0, sizeof(*msg));
    msg->mach.msgh.msgh_id   = kIORPCVersion190615;
    msg->mach.msgh.msgh_size = sizeof(*msg);
    requestContent.__hdr.flags = 0*kIORPCMessageOneway
                             | 1*kIORPCMessageSimpleReply
                             | 0*kIORPCMessageLocalHost
                             | 0*kIORPCMessageOnqueue;
    requestContent.__hdr.msgid = IODispatchSource_Cancel_ID;
    requestContent.__object = (OSObjectRef) this;
    requestContent.__hdr.objectRefs = IODispatchSource_Cancel_Msg_ObjRefs;
    msg->mach.msgh_body.msgh_descriptor_count = 1;

    msg->__object__descriptor.type = MACH_MSG_PORT_DESCRIPTOR;

    requestContent.handler = handler;

    __builtin_memcpy(msg->content,&requestContent,sizeof(requestContent));
    IORPC rpc = { .message = &buf.msg.mach, .reply = &buf.rpl.rpl.mach, .sendSize = sizeof(buf.msg), .replySize = sizeof(buf.rpl) };
    if (supermethod) ret = supermethod((OSObject *)this, rpc);
    else             ret = ((OSObject *)this)->Invoke(rpc);

    if (kIOReturnSuccess == ret) {
        XnuWireView view = {};
        if (!xnu_wire_read(rpl,sizeof(buf.rpl),true,nullptr,0,view) ||
            view.descriptorCount != 0 || view.wireSize != sizeof(*rpl) ||
            view.contentOffset != __builtin_offsetof(IODispatchSource_Cancel_Rpl_With_Content,content))
            return kIOReturnIPCError;
        __builtin_memcpy(&replyContent,rpl->content,sizeof(replyContent));
    }
    if (kIOReturnSuccess == ret)
    do {
        {
            if (rpl->mach.msgh.msgh_size                  != sizeof(*rpl)) { ret = kIOReturnIPCError; break; };
            if (replyContent.__hdr.msgid                  != IODispatchSource_Cancel_ID) { ret = kIOReturnIPCError; break; };
            if (rpl->mach.msgh_body.msgh_descriptor_count != 0) { ret = kIOReturnIPCError; break; };
            if (IODispatchSource_Cancel_Rpl_ObjRefs   != replyContent.__hdr.objectRefs) { ret = kIOReturnIPCError; break; };
        }
    }
    while (false);
    if (kIOReturnSuccess == ret)
    {
    }


    return (ret);
}

kern_return_t
IODispatchSource::SetEnableWithCompletion(
        bool enable,
        IODispatchSourceCancelHandler handler,
        OSDispatchMethod supermethod)
{
    kern_return_t ret;
    union
    {
        IODispatchSource_SetEnableWithCompletion_Msg_With_Content msg;
        struct
        {
            IODispatchSource_SetEnableWithCompletion_Rpl_With_Content rpl;
            mach_msg_max_trailer_t trailer;
        } rpl;
    } buf;
    struct IODispatchSource_SetEnableWithCompletion_Msg_With_Content * msg = &buf.msg;
    struct IODispatchSource_SetEnableWithCompletion_Rpl_With_Content * rpl = &buf.rpl.rpl;

    IODispatchSource_SetEnableWithCompletion_Msg_Content requestContent = {};
    IODispatchSource_SetEnableWithCompletion_Rpl_Content replyContent = {};
    memset(msg, 0, sizeof(*msg));
    msg->mach.msgh.msgh_id   = kIORPCVersion190615;
    msg->mach.msgh.msgh_size = sizeof(*msg);
    requestContent.__hdr.flags = 0*kIORPCMessageOneway
                             | 1*kIORPCMessageSimpleReply
                             | 0*kIORPCMessageLocalHost
                             | 0*kIORPCMessageOnqueue;
    requestContent.__hdr.msgid = IODispatchSource_SetEnableWithCompletion_ID;
    requestContent.__object = (OSObjectRef) this;
    requestContent.__hdr.objectRefs = IODispatchSource_SetEnableWithCompletion_Msg_ObjRefs;
    msg->mach.msgh_body.msgh_descriptor_count = 1;

    msg->__object__descriptor.type = MACH_MSG_PORT_DESCRIPTOR;

    requestContent.enable = enable;

    requestContent.handler = handler;

    __builtin_memcpy(msg->content,&requestContent,sizeof(requestContent));
    IORPC rpc = { .message = &buf.msg.mach, .reply = &buf.rpl.rpl.mach, .sendSize = sizeof(buf.msg), .replySize = sizeof(buf.rpl) };
    if (supermethod) ret = supermethod((OSObject *)this, rpc);
    else             ret = ((OSObject *)this)->Invoke(rpc);

    if (kIOReturnSuccess == ret) {
        XnuWireView view = {};
        if (!xnu_wire_read(rpl,sizeof(buf.rpl),true,nullptr,0,view) ||
            view.descriptorCount != 0 || view.wireSize != sizeof(*rpl) ||
            view.contentOffset != __builtin_offsetof(IODispatchSource_SetEnableWithCompletion_Rpl_With_Content,content))
            return kIOReturnIPCError;
        __builtin_memcpy(&replyContent,rpl->content,sizeof(replyContent));
    }
    if (kIOReturnSuccess == ret)
    do {
        {
            if (rpl->mach.msgh.msgh_size                  != sizeof(*rpl)) { ret = kIOReturnIPCError; break; };
            if (replyContent.__hdr.msgid                  != IODispatchSource_SetEnableWithCompletion_ID) { ret = kIOReturnIPCError; break; };
            if (rpl->mach.msgh_body.msgh_descriptor_count != 0) { ret = kIOReturnIPCError; break; };
            if (IODispatchSource_SetEnableWithCompletion_Rpl_ObjRefs   != replyContent.__hdr.objectRefs) { ret = kIOReturnIPCError; break; };
        }
    }
    while (false);
    if (kIOReturnSuccess == ret)
    {
    }


    return (ret);
}

kern_return_t
IODispatchSource::CheckForWork(
        bool synchronous,
        OSDispatchMethod supermethod)
{
    kern_return_t ret;
    union
    {
        IODispatchSource_CheckForWork_Msg_With_Content msg;
        struct
        {
            IODispatchSource_CheckForWork_Rpl_With_Content rpl;
            mach_msg_max_trailer_t trailer;
        } rpl;
    } buf;
    struct IODispatchSource_CheckForWork_Msg_With_Content * msg = &buf.msg;

    IODispatchSource_CheckForWork_Msg_Content requestContent = {};
    memset(msg, 0, sizeof(*msg));
    msg->mach.msgh.msgh_id   = kIORPCVersion190615;
    msg->mach.msgh.msgh_size = sizeof(*msg);
    requestContent.__hdr.flags = 0*kIORPCMessageOneway
                             | 1*kIORPCMessageSimpleReply
                             | 0*kIORPCMessageLocalHost
                             | 0*kIORPCMessageOnqueue;
    requestContent.__hdr.msgid = IODispatchSource_CheckForWork_ID;
    requestContent.__object = (OSObjectRef) this;
    requestContent.__hdr.objectRefs = IODispatchSource_CheckForWork_Msg_ObjRefs;
    msg->mach.msgh_body.msgh_descriptor_count = 1;

    msg->__object__descriptor.type = MACH_MSG_PORT_DESCRIPTOR;

    requestContent.synchronous = synchronous;

    __builtin_memcpy(msg->content,&requestContent,sizeof(requestContent));
    IORPC rpc = { .message = &buf.msg.mach, .reply = &buf.rpl.rpl.mach, .sendSize = sizeof(buf.msg), .replySize = sizeof(buf.rpl) };
    if (supermethod) ret = supermethod((OSObject *)this, rpc);
    else             ret = ((OSObject *)this)->Invoke(rpc);

    if (ret != kIOReturnSuccess) return ret;
    XnuReplyWork work = {};
    if (!xnu_reply_work(rpc,work)) return kIOReturnIPCError;
    OSObject *object = (OSObject *)work.object;
    return object->Invoke(work.next);
}

kern_return_t
IODispatchSource::SetEnable(
        bool enable,
        OSDispatchMethod supermethod)
{
    kern_return_t ret;
    union
    {
        IODispatchSource_SetEnable_Msg_With_Content msg;
        struct
        {
            IODispatchSource_SetEnable_Rpl_With_Content rpl;
            mach_msg_max_trailer_t trailer;
        } rpl;
    } buf;
    struct IODispatchSource_SetEnable_Msg_With_Content * msg = &buf.msg;
    struct IODispatchSource_SetEnable_Rpl_With_Content * rpl = &buf.rpl.rpl;

    IODispatchSource_SetEnable_Msg_Content requestContent = {};
    IODispatchSource_SetEnable_Rpl_Content replyContent = {};
    memset(msg, 0, sizeof(*msg));
    msg->mach.msgh.msgh_id   = kIORPCVersion190615;
    msg->mach.msgh.msgh_size = sizeof(*msg);
    requestContent.__hdr.flags = 0*kIORPCMessageOneway
                             | 1*kIORPCMessageSimpleReply
                             | 0*kIORPCMessageLocalHost
                             | 0*kIORPCMessageOnqueue;
    requestContent.__hdr.msgid = IODispatchSource_SetEnable_ID;
    requestContent.__object = (OSObjectRef) this;
    requestContent.__hdr.objectRefs = IODispatchSource_SetEnable_Msg_ObjRefs;
    msg->mach.msgh_body.msgh_descriptor_count = 1;

    msg->__object__descriptor.type = MACH_MSG_PORT_DESCRIPTOR;

    requestContent.enable = enable;

    __builtin_memcpy(msg->content,&requestContent,sizeof(requestContent));
    IORPC rpc = { .message = &buf.msg.mach, .reply = &buf.rpl.rpl.mach, .sendSize = sizeof(buf.msg), .replySize = sizeof(buf.rpl) };
    if (supermethod) ret = supermethod((OSObject *)this, rpc);
    else             ret = ((OSObject *)this)->Invoke(rpc);

    if (kIOReturnSuccess == ret) {
        XnuWireView view = {};
        if (!xnu_wire_read(rpl,sizeof(buf.rpl),true,nullptr,0,view) ||
            view.descriptorCount != 0 || view.wireSize != sizeof(*rpl) ||
            view.contentOffset != __builtin_offsetof(IODispatchSource_SetEnable_Rpl_With_Content,content))
            return kIOReturnIPCError;
        __builtin_memcpy(&replyContent,rpl->content,sizeof(replyContent));
    }
    if (kIOReturnSuccess == ret)
    do {
        {
            if (rpl->mach.msgh.msgh_size                  != sizeof(*rpl)) { ret = kIOReturnIPCError; break; };
            if (replyContent.__hdr.msgid                  != IODispatchSource_SetEnable_ID) { ret = kIOReturnIPCError; break; };
            if (rpl->mach.msgh_body.msgh_descriptor_count != 0) { ret = kIOReturnIPCError; break; };
            if (IODispatchSource_SetEnable_Rpl_ObjRefs   != replyContent.__hdr.objectRefs) { ret = kIOReturnIPCError; break; };
        }
    }
    while (false);
    if (kIOReturnSuccess == ret)
    {
    }


    return (ret);
}

kern_return_t
IODispatchSource::Cancel_Invoke(const IORPC _rpc,
        OSMetaClassBase * target,
        Cancel_Handler func)
{
    const IORPC &rpc = _rpc;
    const unsigned char requestTypes[] = {MACH_MSG_PORT_DESCRIPTOR};
    XnuWireView view = {};
    if (!target || !func || !rpc.message || (reinterpret_cast<uintptr_t>(rpc.message)%4) ||
        !rpc.reply || (reinterpret_cast<uintptr_t>(rpc.reply)%4) ||
        rpc.replySize < sizeof(IODispatchSource_Cancel_Rpl_With_Content) ||
        !xnu_wire_read(rpc.message,rpc.sendSize,false,requestTypes,1,view) ||
        view.wireSize < sizeof(IODispatchSource_Cancel_Msg_With_Content) ||
        view.contentOffset != __builtin_offsetof(IODispatchSource_Cancel_Msg_With_Content,content) ||
        view.header.objectRefs != IODispatchSource_Cancel_Msg_ObjRefs ||
        view.header.msgid != IODispatchSource_Cancel_ID || (view.header.flags & kIORPCMessageOneway))
        return kIOReturnIPCError;
    const auto *message = reinterpret_cast<const IODispatchSource_Cancel_Msg_With_Content *>(rpc.message);
    IODispatchSource_Cancel_Msg_Content requestContent;
    __builtin_memcpy(&requestContent,message->content,sizeof(requestContent));
    auto *reply = reinterpret_cast<IODispatchSource_Cancel_Rpl_With_Content *>(rpc.reply);
    IODispatchSource_Cancel_Rpl_Content replyContent = {};
    kern_return_t ret;
    ret = (*func)(target,
        MESSAGE_CONTENT(handler));

    if (kIOReturnSuccess != ret) return (ret);

    replyContent.__hdr.msgid = IODispatchSource_Cancel_ID;
    replyContent.__hdr.flags = kIORPCMessageOneway;
    reply->mach.msgh.msgh_id   = kIORPCVersion190615Reply;
    reply->mach.msgh.msgh_size = sizeof(*reply);
    reply->mach.msgh_body.msgh_descriptor_count = 0;
    replyContent.__hdr.objectRefs = IODispatchSource_Cancel_Rpl_ObjRefs;

    __builtin_memcpy(reply->content,&replyContent,sizeof(replyContent));
    return (ret);
}

kern_return_t
IODispatchSource::SetEnableWithCompletion_Invoke(const IORPC _rpc,
        OSMetaClassBase * target,
        SetEnableWithCompletion_Handler func)
{
    const IORPC &rpc = _rpc;
    const unsigned char requestTypes[] = {MACH_MSG_PORT_DESCRIPTOR};
    XnuWireView view = {};
    if (!target || !func || !rpc.message || (reinterpret_cast<uintptr_t>(rpc.message)%4) ||
        !rpc.reply || (reinterpret_cast<uintptr_t>(rpc.reply)%4) ||
        rpc.replySize < sizeof(IODispatchSource_SetEnableWithCompletion_Rpl_With_Content) ||
        !xnu_wire_read(rpc.message,rpc.sendSize,false,requestTypes,1,view) ||
        view.wireSize < sizeof(IODispatchSource_SetEnableWithCompletion_Msg_With_Content) ||
        view.contentOffset != __builtin_offsetof(IODispatchSource_SetEnableWithCompletion_Msg_With_Content,content) ||
        view.header.objectRefs != IODispatchSource_SetEnableWithCompletion_Msg_ObjRefs ||
        view.header.msgid != IODispatchSource_SetEnableWithCompletion_ID || (view.header.flags & kIORPCMessageOneway))
        return kIOReturnIPCError;
    const auto *message = reinterpret_cast<const IODispatchSource_SetEnableWithCompletion_Msg_With_Content *>(rpc.message);
    if (message->content[__builtin_offsetof(IODispatchSource_SetEnableWithCompletion_Msg_Content,enable)] > 1) return kIOReturnBadArgument;
    IODispatchSource_SetEnableWithCompletion_Msg_Content requestContent;
    __builtin_memcpy(&requestContent,message->content,sizeof(requestContent));
    auto *reply = reinterpret_cast<IODispatchSource_SetEnableWithCompletion_Rpl_With_Content *>(rpc.reply);
    IODispatchSource_SetEnableWithCompletion_Rpl_Content replyContent = {};
    kern_return_t ret;
    ret = (*func)(target,
        MESSAGE_CONTENT(enable),
        MESSAGE_CONTENT(handler));

    if (kIOReturnSuccess != ret) return (ret);

    replyContent.__hdr.msgid = IODispatchSource_SetEnableWithCompletion_ID;
    replyContent.__hdr.flags = kIORPCMessageOneway;
    reply->mach.msgh.msgh_id   = kIORPCVersion190615Reply;
    reply->mach.msgh.msgh_size = sizeof(*reply);
    reply->mach.msgh_body.msgh_descriptor_count = 0;
    replyContent.__hdr.objectRefs = IODispatchSource_SetEnableWithCompletion_Rpl_ObjRefs;

    __builtin_memcpy(reply->content,&replyContent,sizeof(replyContent));
    return (ret);
}

kern_return_t
IODispatchSource::CheckForWork_Invoke(const IORPC _rpc,
        OSMetaClassBase * target,
        CheckForWork_Handler func)
{
    const IORPC &rpc = _rpc;
    const unsigned char requestTypes[] = {MACH_MSG_PORT_DESCRIPTOR};
    XnuWireView view = {};
    if (!target || !func || !rpc.message || (reinterpret_cast<uintptr_t>(rpc.message)%4) ||
        !rpc.reply || (reinterpret_cast<uintptr_t>(rpc.reply)%4) ||
        rpc.replySize < sizeof(IODispatchSource_CheckForWork_Rpl_With_Content) ||
        !xnu_wire_read(rpc.message,rpc.sendSize,false,requestTypes,1,view) ||
        view.wireSize < sizeof(IODispatchSource_CheckForWork_Msg_With_Content) ||
        view.contentOffset != __builtin_offsetof(IODispatchSource_CheckForWork_Msg_With_Content,content) ||
        view.header.objectRefs != IODispatchSource_CheckForWork_Msg_ObjRefs ||
        view.header.msgid != IODispatchSource_CheckForWork_ID || (view.header.flags & kIORPCMessageOneway))
        return kIOReturnIPCError;
    const auto *message = reinterpret_cast<const IODispatchSource_CheckForWork_Msg_With_Content *>(rpc.message);
    if (message->content[__builtin_offsetof(IODispatchSource_CheckForWork_Msg_Content,synchronous)] > 1) return kIOReturnBadArgument;
    IODispatchSource_CheckForWork_Msg_Content requestContent;
    __builtin_memcpy(&requestContent,message->content,sizeof(requestContent));
    kern_return_t ret;
    ret = (*func)(target,rpc,requestContent.synchronous);
    if (ret != kIOReturnSuccess) return ret;
    XnuReplyWork work = {};
    return xnu_reply_work(rpc,work) ? kIOReturnSuccess : kIOReturnIPCError;
}

kern_return_t
IODispatchSource::SetEnable_Invoke(const IORPC _rpc,
        OSMetaClassBase * target,
        SetEnable_Handler func)
{
    const IORPC &rpc = _rpc;
    const unsigned char requestTypes[] = {MACH_MSG_PORT_DESCRIPTOR};
    XnuWireView view = {};
    if (!target || !func || !rpc.message || (reinterpret_cast<uintptr_t>(rpc.message)%4) ||
        !rpc.reply || (reinterpret_cast<uintptr_t>(rpc.reply)%4) ||
        rpc.replySize < sizeof(IODispatchSource_SetEnable_Rpl_With_Content) ||
        !xnu_wire_read(rpc.message,rpc.sendSize,false,requestTypes,1,view) ||
        view.wireSize < sizeof(IODispatchSource_SetEnable_Msg_With_Content) ||
        view.contentOffset != __builtin_offsetof(IODispatchSource_SetEnable_Msg_With_Content,content) ||
        view.header.objectRefs != IODispatchSource_SetEnable_Msg_ObjRefs ||
        view.header.msgid != IODispatchSource_SetEnable_ID || (view.header.flags & kIORPCMessageOneway))
        return kIOReturnIPCError;
    const auto *message = reinterpret_cast<const IODispatchSource_SetEnable_Msg_With_Content *>(rpc.message);
    if (message->content[__builtin_offsetof(IODispatchSource_SetEnable_Msg_Content,enable)] > 1) return kIOReturnBadArgument;
    IODispatchSource_SetEnable_Msg_Content requestContent;
    __builtin_memcpy(&requestContent,message->content,sizeof(requestContent));
    auto *reply = reinterpret_cast<IODispatchSource_SetEnable_Rpl_With_Content *>(rpc.reply);
    IODispatchSource_SetEnable_Rpl_Content replyContent = {};
    kern_return_t ret;
    ret = (*func)(target,
        MESSAGE_CONTENT(enable));

    if (kIOReturnSuccess != ret) return (ret);

    replyContent.__hdr.msgid = IODispatchSource_SetEnable_ID;
    replyContent.__hdr.flags = kIORPCMessageOneway;
    reply->mach.msgh.msgh_id   = kIORPCVersion190615Reply;
    reply->mach.msgh.msgh_size = sizeof(*reply);
    reply->mach.msgh_body.msgh_descriptor_count = 0;
    replyContent.__hdr.objectRefs = IODispatchSource_SetEnable_Rpl_ObjRefs;

    __builtin_memcpy(reply->content,&replyContent,sizeof(replyContent));
    return (ret);
}



