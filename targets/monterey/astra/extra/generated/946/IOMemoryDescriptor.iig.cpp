/* iig(DriverKit-440 portable Jan  9 2026 10:49:41) generated from IOMemoryDescriptor.iig */

#undef	IIG_IMPLEMENTATION
#define	IIG_IMPLEMENTATION 	IOMemoryDescriptor.iig

#if KERNEL
#include <libkern/c++/OSString.h>
#else
#include <DriverKit/DriverKit.h>
#endif /* KERNEL */
#include <DriverKit/IOReturn.h>
#include <DriverKit/IOMemoryDescriptor.h>

/* @iig implementation */
#include <DriverKit/IOService.h>
/* @iig end */



#if KERNEL
#include "array-bounds.h"
#endif

#if __has_builtin(__builtin_load_member_function_pointer)
#define SimpleMemberFunctionCast(cfnty, self, func) (cfnty)__builtin_load_member_function_pointer(self, func)
#else
#define SimpleMemberFunctionCast(cfnty, self, func) ({ union { typeof(func) memfun; cfnty cfun; } pair; pair.memfun = func; pair.cfun; })
#endif


struct IOMemoryDescriptor__CopyState_Msg_Content
{
    IORPCMessage __hdr;
    OSObjectRef  __object;
};
#pragma pack(4)
struct IOMemoryDescriptor__CopyState_Msg
{
    IORPCMessageMach           mach;
    mach_msg_port_descriptor_t __object__descriptor;
};
struct IOMemoryDescriptor__CopyState_Msg_With_Content
{
    IORPCMessageMach           mach;
    mach_msg_port_descriptor_t __object__descriptor;
    unsigned char content[sizeof(IOMemoryDescriptor__CopyState_Msg_Content)];
};
#pragma pack()
#define IOMemoryDescriptor__CopyState_Msg_ObjRefs (1)

struct IOMemoryDescriptor__CopyState_Rpl_Content
{
    IORPCMessage __hdr;
    _IOMDPrivateState  state;
};
#pragma pack(4)
struct IOMemoryDescriptor__CopyState_Rpl
{
    IORPCMessageMach           mach;
};
struct IOMemoryDescriptor__CopyState_Rpl_With_Content
{
    IORPCMessageMach           mach;
    unsigned char content[sizeof(IOMemoryDescriptor__CopyState_Rpl_Content)];
};
#pragma pack()
#define IOMemoryDescriptor__CopyState_Rpl_ObjRefs (0)


typedef union
{
    const IORPC rpc;
    struct
    {
        const struct IOMemoryDescriptor__CopyState_Msg_With_Content * message;
        struct IOMemoryDescriptor__CopyState_Rpl_With_Content       * reply;
        uint32_t sendSize;
        uint32_t replySize;
    };
} IOMemoryDescriptor__CopyState_Invocation;
struct IOMemoryDescriptor_CreateMapping_Msg_Content
{
    IORPCMessage __hdr;
    OSObjectRef  __object;
    uint64_t  options;
    uint64_t  address;
    uint64_t  offset;
    uint64_t  length;
    uint64_t  alignment;
};
#pragma pack(4)
struct IOMemoryDescriptor_CreateMapping_Msg
{
    IORPCMessageMach           mach;
    mach_msg_port_descriptor_t __object__descriptor;
};
struct IOMemoryDescriptor_CreateMapping_Msg_With_Content
{
    IORPCMessageMach           mach;
    mach_msg_port_descriptor_t __object__descriptor;
    unsigned char content[sizeof(IOMemoryDescriptor_CreateMapping_Msg_Content)];
};
#pragma pack()
#define IOMemoryDescriptor_CreateMapping_Msg_ObjRefs (1)

struct IOMemoryDescriptor_CreateMapping_Rpl_Content
{
    IORPCMessage __hdr;
    OSObjectRef  map;
};
#pragma pack(4)
struct IOMemoryDescriptor_CreateMapping_Rpl
{
    IORPCMessageMach           mach;
    mach_msg_port_descriptor_t map__descriptor;
};
struct IOMemoryDescriptor_CreateMapping_Rpl_With_Content
{
    IORPCMessageMach           mach;
    mach_msg_port_descriptor_t map__descriptor;
    unsigned char content[sizeof(IOMemoryDescriptor_CreateMapping_Rpl_Content)];
};
#pragma pack()
#define IOMemoryDescriptor_CreateMapping_Rpl_ObjRefs (1)


typedef union
{
    const IORPC rpc;
    struct
    {
        const struct IOMemoryDescriptor_CreateMapping_Msg_With_Content * message;
        struct IOMemoryDescriptor_CreateMapping_Rpl_With_Content       * reply;
        uint32_t sendSize;
        uint32_t replySize;
    };
} IOMemoryDescriptor_CreateMapping_Invocation;
struct IOMemoryDescriptor_CreateSubMemoryDescriptor_Msg_Content
{
    IORPCMessage __hdr;
    OSObjectRef  __object;
    OSObjectRef  ofDescriptor;
    uint64_t  memoryDescriptorCreateOptions;
    uint64_t  offset;
    uint64_t  length;
};
#pragma pack(4)
struct IOMemoryDescriptor_CreateSubMemoryDescriptor_Msg
{
    IORPCMessageMach           mach;
    mach_msg_port_descriptor_t __object__descriptor;
    mach_msg_port_descriptor_t ofDescriptor__descriptor;
};
struct IOMemoryDescriptor_CreateSubMemoryDescriptor_Msg_With_Content
{
    IORPCMessageMach           mach;
    mach_msg_port_descriptor_t __object__descriptor;
    mach_msg_port_descriptor_t ofDescriptor__descriptor;
    unsigned char content[sizeof(IOMemoryDescriptor_CreateSubMemoryDescriptor_Msg_Content)];
};
#pragma pack()
#define IOMemoryDescriptor_CreateSubMemoryDescriptor_Msg_ObjRefs (2)

struct IOMemoryDescriptor_CreateSubMemoryDescriptor_Rpl_Content
{
    IORPCMessage __hdr;
    OSObjectRef  memory;
};
#pragma pack(4)
struct IOMemoryDescriptor_CreateSubMemoryDescriptor_Rpl
{
    IORPCMessageMach           mach;
    mach_msg_port_descriptor_t memory__descriptor;
};
struct IOMemoryDescriptor_CreateSubMemoryDescriptor_Rpl_With_Content
{
    IORPCMessageMach           mach;
    mach_msg_port_descriptor_t memory__descriptor;
    unsigned char content[sizeof(IOMemoryDescriptor_CreateSubMemoryDescriptor_Rpl_Content)];
};
#pragma pack()
#define IOMemoryDescriptor_CreateSubMemoryDescriptor_Rpl_ObjRefs (1)


typedef union
{
    const IORPC rpc;
    struct
    {
        const struct IOMemoryDescriptor_CreateSubMemoryDescriptor_Msg_With_Content * message;
        struct IOMemoryDescriptor_CreateSubMemoryDescriptor_Rpl_With_Content       * reply;
        uint32_t sendSize;
        uint32_t replySize;
    };
} IOMemoryDescriptor_CreateSubMemoryDescriptor_Invocation;
struct IOMemoryDescriptor_CreateWithMemoryDescriptors_Msg_Content
{
    IORPCMessage __hdr;
    OSObjectRef  __object;
    OSObjectRef __withDescriptors[32];
    uint64_t  memoryDescriptorCreateOptions;
    uint32_t  withDescriptorsCount;
};
#pragma pack(4)
struct IOMemoryDescriptor_CreateWithMemoryDescriptors_Msg
{
    IORPCMessageMach           mach;
    mach_msg_port_descriptor_t __object__descriptor;
    mach_msg_port_descriptor_t withDescriptors__descriptor[32];
};
struct IOMemoryDescriptor_CreateWithMemoryDescriptors_Msg_With_Content
{
    IORPCMessageMach           mach;
    mach_msg_port_descriptor_t __object__descriptor;
    mach_msg_port_descriptor_t withDescriptors__descriptor[32];
    unsigned char content[sizeof(IOMemoryDescriptor_CreateWithMemoryDescriptors_Msg_Content)];
};
#pragma pack()
#define IOMemoryDescriptor_CreateWithMemoryDescriptors_Msg_ObjRefs (33)

struct IOMemoryDescriptor_CreateWithMemoryDescriptors_Rpl_Content
{
    IORPCMessage __hdr;
    OSObjectRef  memory;
};
#pragma pack(4)
struct IOMemoryDescriptor_CreateWithMemoryDescriptors_Rpl
{
    IORPCMessageMach           mach;
    mach_msg_port_descriptor_t memory__descriptor;
};
struct IOMemoryDescriptor_CreateWithMemoryDescriptors_Rpl_With_Content
{
    IORPCMessageMach           mach;
    mach_msg_port_descriptor_t memory__descriptor;
    unsigned char content[sizeof(IOMemoryDescriptor_CreateWithMemoryDescriptors_Rpl_Content)];
};
#pragma pack()
#define IOMemoryDescriptor_CreateWithMemoryDescriptors_Rpl_ObjRefs (1)


typedef union
{
    const IORPC rpc;
    struct
    {
        const struct IOMemoryDescriptor_CreateWithMemoryDescriptors_Msg_With_Content * message;
        struct IOMemoryDescriptor_CreateWithMemoryDescriptors_Rpl_With_Content       * reply;
        uint32_t sendSize;
        uint32_t replySize;
    };
} IOMemoryDescriptor_CreateWithMemoryDescriptors_Invocation;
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

#define IOMemoryDescriptor_QueueNames  ""

#define IOMemoryDescriptor_MethodNames  ""

#define IOMemoryDescriptorMetaClass_MethodNames  ""

struct OSClassDescription_IOMemoryDescriptor_t
{
    OSClassDescription base;
    uint64_t           methodOptions[2 * 0];
    uint64_t           metaMethodOptions[2 * 0];
    char               queueNames[sizeof(IOMemoryDescriptor_QueueNames)];
    char               methodNames[sizeof(IOMemoryDescriptor_MethodNames)];
    char               metaMethodNames[sizeof(IOMemoryDescriptorMetaClass_MethodNames)];
};

const struct OSClassDescription_IOMemoryDescriptor_t
OSClassDescription_IOMemoryDescriptor =
{
    .base =
    {
        .descriptionSize         = sizeof(OSClassDescription_IOMemoryDescriptor_t),
        .name                    = "IOMemoryDescriptor",
        .superName               = "OSObject",
        .methodOptionsSize       = 2 * sizeof(uint64_t) * 0,
        .methodOptionsOffset     = __builtin_offsetof(struct OSClassDescription_IOMemoryDescriptor_t, methodOptions),
        .metaMethodOptionsSize   = 2 * sizeof(uint64_t) * 0,
        .metaMethodOptionsOffset = __builtin_offsetof(struct OSClassDescription_IOMemoryDescriptor_t, metaMethodOptions),
        .queueNamesSize       = sizeof(IOMemoryDescriptor_QueueNames),
        .queueNamesOffset     = __builtin_offsetof(struct OSClassDescription_IOMemoryDescriptor_t, queueNames),
        .methodNamesSize         = sizeof(IOMemoryDescriptor_MethodNames),
        .methodNamesOffset       = __builtin_offsetof(struct OSClassDescription_IOMemoryDescriptor_t, methodNames),
        .metaMethodNamesSize     = sizeof(IOMemoryDescriptorMetaClass_MethodNames),
        .metaMethodNamesOffset   = __builtin_offsetof(struct OSClassDescription_IOMemoryDescriptor_t, metaMethodNames),
        .flags                   = 1*kOSClassCanRemote,
        .resv1                   = {0},
    },
    .methodOptions =
    {
    },
    .metaMethodOptions =
    {
    },
    .queueNames      = IOMemoryDescriptor_QueueNames,
    .methodNames     = IOMemoryDescriptor_MethodNames,
    .metaMethodNames = IOMemoryDescriptorMetaClass_MethodNames,
};

OSMetaClass * gIOMemoryDescriptorMetaClass;

static kern_return_t
IOMemoryDescriptor_New(OSMetaClass * instance);

const OSClassLoadInformation
IOMemoryDescriptor_Class = 
{
    .description       = &OSClassDescription_IOMemoryDescriptor.base,
    .metaPointer       = &gIOMemoryDescriptorMetaClass,
    .version           = 1,
    .instanceSize      = sizeof(IOMemoryDescriptor),

    .resv2             = {0},

    .New               = &IOMemoryDescriptor_New,
    .resv3             = {0},

};

extern const void * const
gIOMemoryDescriptor_Declaration;
const void * const
gIOMemoryDescriptor_Declaration
__attribute__((used,visibility("hidden"),section("__DATA_CONST,__osclassinfo,regular,no_dead_strip"),no_sanitize("address")))
    = &IOMemoryDescriptor_Class;

static kern_return_t
IOMemoryDescriptor_New(OSMetaClass * instance)
{
    if (!new(instance) IOMemoryDescriptorMetaClass) return (kIOReturnNoMemory);
    return (kIOReturnSuccess);
}

kern_return_t
IOMemoryDescriptorMetaClass::New(OSObject * instance)
{
    if (!new(instance) IOMemoryDescriptor) return (kIOReturnNoMemory);
    return (kIOReturnSuccess);
}

#endif /* !KERNEL */

#if !KERNEL
#error Kernel-only experimental implementation
#endif
static_assert(sizeof(IOMemoryDescriptor__CopyState_Msg_With_Content) == 84, "wire layout");
static_assert(alignof(IOMemoryDescriptor__CopyState_Msg_With_Content) == 4, "wire layout");
static_assert(__builtin_offsetof(IOMemoryDescriptor__CopyState_Msg_With_Content,content) == 52, "wire layout");
static_assert(sizeof(IOMemoryDescriptor__CopyState_Rpl_With_Content) == 76, "wire layout");
static_assert(alignof(IOMemoryDescriptor__CopyState_Rpl_With_Content) == 4, "wire layout");
static_assert(__builtin_offsetof(IOMemoryDescriptor__CopyState_Rpl_With_Content,content) == 36, "wire layout");
static_assert(sizeof(IOMemoryDescriptor_CreateMapping_Msg_With_Content) == 124, "wire layout");
static_assert(alignof(IOMemoryDescriptor_CreateMapping_Msg_With_Content) == 4, "wire layout");
static_assert(__builtin_offsetof(IOMemoryDescriptor_CreateMapping_Msg_With_Content,content) == 52, "wire layout");
static_assert(sizeof(IOMemoryDescriptor_CreateMapping_Rpl_With_Content) == 84, "wire layout");
static_assert(alignof(IOMemoryDescriptor_CreateMapping_Rpl_With_Content) == 4, "wire layout");
static_assert(__builtin_offsetof(IOMemoryDescriptor_CreateMapping_Rpl_With_Content,content) == 52, "wire layout");
static_assert(sizeof(IOMemoryDescriptor_CreateSubMemoryDescriptor_Msg_With_Content) == 132, "wire layout");
static_assert(alignof(IOMemoryDescriptor_CreateSubMemoryDescriptor_Msg_With_Content) == 4, "wire layout");
static_assert(__builtin_offsetof(IOMemoryDescriptor_CreateSubMemoryDescriptor_Msg_With_Content,content) == 68, "wire layout");
static_assert(sizeof(IOMemoryDescriptor_CreateSubMemoryDescriptor_Rpl_With_Content) == 84, "wire layout");
static_assert(alignof(IOMemoryDescriptor_CreateSubMemoryDescriptor_Rpl_With_Content) == 4, "wire layout");
static_assert(__builtin_offsetof(IOMemoryDescriptor_CreateSubMemoryDescriptor_Rpl_With_Content,content) == 52, "wire layout");
static_assert(sizeof(IOMemoryDescriptor_CreateWithMemoryDescriptors_Msg_With_Content) == 868, "wire layout");
static_assert(alignof(IOMemoryDescriptor_CreateWithMemoryDescriptors_Msg_With_Content) == 4, "wire layout");
static_assert(__builtin_offsetof(IOMemoryDescriptor_CreateWithMemoryDescriptors_Msg_With_Content,content) == 564, "wire layout");
static_assert(sizeof(IOMemoryDescriptor_CreateWithMemoryDescriptors_Rpl_With_Content) == 84, "wire layout");
static_assert(alignof(IOMemoryDescriptor_CreateWithMemoryDescriptors_Rpl_With_Content) == 4, "wire layout");
static_assert(__builtin_offsetof(IOMemoryDescriptor_CreateWithMemoryDescriptors_Rpl_With_Content,content) == 52, "wire layout");
static_assert(sizeof(_IOMDPrivateState)==16 && alignof(_IOMDPrivateState)==8, "state ABI");
static_assert(sizeof(((IOMemoryDescriptor_CreateWithMemoryDescriptors_Msg_Content*)nullptr)->__withDescriptors)==32*sizeof(OSObjectRef), "descriptor array");
#define MESSAGE_CONTENT(__field) (requestContent.__field)

kern_return_t
IOMemoryDescriptor::Dispatch(const IORPC rpc)
{
    return _Dispatch(this, rpc);
}

kern_return_t
IOMemoryDescriptor::_Dispatch(IOMemoryDescriptor * self, const IORPC rpc)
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
        case IOMemoryDescriptor__CopyState_ID:
        {
            ret = IOMemoryDescriptor::_CopyState_Invoke(rpc, self, +[](OSMetaClassBase *target, _IOMDPrivateState * state) -> kern_return_t { return static_cast<IOMemoryDescriptor *>(target)->_CopyState_Impl(state); });
            break;
        }
#endif /* !KERNEL */
#if KERNEL
        case IOMemoryDescriptor_CreateMapping_ID:
        {
            ret = IOMemoryDescriptor::CreateMapping_Invoke(rpc, self, +[](OSMetaClassBase *target, uint64_t options, uint64_t address, uint64_t offset, uint64_t length, uint64_t alignment, IOMemoryMap ** map) -> kern_return_t { return static_cast<IOMemoryDescriptor *>(target)->CreateMapping_Impl(options, address, offset, length, alignment, map); });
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
IOMemoryDescriptor::MetaClass::Dispatch(const IORPC rpc)
{
#else /* KERNEL */
kern_return_t
IOMemoryDescriptorMetaClass::Dispatch(const IORPC rpc)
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
        case IOMemoryDescriptor_CreateSubMemoryDescriptor_ID:
            ret = IOMemoryDescriptor::CreateSubMemoryDescriptor_Invoke(rpc, &IOMemoryDescriptor::CreateSubMemoryDescriptor_Impl);
            break;
#endif /* !KERNEL */
#if KERNEL
        case IOMemoryDescriptor_CreateWithMemoryDescriptors_ID:
            ret = IOMemoryDescriptor::CreateWithMemoryDescriptors_Invoke(rpc, &IOMemoryDescriptor::CreateWithMemoryDescriptors_Impl);
            break;
#endif /* !KERNEL */

        default:
            ret = OSMetaClassBase::Dispatch(rpc);
            break;
    }

    return (ret);
}

kern_return_t
IOMemoryDescriptor::_CopyState(
        _IOMDPrivateState * state,
        OSDispatchMethod supermethod)
{
    kern_return_t ret;
    union
    {
        IOMemoryDescriptor__CopyState_Msg_With_Content msg;
        struct
        {
            IOMemoryDescriptor__CopyState_Rpl_With_Content rpl;
            mach_msg_max_trailer_t trailer;
        } rpl;
    } buf;
    struct IOMemoryDescriptor__CopyState_Msg_With_Content * msg = &buf.msg;
    struct IOMemoryDescriptor__CopyState_Rpl_With_Content * rpl = &buf.rpl.rpl;

    IOMemoryDescriptor__CopyState_Msg_Content requestContent = {};
    IOMemoryDescriptor__CopyState_Rpl_Content replyContent = {};
    memset(msg, 0, sizeof(*msg));
    msg->mach.msgh.msgh_id   = kIORPCVersion190615;
    msg->mach.msgh.msgh_size = sizeof(*msg);
    requestContent.__hdr.flags = 0*kIORPCMessageOneway
                             | 1*kIORPCMessageSimpleReply
                             | 0*kIORPCMessageLocalHost
                             | 0*kIORPCMessageOnqueue;
    requestContent.__hdr.msgid = IOMemoryDescriptor__CopyState_ID;
    requestContent.__object = (OSObjectRef) this;
    requestContent.__hdr.objectRefs = IOMemoryDescriptor__CopyState_Msg_ObjRefs;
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
            view.contentOffset != __builtin_offsetof(IOMemoryDescriptor__CopyState_Rpl_With_Content, content))
            return kIOReturnIPCError;
        __builtin_memcpy(&replyContent, rpl->content, sizeof(replyContent));
    }
    if (kIOReturnSuccess == ret)
    do {
        {
            if (rpl->mach.msgh.msgh_size                  != sizeof(*rpl)) { ret = kIOReturnIPCError; break; };
            if (replyContent.__hdr.msgid                  != IOMemoryDescriptor__CopyState_ID) { ret = kIOReturnIPCError; break; };
            if (rpl->mach.msgh_body.msgh_descriptor_count != 0) { ret = kIOReturnIPCError; break; };
            if (IOMemoryDescriptor__CopyState_Rpl_ObjRefs   != replyContent.__hdr.objectRefs) { ret = kIOReturnIPCError; break; };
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
IOMemoryDescriptor::CreateMapping(
        uint64_t options,
        uint64_t address,
        uint64_t offset,
        uint64_t length,
        uint64_t alignment,
        IOMemoryMap ** map,
        OSDispatchMethod supermethod)
{
    kern_return_t ret;
    union
    {
        IOMemoryDescriptor_CreateMapping_Msg_With_Content msg;
        struct
        {
            IOMemoryDescriptor_CreateMapping_Rpl_With_Content rpl;
            mach_msg_max_trailer_t trailer;
        } rpl;
    } buf;
    struct IOMemoryDescriptor_CreateMapping_Msg_With_Content * msg = &buf.msg;
    struct IOMemoryDescriptor_CreateMapping_Rpl_With_Content * rpl = &buf.rpl.rpl;

    IOMemoryDescriptor_CreateMapping_Msg_Content requestContent = {};
    IOMemoryDescriptor_CreateMapping_Rpl_Content replyContent = {};
    memset(msg, 0, sizeof(*msg));
    msg->mach.msgh.msgh_id   = kIORPCVersion190615;
    msg->mach.msgh.msgh_size = sizeof(*msg);
    requestContent.__hdr.flags = 0*kIORPCMessageOneway
                             | 0*kIORPCMessageSimpleReply
                             | 0*kIORPCMessageLocalHost
                             | 0*kIORPCMessageOnqueue;
    requestContent.__hdr.msgid = IOMemoryDescriptor_CreateMapping_ID;
    requestContent.__object = (OSObjectRef) this;
    requestContent.__hdr.objectRefs = IOMemoryDescriptor_CreateMapping_Msg_ObjRefs;
    msg->mach.msgh_body.msgh_descriptor_count = 1;

    msg->__object__descriptor.type = MACH_MSG_PORT_DESCRIPTOR;

    requestContent.options = options;

    requestContent.address = address;

    requestContent.offset = offset;

    requestContent.length = length;

    requestContent.alignment = alignment;

    __builtin_memcpy(msg->content, &requestContent, sizeof(requestContent));
    IORPC rpc = { .message = &buf.msg.mach, .reply = &buf.rpl.rpl.mach, .sendSize = sizeof(buf.msg), .replySize = sizeof(buf.rpl) };
    if (supermethod) ret = supermethod((OSObject *)this, rpc);
    else             ret = ((OSObject *)this)->Invoke(rpc);

    if (kIOReturnSuccess == ret) {
        XnuWireView view = {};
        const unsigned char replyTypes[] = {MACH_MSG_PORT_DESCRIPTOR};
        if (!xnu_wire_read(rpl, sizeof(buf.rpl), true, replyTypes, 1, view) ||
            view.descriptorCount != 1 || view.wireSize != sizeof(*rpl) ||
            view.contentOffset != __builtin_offsetof(IOMemoryDescriptor_CreateMapping_Rpl_With_Content, content))
            return kIOReturnIPCError;
        __builtin_memcpy(&replyContent, rpl->content, sizeof(replyContent));
    }
    if (kIOReturnSuccess == ret)
    do {
        {
            if (rpl->mach.msgh.msgh_size                  != sizeof(*rpl)) { ret = kIOReturnIPCError; break; };
            if (replyContent.__hdr.msgid                  != IOMemoryDescriptor_CreateMapping_ID) { ret = kIOReturnIPCError; break; };
            if (rpl->mach.msgh_body.msgh_descriptor_count != 1) { ret = kIOReturnIPCError; break; };
            if (IOMemoryDescriptor_CreateMapping_Rpl_ObjRefs   != replyContent.__hdr.objectRefs) { ret = kIOReturnIPCError; break; };
        }
    }
    while (false);
    if (kIOReturnSuccess == ret)
    {
        *map = OSDynamicCast(IOMemoryMap, (OSObject *) replyContent.map);
        if (replyContent.map && !*map) ret = kIOReturnBadArgument;
    }


    return (ret);
}

kern_return_t
IOMemoryDescriptor::CreateSubMemoryDescriptor(
        uint64_t memoryDescriptorCreateOptions,
        uint64_t offset,
        uint64_t length,
        IOMemoryDescriptor * ofDescriptor,
        IOMemoryDescriptor ** memory)
{
    kern_return_t ret;
    union
    {
        IOMemoryDescriptor_CreateSubMemoryDescriptor_Msg_With_Content msg;
        struct
        {
            IOMemoryDescriptor_CreateSubMemoryDescriptor_Rpl_With_Content rpl;
            mach_msg_max_trailer_t trailer;
        } rpl;
    } buf;
    struct IOMemoryDescriptor_CreateSubMemoryDescriptor_Msg_With_Content * msg = &buf.msg;
    struct IOMemoryDescriptor_CreateSubMemoryDescriptor_Rpl_With_Content * rpl = &buf.rpl.rpl;

    IOMemoryDescriptor_CreateSubMemoryDescriptor_Msg_Content requestContent = {};
    IOMemoryDescriptor_CreateSubMemoryDescriptor_Rpl_Content replyContent = {};
    memset(msg, 0, sizeof(*msg));
    msg->mach.msgh.msgh_id   = kIORPCVersion190615;
    msg->mach.msgh.msgh_size = sizeof(*msg);
    requestContent.__hdr.flags = 0*kIORPCMessageOneway
                             | 0*kIORPCMessageSimpleReply
                             | 0*kIORPCMessageLocalHost
                             | 0*kIORPCMessageOnqueue;
    requestContent.__hdr.msgid = IOMemoryDescriptor_CreateSubMemoryDescriptor_ID;
    requestContent.__object = (OSObjectRef) OSTypeID(IOMemoryDescriptor);
    requestContent.__hdr.objectRefs = IOMemoryDescriptor_CreateSubMemoryDescriptor_Msg_ObjRefs;
    msg->mach.msgh_body.msgh_descriptor_count = 2;

    msg->__object__descriptor.type = MACH_MSG_PORT_DESCRIPTOR;

    requestContent.memoryDescriptorCreateOptions = memoryDescriptorCreateOptions;

    requestContent.offset = offset;

    requestContent.length = length;

    msg->ofDescriptor__descriptor.type = MACH_MSG_PORT_DESCRIPTOR;
    requestContent.ofDescriptor = (OSObjectRef) ofDescriptor;

    __builtin_memcpy(msg->content, &requestContent, sizeof(requestContent));
    IORPC rpc = { .message = &buf.msg.mach, .reply = &buf.rpl.rpl.mach, .sendSize = sizeof(buf.msg), .replySize = sizeof(buf.rpl) };
    ret = OSMTypeID(IOMemoryDescriptor)->Invoke(rpc);

    if (kIOReturnSuccess == ret) {
        XnuWireView view = {};
        const unsigned char replyTypes[] = {MACH_MSG_PORT_DESCRIPTOR};
        if (!xnu_wire_read(rpl, sizeof(buf.rpl), true, replyTypes, 1, view) ||
            view.descriptorCount != 1 || view.wireSize != sizeof(*rpl) ||
            view.contentOffset != __builtin_offsetof(IOMemoryDescriptor_CreateSubMemoryDescriptor_Rpl_With_Content, content))
            return kIOReturnIPCError;
        __builtin_memcpy(&replyContent, rpl->content, sizeof(replyContent));
    }
    if (kIOReturnSuccess == ret)
    do {
        {
            if (rpl->mach.msgh.msgh_size                  != sizeof(*rpl)) { ret = kIOReturnIPCError; break; };
            if (replyContent.__hdr.msgid                  != IOMemoryDescriptor_CreateSubMemoryDescriptor_ID) { ret = kIOReturnIPCError; break; };
            if (rpl->mach.msgh_body.msgh_descriptor_count != 1) { ret = kIOReturnIPCError; break; };
            if (IOMemoryDescriptor_CreateSubMemoryDescriptor_Rpl_ObjRefs   != replyContent.__hdr.objectRefs) { ret = kIOReturnIPCError; break; };
        }
    }
    while (false);
    if (kIOReturnSuccess == ret)
    {
        *memory = OSDynamicCast(IOMemoryDescriptor, (OSObject *) replyContent.memory);
        if (replyContent.memory && !*memory) ret = kIOReturnBadArgument;
    }


    return (ret);
}

kern_return_t
IOMemoryDescriptor::CreateWithMemoryDescriptors(
        uint64_t memoryDescriptorCreateOptions,
        uint32_t withDescriptorsCount,
        IOMemoryDescriptor ** const withDescriptors,
        IOMemoryDescriptor ** memory)
{
    kern_return_t ret;
    union
    {
        IOMemoryDescriptor_CreateWithMemoryDescriptors_Msg_With_Content msg;
        struct
        {
            IOMemoryDescriptor_CreateWithMemoryDescriptors_Rpl_With_Content rpl;
            mach_msg_max_trailer_t trailer;
        } rpl;
    } buf;
    struct IOMemoryDescriptor_CreateWithMemoryDescriptors_Msg_With_Content * msg = &buf.msg;
    struct IOMemoryDescriptor_CreateWithMemoryDescriptors_Rpl_With_Content * rpl = &buf.rpl.rpl;

    IOMemoryDescriptor_CreateWithMemoryDescriptors_Msg_Content requestContent = {};
    IOMemoryDescriptor_CreateWithMemoryDescriptors_Rpl_Content replyContent = {};
    memset(msg, 0, sizeof(*msg));
    msg->mach.msgh.msgh_id   = kIORPCVersion190615;
    msg->mach.msgh.msgh_size = sizeof(*msg);
    requestContent.__hdr.flags = 0*kIORPCMessageOneway
                             | 0*kIORPCMessageSimpleReply
                             | 0*kIORPCMessageLocalHost
                             | 0*kIORPCMessageOnqueue;
    requestContent.__hdr.msgid = IOMemoryDescriptor_CreateWithMemoryDescriptors_ID;
    requestContent.__object = (OSObjectRef) OSTypeID(IOMemoryDescriptor);
    requestContent.__hdr.objectRefs = IOMemoryDescriptor_CreateWithMemoryDescriptors_Msg_ObjRefs;
    msg->mach.msgh_body.msgh_descriptor_count = 33;

    msg->__object__descriptor.type = MACH_MSG_PORT_DESCRIPTOR;

    requestContent.memoryDescriptorCreateOptions = memoryDescriptorCreateOptions;

    requestContent.withDescriptorsCount = withDescriptorsCount;

    for (unsigned int idx = 0; idx < 32; idx++) msg->withDescriptors__descriptor[idx].type = MACH_MSG_PORT_DESCRIPTOR;
    if (withDescriptorsCount > xnu_array_max) return kIOReturnOverrun;
    if (!xnu_array_count(withDescriptorsCount) || !withDescriptors || !memory) return kIOReturnBadArgument;
    for (uint32_t idx=0; idx<withDescriptorsCount; ++idx)
        requestContent.__withDescriptors[idx] = (OSObjectRef) withDescriptors[idx];

    __builtin_memcpy(msg->content, &requestContent, sizeof(requestContent));
    IORPC rpc = { .message = &buf.msg.mach, .reply = &buf.rpl.rpl.mach, .sendSize = sizeof(buf.msg), .replySize = sizeof(buf.rpl) };
    ret = OSMTypeID(IOMemoryDescriptor)->Invoke(rpc);

    if (kIOReturnSuccess == ret) {
        XnuWireView view = {};
        const unsigned char replyTypes[] = {MACH_MSG_PORT_DESCRIPTOR};
        if (!xnu_wire_read(rpl, sizeof(buf.rpl), true, replyTypes, 1, view) ||
            view.descriptorCount != 1 || view.wireSize != sizeof(*rpl) ||
            view.contentOffset != __builtin_offsetof(IOMemoryDescriptor_CreateWithMemoryDescriptors_Rpl_With_Content, content))
            return kIOReturnIPCError;
        __builtin_memcpy(&replyContent, rpl->content, sizeof(replyContent));
    }
    if (kIOReturnSuccess == ret)
    do {
        {
            if (rpl->mach.msgh.msgh_size                  != sizeof(*rpl)) { ret = kIOReturnIPCError; break; };
            if (replyContent.__hdr.msgid                  != IOMemoryDescriptor_CreateWithMemoryDescriptors_ID) { ret = kIOReturnIPCError; break; };
            if (rpl->mach.msgh_body.msgh_descriptor_count != 1) { ret = kIOReturnIPCError; break; };
            if (IOMemoryDescriptor_CreateWithMemoryDescriptors_Rpl_ObjRefs   != replyContent.__hdr.objectRefs) { ret = kIOReturnIPCError; break; };
        }
    }
    while (false);
    if (kIOReturnSuccess == ret)
    {
        *memory = OSDynamicCast(IOMemoryDescriptor, (OSObject *) replyContent.memory);
        if (replyContent.memory && !*memory) ret = kIOReturnBadArgument;
    }


    return (ret);
}

kern_return_t
IOMemoryDescriptor::_CopyState_Invoke(const IORPC _rpc,
        OSMetaClassBase * target,
        _CopyState_Handler func)
{
    const IORPC &rpc = _rpc;
    const unsigned char requestTypes[] = {MACH_MSG_PORT_DESCRIPTOR};
    XnuWireView view = {};
    if (!target || !func || !rpc.message || (reinterpret_cast<uintptr_t>(rpc.message) % 4) ||
        !rpc.reply || (reinterpret_cast<uintptr_t>(rpc.reply) % 4) ||
        rpc.replySize < sizeof(IOMemoryDescriptor__CopyState_Rpl_With_Content) ||
        !xnu_wire_read(rpc.message, rpc.sendSize, false, requestTypes, 1, view) ||
        view.wireSize < sizeof(IOMemoryDescriptor__CopyState_Msg_With_Content) ||
        view.contentOffset != __builtin_offsetof(IOMemoryDescriptor__CopyState_Msg_With_Content, content) ||
        view.header.objectRefs != IOMemoryDescriptor__CopyState_Msg_ObjRefs ||
        view.header.msgid != IOMemoryDescriptor__CopyState_ID || (view.header.flags & kIORPCMessageOneway))
        return kIOReturnIPCError;
    auto *reply = reinterpret_cast<IOMemoryDescriptor__CopyState_Rpl_With_Content *>(rpc.reply);
    IOMemoryDescriptor__CopyState_Rpl_Content replyContent = {};
    kern_return_t ret;
    ret = (*func)(target,
        &replyContent.state);

    if (kIOReturnSuccess != ret) return (ret);

    replyContent.__hdr.msgid = IOMemoryDescriptor__CopyState_ID;
    replyContent.__hdr.flags = kIORPCMessageOneway;
    reply->mach.msgh.msgh_id   = kIORPCVersion190615Reply;
    reply->mach.msgh.msgh_size = sizeof(*reply);
    reply->mach.msgh_body.msgh_descriptor_count = 0;
    replyContent.__hdr.objectRefs = IOMemoryDescriptor__CopyState_Rpl_ObjRefs;

    __builtin_memcpy(reply->content, &replyContent, sizeof(replyContent));
    return (ret);
}

kern_return_t
IOMemoryDescriptor::CreateMapping_Invoke(const IORPC _rpc,
        OSMetaClassBase * target,
        CreateMapping_Handler func)
{
    const IORPC &rpc = _rpc;
    const unsigned char requestTypes[] = {MACH_MSG_PORT_DESCRIPTOR};
    XnuWireView view = {};
    if (!target || !func || !rpc.message || (reinterpret_cast<uintptr_t>(rpc.message) % 4) ||
        !rpc.reply || (reinterpret_cast<uintptr_t>(rpc.reply) % 4) ||
        rpc.replySize < sizeof(IOMemoryDescriptor_CreateMapping_Rpl_With_Content) ||
        !xnu_wire_read(rpc.message, rpc.sendSize, false, requestTypes, 1, view) ||
        view.wireSize < sizeof(IOMemoryDescriptor_CreateMapping_Msg_With_Content) ||
        view.contentOffset != __builtin_offsetof(IOMemoryDescriptor_CreateMapping_Msg_With_Content, content) ||
        view.header.objectRefs != IOMemoryDescriptor_CreateMapping_Msg_ObjRefs ||
        view.header.msgid != IOMemoryDescriptor_CreateMapping_ID || (view.header.flags & kIORPCMessageOneway))
        return kIOReturnIPCError;
    const auto *message = reinterpret_cast<const IOMemoryDescriptor_CreateMapping_Msg_With_Content *>(rpc.message);
    IOMemoryDescriptor_CreateMapping_Msg_Content requestContent;
    __builtin_memcpy(&requestContent, message->content, sizeof(requestContent));
    auto *reply = reinterpret_cast<IOMemoryDescriptor_CreateMapping_Rpl_With_Content *>(rpc.reply);
    IOMemoryDescriptor_CreateMapping_Rpl_Content replyContent = {};
    kern_return_t ret;
    IOMemoryMap *resultObject = nullptr;
    ret = (*func)(target,
        MESSAGE_CONTENT(options),
        MESSAGE_CONTENT(address),
        MESSAGE_CONTENT(offset),
        MESSAGE_CONTENT(length),
        MESSAGE_CONTENT(alignment),
        &resultObject);

    if (kIOReturnSuccess != ret) return (ret);

    replyContent.map = (OSObjectRef) resultObject;
    replyContent.__hdr.msgid = IOMemoryDescriptor_CreateMapping_ID;
    replyContent.__hdr.flags = kIORPCMessageOneway;
    reply->mach.msgh.msgh_id   = kIORPCVersion190615Reply;
    reply->mach.msgh.msgh_size = sizeof(*reply);
    reply->mach.msgh_body.msgh_descriptor_count = 1;
    replyContent.__hdr.objectRefs = IOMemoryDescriptor_CreateMapping_Rpl_ObjRefs;
    reply->map__descriptor = {};
    reply->map__descriptor.type = MACH_MSG_PORT_DESCRIPTOR;

    __builtin_memcpy(reply->content, &replyContent, sizeof(replyContent));
    return (ret);
}

kern_return_t
IOMemoryDescriptor::CreateSubMemoryDescriptor_Invoke(const IORPC _rpc,
        CreateSubMemoryDescriptor_Handler func)
{
    const IORPC &rpc = _rpc;
    const unsigned char requestTypes[] = {MACH_MSG_PORT_DESCRIPTOR, MACH_MSG_PORT_DESCRIPTOR};
    XnuWireView view = {};
    if (!func || !rpc.message || (reinterpret_cast<uintptr_t>(rpc.message) % 4) ||
        !rpc.reply || (reinterpret_cast<uintptr_t>(rpc.reply) % 4) ||
        rpc.replySize < sizeof(IOMemoryDescriptor_CreateSubMemoryDescriptor_Rpl_With_Content) ||
        !xnu_wire_read(rpc.message, rpc.sendSize, false, requestTypes, 2, view) ||
        view.wireSize < sizeof(IOMemoryDescriptor_CreateSubMemoryDescriptor_Msg_With_Content) ||
        view.contentOffset != __builtin_offsetof(IOMemoryDescriptor_CreateSubMemoryDescriptor_Msg_With_Content, content) ||
        view.header.objectRefs != IOMemoryDescriptor_CreateSubMemoryDescriptor_Msg_ObjRefs ||
        view.header.msgid != IOMemoryDescriptor_CreateSubMemoryDescriptor_ID || (view.header.flags & kIORPCMessageOneway))
        return kIOReturnIPCError;
    const auto *message = reinterpret_cast<const IOMemoryDescriptor_CreateSubMemoryDescriptor_Msg_With_Content *>(rpc.message);
    IOMemoryDescriptor_CreateSubMemoryDescriptor_Msg_Content requestContent;
    __builtin_memcpy(&requestContent, message->content, sizeof(requestContent));
    auto *reply = reinterpret_cast<IOMemoryDescriptor_CreateSubMemoryDescriptor_Rpl_With_Content *>(rpc.reply);
    IOMemoryDescriptor_CreateSubMemoryDescriptor_Rpl_Content replyContent = {};
    kern_return_t ret;
    IOMemoryDescriptor * ofDescriptor;
    ofDescriptor = OSDynamicCast(IOMemoryDescriptor, (OSObject *) MESSAGE_CONTENT(ofDescriptor));
    if (!ofDescriptor && MESSAGE_CONTENT(ofDescriptor)) return (kIOReturnBadArgument);

    IOMemoryDescriptor *resultObject = nullptr;
    ret = (*func)(        MESSAGE_CONTENT(memoryDescriptorCreateOptions),
        MESSAGE_CONTENT(offset),
        MESSAGE_CONTENT(length),
        ofDescriptor,
        &resultObject);

    if (kIOReturnSuccess != ret) return (ret);

    replyContent.memory = (OSObjectRef) resultObject;
    replyContent.__hdr.msgid = IOMemoryDescriptor_CreateSubMemoryDescriptor_ID;
    replyContent.__hdr.flags = kIORPCMessageOneway;
    reply->mach.msgh.msgh_id   = kIORPCVersion190615Reply;
    reply->mach.msgh.msgh_size = sizeof(*reply);
    reply->mach.msgh_body.msgh_descriptor_count = 1;
    replyContent.__hdr.objectRefs = IOMemoryDescriptor_CreateSubMemoryDescriptor_Rpl_ObjRefs;
    reply->memory__descriptor = {};
    reply->memory__descriptor.type = MACH_MSG_PORT_DESCRIPTOR;

    __builtin_memcpy(reply->content, &replyContent, sizeof(replyContent));
    return (ret);
}

kern_return_t
IOMemoryDescriptor::CreateWithMemoryDescriptors_Invoke(const IORPC _rpc,
        CreateWithMemoryDescriptors_Handler func)
{
    const IORPC &rpc = _rpc;
    const unsigned char requestTypes[] = {MACH_MSG_PORT_DESCRIPTOR, MACH_MSG_PORT_DESCRIPTOR, MACH_MSG_PORT_DESCRIPTOR, MACH_MSG_PORT_DESCRIPTOR, MACH_MSG_PORT_DESCRIPTOR, MACH_MSG_PORT_DESCRIPTOR, MACH_MSG_PORT_DESCRIPTOR, MACH_MSG_PORT_DESCRIPTOR, MACH_MSG_PORT_DESCRIPTOR, MACH_MSG_PORT_DESCRIPTOR, MACH_MSG_PORT_DESCRIPTOR, MACH_MSG_PORT_DESCRIPTOR, MACH_MSG_PORT_DESCRIPTOR, MACH_MSG_PORT_DESCRIPTOR, MACH_MSG_PORT_DESCRIPTOR, MACH_MSG_PORT_DESCRIPTOR, MACH_MSG_PORT_DESCRIPTOR, MACH_MSG_PORT_DESCRIPTOR, MACH_MSG_PORT_DESCRIPTOR, MACH_MSG_PORT_DESCRIPTOR, MACH_MSG_PORT_DESCRIPTOR, MACH_MSG_PORT_DESCRIPTOR, MACH_MSG_PORT_DESCRIPTOR, MACH_MSG_PORT_DESCRIPTOR, MACH_MSG_PORT_DESCRIPTOR, MACH_MSG_PORT_DESCRIPTOR, MACH_MSG_PORT_DESCRIPTOR, MACH_MSG_PORT_DESCRIPTOR, MACH_MSG_PORT_DESCRIPTOR, MACH_MSG_PORT_DESCRIPTOR, MACH_MSG_PORT_DESCRIPTOR, MACH_MSG_PORT_DESCRIPTOR, MACH_MSG_PORT_DESCRIPTOR};
    XnuWireView view = {};
    if (!func || !rpc.message || (reinterpret_cast<uintptr_t>(rpc.message) % 4) ||
        !rpc.reply || (reinterpret_cast<uintptr_t>(rpc.reply) % 4) ||
        rpc.replySize < sizeof(IOMemoryDescriptor_CreateWithMemoryDescriptors_Rpl_With_Content) ||
        !xnu_wire_read(rpc.message, rpc.sendSize, false, requestTypes, 33, view) ||
        view.wireSize < sizeof(IOMemoryDescriptor_CreateWithMemoryDescriptors_Msg_With_Content) ||
        view.contentOffset != __builtin_offsetof(IOMemoryDescriptor_CreateWithMemoryDescriptors_Msg_With_Content, content) ||
        view.header.objectRefs != IOMemoryDescriptor_CreateWithMemoryDescriptors_Msg_ObjRefs ||
        view.header.msgid != IOMemoryDescriptor_CreateWithMemoryDescriptors_ID || (view.header.flags & kIORPCMessageOneway))
        return kIOReturnIPCError;
    const auto *message = reinterpret_cast<const IOMemoryDescriptor_CreateWithMemoryDescriptors_Msg_With_Content *>(rpc.message);
    IOMemoryDescriptor_CreateWithMemoryDescriptors_Msg_Content requestContent;
    __builtin_memcpy(&requestContent, message->content, sizeof(requestContent));
    auto *reply = reinterpret_cast<IOMemoryDescriptor_CreateWithMemoryDescriptors_Rpl_With_Content *>(rpc.reply);
    IOMemoryDescriptor_CreateWithMemoryDescriptors_Rpl_Content replyContent = {};
    kern_return_t ret;
    const uint32_t withDescriptorsCount = requestContent.withDescriptorsCount;
    if (!xnu_array_count(withDescriptorsCount)) return withDescriptorsCount>xnu_array_max?kIOReturnOverrun:kIOReturnBadArgument;
    IOMemoryDescriptor *withDescriptors[32] = {};
    for (uint32_t idx=0;idx<withDescriptorsCount;++idx) {
        auto *object = (OSObject *)requestContent.__withDescriptors[idx];
        if (!object) return kIOReturnBadArgument;
        withDescriptors[idx] = OSDynamicCast(IOMemoryDescriptor,object);
        if (!withDescriptors[idx]) return kIOReturnBadArgument;
    }
    IOMemoryDescriptor *resultObject = nullptr;
    ret = (*func)(        MESSAGE_CONTENT(memoryDescriptorCreateOptions),
        withDescriptorsCount,
        withDescriptors,
        &resultObject);

    if (kIOReturnSuccess != ret) return (ret);

    replyContent.memory = (OSObjectRef) resultObject;
    replyContent.__hdr.msgid = IOMemoryDescriptor_CreateWithMemoryDescriptors_ID;
    replyContent.__hdr.flags = kIORPCMessageOneway;
    reply->mach.msgh.msgh_id   = kIORPCVersion190615Reply;
    reply->mach.msgh.msgh_size = sizeof(*reply);
    reply->mach.msgh_body.msgh_descriptor_count = 1;
    replyContent.__hdr.objectRefs = IOMemoryDescriptor_CreateWithMemoryDescriptors_Rpl_ObjRefs;
    reply->memory__descriptor = {};
    reply->memory__descriptor.type = MACH_MSG_PORT_DESCRIPTOR;

    __builtin_memcpy(reply->content, &replyContent, sizeof(replyContent));
    return (ret);
}



