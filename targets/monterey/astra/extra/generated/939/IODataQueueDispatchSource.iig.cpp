/* iig(DriverKit-440 portable Jan  9 2026 10:49:41) generated from IODataQueueDispatchSource.iig */

#undef	IIG_IMPLEMENTATION
#define	IIG_IMPLEMENTATION 	IODataQueueDispatchSource.iig

#if KERNEL
#include <libkern/c++/OSString.h>
#else
#include <DriverKit/DriverKit.h>
#endif /* KERNEL */
#include <DriverKit/IOReturn.h>
#include <DriverKit/IODataQueueDispatchSource.h>



#if KERNEL
#include "wire.h"
#endif

#if __has_builtin(__builtin_load_member_function_pointer)
#define SimpleMemberFunctionCast(cfnty, self, func) (cfnty)__builtin_load_member_function_pointer(self, func)
#else
#define SimpleMemberFunctionCast(cfnty, self, func) ({ union { typeof(func) memfun; cfnty cfun; } pair; pair.memfun = func; pair.cfun; })
#endif


struct IODataQueueDispatchSource_Create_Msg_Content
{
    IORPCMessage __hdr;
    OSObjectRef  __object;
    OSObjectRef  queue;
    uint64_t  queueByteCount;
};
#pragma pack(4)
struct IODataQueueDispatchSource_Create_Msg
{
    IORPCMessageMach           mach;
    mach_msg_port_descriptor_t __object__descriptor;
    mach_msg_port_descriptor_t queue__descriptor;
};
struct IODataQueueDispatchSource_Create_Msg_With_Content
{
    IORPCMessageMach           mach;
    mach_msg_port_descriptor_t __object__descriptor;
    mach_msg_port_descriptor_t queue__descriptor;
    unsigned char content[sizeof(IODataQueueDispatchSource_Create_Msg_Content)];
};
#pragma pack()
#define IODataQueueDispatchSource_Create_Msg_ObjRefs (2)

struct IODataQueueDispatchSource_Create_Rpl_Content
{
    IORPCMessage __hdr;
    OSObjectRef  source;
};
#pragma pack(4)
struct IODataQueueDispatchSource_Create_Rpl
{
    IORPCMessageMach           mach;
    mach_msg_port_descriptor_t source__descriptor;
};
struct IODataQueueDispatchSource_Create_Rpl_With_Content
{
    IORPCMessageMach           mach;
    mach_msg_port_descriptor_t source__descriptor;
    unsigned char content[sizeof(IODataQueueDispatchSource_Create_Rpl_Content)];
};
#pragma pack()
#define IODataQueueDispatchSource_Create_Rpl_ObjRefs (1)


typedef union
{
    const IORPC rpc;
    struct
    {
        const struct IODataQueueDispatchSource_Create_Msg_With_Content * message;
        struct IODataQueueDispatchSource_Create_Rpl_With_Content       * reply;
        uint32_t sendSize;
        uint32_t replySize;
    };
} IODataQueueDispatchSource_Create_Invocation;
struct IODataQueueDispatchSource_SetDataAvailableHandler_Msg_Content
{
    IORPCMessage __hdr;
    OSObjectRef  __object;
    OSObjectRef  action;
};
#pragma pack(4)
struct IODataQueueDispatchSource_SetDataAvailableHandler_Msg
{
    IORPCMessageMach           mach;
    mach_msg_port_descriptor_t __object__descriptor;
    mach_msg_port_descriptor_t action__descriptor;
};
struct IODataQueueDispatchSource_SetDataAvailableHandler_Msg_With_Content
{
    IORPCMessageMach           mach;
    mach_msg_port_descriptor_t __object__descriptor;
    mach_msg_port_descriptor_t action__descriptor;
    unsigned char content[sizeof(IODataQueueDispatchSource_SetDataAvailableHandler_Msg_Content)];
};
#pragma pack()
#define IODataQueueDispatchSource_SetDataAvailableHandler_Msg_ObjRefs (2)

struct IODataQueueDispatchSource_SetDataAvailableHandler_Rpl_Content
{
    IORPCMessage __hdr;
};
#pragma pack(4)
struct IODataQueueDispatchSource_SetDataAvailableHandler_Rpl
{
    IORPCMessageMach           mach;
};
struct IODataQueueDispatchSource_SetDataAvailableHandler_Rpl_With_Content
{
    IORPCMessageMach           mach;
    unsigned char content[sizeof(IODataQueueDispatchSource_SetDataAvailableHandler_Rpl_Content)];
};
#pragma pack()
#define IODataQueueDispatchSource_SetDataAvailableHandler_Rpl_ObjRefs (0)


typedef union
{
    const IORPC rpc;
    struct
    {
        const struct IODataQueueDispatchSource_SetDataAvailableHandler_Msg_With_Content * message;
        struct IODataQueueDispatchSource_SetDataAvailableHandler_Rpl_With_Content       * reply;
        uint32_t sendSize;
        uint32_t replySize;
    };
} IODataQueueDispatchSource_SetDataAvailableHandler_Invocation;
struct IODataQueueDispatchSource_SetDataServicedHandler_Msg_Content
{
    IORPCMessage __hdr;
    OSObjectRef  __object;
    OSObjectRef  action;
};
#pragma pack(4)
struct IODataQueueDispatchSource_SetDataServicedHandler_Msg
{
    IORPCMessageMach           mach;
    mach_msg_port_descriptor_t __object__descriptor;
    mach_msg_port_descriptor_t action__descriptor;
};
struct IODataQueueDispatchSource_SetDataServicedHandler_Msg_With_Content
{
    IORPCMessageMach           mach;
    mach_msg_port_descriptor_t __object__descriptor;
    mach_msg_port_descriptor_t action__descriptor;
    unsigned char content[sizeof(IODataQueueDispatchSource_SetDataServicedHandler_Msg_Content)];
};
#pragma pack()
#define IODataQueueDispatchSource_SetDataServicedHandler_Msg_ObjRefs (2)

struct IODataQueueDispatchSource_SetDataServicedHandler_Rpl_Content
{
    IORPCMessage __hdr;
};
#pragma pack(4)
struct IODataQueueDispatchSource_SetDataServicedHandler_Rpl
{
    IORPCMessageMach           mach;
};
struct IODataQueueDispatchSource_SetDataServicedHandler_Rpl_With_Content
{
    IORPCMessageMach           mach;
    unsigned char content[sizeof(IODataQueueDispatchSource_SetDataServicedHandler_Rpl_Content)];
};
#pragma pack()
#define IODataQueueDispatchSource_SetDataServicedHandler_Rpl_ObjRefs (0)


typedef union
{
    const IORPC rpc;
    struct
    {
        const struct IODataQueueDispatchSource_SetDataServicedHandler_Msg_With_Content * message;
        struct IODataQueueDispatchSource_SetDataServicedHandler_Rpl_With_Content       * reply;
        uint32_t sendSize;
        uint32_t replySize;
    };
} IODataQueueDispatchSource_SetDataServicedHandler_Invocation;
struct IODataQueueDispatchSource_CopyMemory_Msg_Content
{
    IORPCMessage __hdr;
    OSObjectRef  __object;
};
#pragma pack(4)
struct IODataQueueDispatchSource_CopyMemory_Msg
{
    IORPCMessageMach           mach;
    mach_msg_port_descriptor_t __object__descriptor;
};
struct IODataQueueDispatchSource_CopyMemory_Msg_With_Content
{
    IORPCMessageMach           mach;
    mach_msg_port_descriptor_t __object__descriptor;
    unsigned char content[sizeof(IODataQueueDispatchSource_CopyMemory_Msg_Content)];
};
#pragma pack()
#define IODataQueueDispatchSource_CopyMemory_Msg_ObjRefs (1)

struct IODataQueueDispatchSource_CopyMemory_Rpl_Content
{
    IORPCMessage __hdr;
    OSObjectRef  memory;
};
#pragma pack(4)
struct IODataQueueDispatchSource_CopyMemory_Rpl
{
    IORPCMessageMach           mach;
    mach_msg_port_descriptor_t memory__descriptor;
};
struct IODataQueueDispatchSource_CopyMemory_Rpl_With_Content
{
    IORPCMessageMach           mach;
    mach_msg_port_descriptor_t memory__descriptor;
    unsigned char content[sizeof(IODataQueueDispatchSource_CopyMemory_Rpl_Content)];
};
#pragma pack()
#define IODataQueueDispatchSource_CopyMemory_Rpl_ObjRefs (1)


typedef union
{
    const IORPC rpc;
    struct
    {
        const struct IODataQueueDispatchSource_CopyMemory_Msg_With_Content * message;
        struct IODataQueueDispatchSource_CopyMemory_Rpl_With_Content       * reply;
        uint32_t sendSize;
        uint32_t replySize;
    };
} IODataQueueDispatchSource_CopyMemory_Invocation;
struct IODataQueueDispatchSource_CopyDataAvailableHandler_Msg_Content
{
    IORPCMessage __hdr;
    OSObjectRef  __object;
};
#pragma pack(4)
struct IODataQueueDispatchSource_CopyDataAvailableHandler_Msg
{
    IORPCMessageMach           mach;
    mach_msg_port_descriptor_t __object__descriptor;
};
struct IODataQueueDispatchSource_CopyDataAvailableHandler_Msg_With_Content
{
    IORPCMessageMach           mach;
    mach_msg_port_descriptor_t __object__descriptor;
    unsigned char content[sizeof(IODataQueueDispatchSource_CopyDataAvailableHandler_Msg_Content)];
};
#pragma pack()
#define IODataQueueDispatchSource_CopyDataAvailableHandler_Msg_ObjRefs (1)

struct IODataQueueDispatchSource_CopyDataAvailableHandler_Rpl_Content
{
    IORPCMessage __hdr;
    OSObjectRef  action;
};
#pragma pack(4)
struct IODataQueueDispatchSource_CopyDataAvailableHandler_Rpl
{
    IORPCMessageMach           mach;
    mach_msg_port_descriptor_t action__descriptor;
};
struct IODataQueueDispatchSource_CopyDataAvailableHandler_Rpl_With_Content
{
    IORPCMessageMach           mach;
    mach_msg_port_descriptor_t action__descriptor;
    unsigned char content[sizeof(IODataQueueDispatchSource_CopyDataAvailableHandler_Rpl_Content)];
};
#pragma pack()
#define IODataQueueDispatchSource_CopyDataAvailableHandler_Rpl_ObjRefs (1)


typedef union
{
    const IORPC rpc;
    struct
    {
        const struct IODataQueueDispatchSource_CopyDataAvailableHandler_Msg_With_Content * message;
        struct IODataQueueDispatchSource_CopyDataAvailableHandler_Rpl_With_Content       * reply;
        uint32_t sendSize;
        uint32_t replySize;
    };
} IODataQueueDispatchSource_CopyDataAvailableHandler_Invocation;
struct IODataQueueDispatchSource_CopyDataServicedHandler_Msg_Content
{
    IORPCMessage __hdr;
    OSObjectRef  __object;
};
#pragma pack(4)
struct IODataQueueDispatchSource_CopyDataServicedHandler_Msg
{
    IORPCMessageMach           mach;
    mach_msg_port_descriptor_t __object__descriptor;
};
struct IODataQueueDispatchSource_CopyDataServicedHandler_Msg_With_Content
{
    IORPCMessageMach           mach;
    mach_msg_port_descriptor_t __object__descriptor;
    unsigned char content[sizeof(IODataQueueDispatchSource_CopyDataServicedHandler_Msg_Content)];
};
#pragma pack()
#define IODataQueueDispatchSource_CopyDataServicedHandler_Msg_ObjRefs (1)

struct IODataQueueDispatchSource_CopyDataServicedHandler_Rpl_Content
{
    IORPCMessage __hdr;
    OSObjectRef  action;
};
#pragma pack(4)
struct IODataQueueDispatchSource_CopyDataServicedHandler_Rpl
{
    IORPCMessageMach           mach;
    mach_msg_port_descriptor_t action__descriptor;
};
struct IODataQueueDispatchSource_CopyDataServicedHandler_Rpl_With_Content
{
    IORPCMessageMach           mach;
    mach_msg_port_descriptor_t action__descriptor;
    unsigned char content[sizeof(IODataQueueDispatchSource_CopyDataServicedHandler_Rpl_Content)];
};
#pragma pack()
#define IODataQueueDispatchSource_CopyDataServicedHandler_Rpl_ObjRefs (1)


typedef union
{
    const IORPC rpc;
    struct
    {
        const struct IODataQueueDispatchSource_CopyDataServicedHandler_Msg_With_Content * message;
        struct IODataQueueDispatchSource_CopyDataServicedHandler_Rpl_With_Content       * reply;
        uint32_t sendSize;
        uint32_t replySize;
    };
} IODataQueueDispatchSource_CopyDataServicedHandler_Invocation;
struct IODataQueueDispatchSource_DataAvailable_Msg_Content
{
    IORPCMessage __hdr;
    OSObjectRef  __object;
    OSObjectRef  action;
};
#pragma pack(4)
struct IODataQueueDispatchSource_DataAvailable_Msg
{
    IORPCMessageMach           mach;
    mach_msg_port_descriptor_t __object__descriptor;
    mach_msg_port_descriptor_t action__descriptor;
};
struct IODataQueueDispatchSource_DataAvailable_Msg_With_Content
{
    IORPCMessageMach           mach;
    mach_msg_port_descriptor_t __object__descriptor;
    mach_msg_port_descriptor_t action__descriptor;
    unsigned char content[sizeof(IODataQueueDispatchSource_DataAvailable_Msg_Content)];
};
#pragma pack()
#define IODataQueueDispatchSource_DataAvailable_Msg_ObjRefs (2)

struct IODataQueueDispatchSource_DataAvailable_Rpl_Content
{
    IORPCMessage __hdr;
};
#pragma pack(4)
struct IODataQueueDispatchSource_DataAvailable_Rpl
{
    IORPCMessageMach           mach;
};
struct IODataQueueDispatchSource_DataAvailable_Rpl_With_Content
{
    IORPCMessageMach           mach;
    unsigned char content[sizeof(IODataQueueDispatchSource_DataAvailable_Rpl_Content)];
};
#pragma pack()
#define IODataQueueDispatchSource_DataAvailable_Rpl_ObjRefs (0)


typedef union
{
    const IORPC rpc;
    struct
    {
        const struct IODataQueueDispatchSource_DataAvailable_Msg_With_Content * message;
        struct IODataQueueDispatchSource_DataAvailable_Rpl_With_Content       * reply;
        uint32_t sendSize;
        uint32_t replySize;
    };
} IODataQueueDispatchSource_DataAvailable_Invocation;
struct IODataQueueDispatchSource_DataServiced_Msg_Content
{
    IORPCMessage __hdr;
    OSObjectRef  __object;
    OSObjectRef  action;
};
#pragma pack(4)
struct IODataQueueDispatchSource_DataServiced_Msg
{
    IORPCMessageMach           mach;
    mach_msg_port_descriptor_t __object__descriptor;
    mach_msg_port_descriptor_t action__descriptor;
};
struct IODataQueueDispatchSource_DataServiced_Msg_With_Content
{
    IORPCMessageMach           mach;
    mach_msg_port_descriptor_t __object__descriptor;
    mach_msg_port_descriptor_t action__descriptor;
    unsigned char content[sizeof(IODataQueueDispatchSource_DataServiced_Msg_Content)];
};
#pragma pack()
#define IODataQueueDispatchSource_DataServiced_Msg_ObjRefs (2)

struct IODataQueueDispatchSource_DataServiced_Rpl_Content
{
    IORPCMessage __hdr;
};
#pragma pack(4)
struct IODataQueueDispatchSource_DataServiced_Rpl
{
    IORPCMessageMach           mach;
};
struct IODataQueueDispatchSource_DataServiced_Rpl_With_Content
{
    IORPCMessageMach           mach;
    unsigned char content[sizeof(IODataQueueDispatchSource_DataServiced_Rpl_Content)];
};
#pragma pack()
#define IODataQueueDispatchSource_DataServiced_Rpl_ObjRefs (0)


typedef union
{
    const IORPC rpc;
    struct
    {
        const struct IODataQueueDispatchSource_DataServiced_Msg_With_Content * message;
        struct IODataQueueDispatchSource_DataServiced_Rpl_With_Content       * reply;
        uint32_t sendSize;
        uint32_t replySize;
    };
} IODataQueueDispatchSource_DataServiced_Invocation;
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
extern OSMetaClass * gIOServiceMetaClass;
extern OSMetaClass * gIOMemoryMapMetaClass;
#endif /* !KERNEL */

#if KERNEL
OSDefineMetaClassAndStructors(IODataQueueDispatchSource, IODispatchSource);
#endif /* KERNEL */

#if !KERNEL

#define IODataQueueDispatchSource_QueueNames  ""

#define IODataQueueDispatchSource_MethodNames  ""

#define IODataQueueDispatchSourceMetaClass_MethodNames  ""

struct OSClassDescription_IODataQueueDispatchSource_t
{
    OSClassDescription base;
    uint64_t           methodOptions[2 * 0];
    uint64_t           metaMethodOptions[2 * 0];
    char               queueNames[sizeof(IODataQueueDispatchSource_QueueNames)];
    char               methodNames[sizeof(IODataQueueDispatchSource_MethodNames)];
    char               metaMethodNames[sizeof(IODataQueueDispatchSourceMetaClass_MethodNames)];
};

const struct OSClassDescription_IODataQueueDispatchSource_t
OSClassDescription_IODataQueueDispatchSource =
{
    .base =
    {
        .descriptionSize         = sizeof(OSClassDescription_IODataQueueDispatchSource_t),
        .name                    = "IODataQueueDispatchSource",
        .superName               = "IODispatchSource",
        .methodOptionsSize       = 2 * sizeof(uint64_t) * 0,
        .methodOptionsOffset     = __builtin_offsetof(struct OSClassDescription_IODataQueueDispatchSource_t, methodOptions),
        .metaMethodOptionsSize   = 2 * sizeof(uint64_t) * 0,
        .metaMethodOptionsOffset = __builtin_offsetof(struct OSClassDescription_IODataQueueDispatchSource_t, metaMethodOptions),
        .queueNamesSize       = sizeof(IODataQueueDispatchSource_QueueNames),
        .queueNamesOffset     = __builtin_offsetof(struct OSClassDescription_IODataQueueDispatchSource_t, queueNames),
        .methodNamesSize         = sizeof(IODataQueueDispatchSource_MethodNames),
        .methodNamesOffset       = __builtin_offsetof(struct OSClassDescription_IODataQueueDispatchSource_t, methodNames),
        .metaMethodNamesSize     = sizeof(IODataQueueDispatchSourceMetaClass_MethodNames),
        .metaMethodNamesOffset   = __builtin_offsetof(struct OSClassDescription_IODataQueueDispatchSource_t, metaMethodNames),
        .flags                   = 1*kOSClassCanRemote,
        .resv1                   = {0},
    },
    .methodOptions =
    {
    },
    .metaMethodOptions =
    {
    },
    .queueNames      = IODataQueueDispatchSource_QueueNames,
    .methodNames     = IODataQueueDispatchSource_MethodNames,
    .metaMethodNames = IODataQueueDispatchSourceMetaClass_MethodNames,
};

OSMetaClass * gIODataQueueDispatchSourceMetaClass;

static kern_return_t
IODataQueueDispatchSource_New(OSMetaClass * instance);

const OSClassLoadInformation
IODataQueueDispatchSource_Class = 
{
    .description       = &OSClassDescription_IODataQueueDispatchSource.base,
    .metaPointer       = &gIODataQueueDispatchSourceMetaClass,
    .version           = 1,
    .instanceSize      = sizeof(IODataQueueDispatchSource),

    .resv2             = {0},

    .New               = &IODataQueueDispatchSource_New,
    .resv3             = {0},

};

extern const void * const
gIODataQueueDispatchSource_Declaration;
const void * const
gIODataQueueDispatchSource_Declaration
__attribute__((used,visibility("hidden"),section("__DATA_CONST,__osclassinfo,regular,no_dead_strip"),no_sanitize("address")))
    = &IODataQueueDispatchSource_Class;

static kern_return_t
IODataQueueDispatchSource_New(OSMetaClass * instance)
{
    if (!new(instance) IODataQueueDispatchSourceMetaClass) return (kIOReturnNoMemory);
    return (kIOReturnSuccess);
}

kern_return_t
IODataQueueDispatchSourceMetaClass::New(OSObject * instance)
{
    if (!new(instance) IODataQueueDispatchSource) return (kIOReturnNoMemory);
    return (kIOReturnSuccess);
}

#endif /* !KERNEL */

#if !KERNEL
#error Kernel-only experimental implementation
#endif
static_assert(sizeof(IODataQueueDispatchSource_Create_Msg_With_Content) == 116, "wire layout");
static_assert(alignof(IODataQueueDispatchSource_Create_Msg_With_Content) == 4, "wire layout");
static_assert(__builtin_offsetof(IODataQueueDispatchSource_Create_Msg_With_Content,content) == 68, "wire layout");
static_assert(sizeof(IODataQueueDispatchSource_Create_Rpl_With_Content) == 84, "wire layout");
static_assert(alignof(IODataQueueDispatchSource_Create_Rpl_With_Content) == 4, "wire layout");
static_assert(__builtin_offsetof(IODataQueueDispatchSource_Create_Rpl_With_Content,content) == 52, "wire layout");
static_assert(sizeof(IODataQueueDispatchSource_SetDataAvailableHandler_Msg_With_Content) == 108, "wire layout");
static_assert(alignof(IODataQueueDispatchSource_SetDataAvailableHandler_Msg_With_Content) == 4, "wire layout");
static_assert(__builtin_offsetof(IODataQueueDispatchSource_SetDataAvailableHandler_Msg_With_Content,content) == 68, "wire layout");
static_assert(sizeof(IODataQueueDispatchSource_SetDataAvailableHandler_Rpl_With_Content) == 60, "wire layout");
static_assert(alignof(IODataQueueDispatchSource_SetDataAvailableHandler_Rpl_With_Content) == 4, "wire layout");
static_assert(__builtin_offsetof(IODataQueueDispatchSource_SetDataAvailableHandler_Rpl_With_Content,content) == 36, "wire layout");
static_assert(sizeof(IODataQueueDispatchSource_SetDataServicedHandler_Msg_With_Content) == 108, "wire layout");
static_assert(alignof(IODataQueueDispatchSource_SetDataServicedHandler_Msg_With_Content) == 4, "wire layout");
static_assert(__builtin_offsetof(IODataQueueDispatchSource_SetDataServicedHandler_Msg_With_Content,content) == 68, "wire layout");
static_assert(sizeof(IODataQueueDispatchSource_SetDataServicedHandler_Rpl_With_Content) == 60, "wire layout");
static_assert(alignof(IODataQueueDispatchSource_SetDataServicedHandler_Rpl_With_Content) == 4, "wire layout");
static_assert(__builtin_offsetof(IODataQueueDispatchSource_SetDataServicedHandler_Rpl_With_Content,content) == 36, "wire layout");
static_assert(sizeof(IODataQueueDispatchSource_CopyMemory_Msg_With_Content) == 84, "wire layout");
static_assert(alignof(IODataQueueDispatchSource_CopyMemory_Msg_With_Content) == 4, "wire layout");
static_assert(__builtin_offsetof(IODataQueueDispatchSource_CopyMemory_Msg_With_Content,content) == 52, "wire layout");
static_assert(sizeof(IODataQueueDispatchSource_CopyMemory_Rpl_With_Content) == 84, "wire layout");
static_assert(alignof(IODataQueueDispatchSource_CopyMemory_Rpl_With_Content) == 4, "wire layout");
static_assert(__builtin_offsetof(IODataQueueDispatchSource_CopyMemory_Rpl_With_Content,content) == 52, "wire layout");
static_assert(sizeof(IODataQueueDispatchSource_CopyDataAvailableHandler_Msg_With_Content) == 84, "wire layout");
static_assert(alignof(IODataQueueDispatchSource_CopyDataAvailableHandler_Msg_With_Content) == 4, "wire layout");
static_assert(__builtin_offsetof(IODataQueueDispatchSource_CopyDataAvailableHandler_Msg_With_Content,content) == 52, "wire layout");
static_assert(sizeof(IODataQueueDispatchSource_CopyDataAvailableHandler_Rpl_With_Content) == 84, "wire layout");
static_assert(alignof(IODataQueueDispatchSource_CopyDataAvailableHandler_Rpl_With_Content) == 4, "wire layout");
static_assert(__builtin_offsetof(IODataQueueDispatchSource_CopyDataAvailableHandler_Rpl_With_Content,content) == 52, "wire layout");
static_assert(sizeof(IODataQueueDispatchSource_CopyDataServicedHandler_Msg_With_Content) == 84, "wire layout");
static_assert(alignof(IODataQueueDispatchSource_CopyDataServicedHandler_Msg_With_Content) == 4, "wire layout");
static_assert(__builtin_offsetof(IODataQueueDispatchSource_CopyDataServicedHandler_Msg_With_Content,content) == 52, "wire layout");
static_assert(sizeof(IODataQueueDispatchSource_CopyDataServicedHandler_Rpl_With_Content) == 84, "wire layout");
static_assert(alignof(IODataQueueDispatchSource_CopyDataServicedHandler_Rpl_With_Content) == 4, "wire layout");
static_assert(__builtin_offsetof(IODataQueueDispatchSource_CopyDataServicedHandler_Rpl_With_Content,content) == 52, "wire layout");
static_assert(sizeof(IODataQueueDispatchSource_DataAvailable_Msg_With_Content) == 108, "wire layout");
static_assert(alignof(IODataQueueDispatchSource_DataAvailable_Msg_With_Content) == 4, "wire layout");
static_assert(__builtin_offsetof(IODataQueueDispatchSource_DataAvailable_Msg_With_Content,content) == 68, "wire layout");
static_assert(sizeof(IODataQueueDispatchSource_DataAvailable_Rpl_With_Content) == 60, "wire layout");
static_assert(alignof(IODataQueueDispatchSource_DataAvailable_Rpl_With_Content) == 4, "wire layout");
static_assert(__builtin_offsetof(IODataQueueDispatchSource_DataAvailable_Rpl_With_Content,content) == 36, "wire layout");
static_assert(sizeof(IODataQueueDispatchSource_DataServiced_Msg_With_Content) == 108, "wire layout");
static_assert(alignof(IODataQueueDispatchSource_DataServiced_Msg_With_Content) == 4, "wire layout");
static_assert(__builtin_offsetof(IODataQueueDispatchSource_DataServiced_Msg_With_Content,content) == 68, "wire layout");
static_assert(sizeof(IODataQueueDispatchSource_DataServiced_Rpl_With_Content) == 60, "wire layout");
static_assert(alignof(IODataQueueDispatchSource_DataServiced_Rpl_With_Content) == 4, "wire layout");
static_assert(__builtin_offsetof(IODataQueueDispatchSource_DataServiced_Rpl_With_Content,content) == 36, "wire layout");
#define MESSAGE_CONTENT(__field) (requestContent.__field)

kern_return_t
IODataQueueDispatchSource::Dispatch(const IORPC rpc)
{
    return _Dispatch(this, rpc);
}

kern_return_t
IODataQueueDispatchSource::_Dispatch(IODataQueueDispatchSource * self, const IORPC rpc)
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
        case IODataQueueDispatchSource_SetDataAvailableHandler_ID:
        {
            ret = IODataQueueDispatchSource::SetDataAvailableHandler_Invoke(rpc, self, +[](OSMetaClassBase *target, OSAction * action) -> kern_return_t { return static_cast<IODataQueueDispatchSource *>(target)->SetDataAvailableHandler_Impl(action); });
            break;
        }
#endif /* !KERNEL */
#if KERNEL
        case IODataQueueDispatchSource_SetDataServicedHandler_ID:
        {
            ret = IODataQueueDispatchSource::SetDataServicedHandler_Invoke(rpc, self, +[](OSMetaClassBase *target, OSAction * action) -> kern_return_t { return static_cast<IODataQueueDispatchSource *>(target)->SetDataServicedHandler_Impl(action); });
            break;
        }
#endif /* !KERNEL */
        case IODispatchSource_SetEnableWithCompletion_ID:
        {
            ret = IODispatchSource::SetEnableWithCompletion_Invoke(rpc, self, +[](OSMetaClassBase *target, bool enable, IODispatchSourceCancelHandler handler) -> kern_return_t { return static_cast<IODataQueueDispatchSource *>(target)->SetEnableWithCompletion_Impl(enable, handler); });
            break;
        }
        case IODispatchSource_Cancel_ID:
        {
            ret = IODispatchSource::Cancel_Invoke(rpc, self, +[](OSMetaClassBase *target, IODispatchSourceCancelHandler handler) -> kern_return_t { return static_cast<IODataQueueDispatchSource *>(target)->Cancel_Impl(handler); });
            break;
        }
#if KERNEL
        case IODataQueueDispatchSource_CopyMemory_ID:
        {
            ret = IODataQueueDispatchSource::CopyMemory_Invoke(rpc, self, +[](OSMetaClassBase *target, IOMemoryDescriptor ** memory) -> kern_return_t { return static_cast<IODataQueueDispatchSource *>(target)->CopyMemory_Impl(memory); });
            break;
        }
#endif /* !KERNEL */
#if KERNEL
        case IODataQueueDispatchSource_CopyDataAvailableHandler_ID:
        {
            ret = IODataQueueDispatchSource::CopyDataAvailableHandler_Invoke(rpc, self, +[](OSMetaClassBase *target, OSAction ** action) -> kern_return_t { return static_cast<IODataQueueDispatchSource *>(target)->CopyDataAvailableHandler_Impl(action); });
            break;
        }
#endif /* !KERNEL */
#if KERNEL
        case IODataQueueDispatchSource_CopyDataServicedHandler_ID:
        {
            ret = IODataQueueDispatchSource::CopyDataServicedHandler_Invoke(rpc, self, +[](OSMetaClassBase *target, OSAction ** action) -> kern_return_t { return static_cast<IODataQueueDispatchSource *>(target)->CopyDataServicedHandler_Impl(action); });
            break;
        }
#endif /* !KERNEL */
        case IODispatchSource_CheckForWork_ID:
        {
            ret = IODispatchSource::CheckForWork_Invoke(rpc, self, +[](OSMetaClassBase *target, const IORPC rpc, bool synchronous) -> kern_return_t { return static_cast<IODataQueueDispatchSource *>(target)->CheckForWork_Impl(rpc, synchronous); });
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
IODataQueueDispatchSource::MetaClass::Dispatch(const IORPC rpc)
{
#else /* KERNEL */
kern_return_t
IODataQueueDispatchSourceMetaClass::Dispatch(const IORPC rpc)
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
        case IODataQueueDispatchSource_Create_ID:
            ret = IODataQueueDispatchSource::Create_Invoke(rpc, &IODataQueueDispatchSource::Create_Impl);
            break;
#endif /* !KERNEL */

        default:
            ret = OSMetaClassBase::Dispatch(rpc);
            break;
    }

    return (ret);
}

kern_return_t
IODataQueueDispatchSource::Create(
        uint64_t queueByteCount,
        IODispatchQueue * queue,
        IODataQueueDispatchSource ** source)
{
    kern_return_t ret;
    union
    {
        IODataQueueDispatchSource_Create_Msg_With_Content msg;
        struct
        {
            IODataQueueDispatchSource_Create_Rpl_With_Content rpl;
            mach_msg_max_trailer_t trailer;
        } rpl;
    } buf;
    struct IODataQueueDispatchSource_Create_Msg_With_Content * msg = &buf.msg;
    struct IODataQueueDispatchSource_Create_Rpl_With_Content * rpl = &buf.rpl.rpl;

    IODataQueueDispatchSource_Create_Msg_Content requestContent = {};
    IODataQueueDispatchSource_Create_Rpl_Content replyContent = {};
    memset(msg, 0, sizeof(*msg));
    msg->mach.msgh.msgh_id   = kIORPCVersion190615;
    msg->mach.msgh.msgh_size = sizeof(*msg);
    requestContent.__hdr.flags = 0*kIORPCMessageOneway
                             | 0*kIORPCMessageSimpleReply
                             | 0*kIORPCMessageLocalHost
                             | 0*kIORPCMessageOnqueue;
    requestContent.__hdr.msgid = IODataQueueDispatchSource_Create_ID;
    requestContent.__object = (OSObjectRef) OSTypeID(IODataQueueDispatchSource);
    requestContent.__hdr.objectRefs = IODataQueueDispatchSource_Create_Msg_ObjRefs;
    msg->mach.msgh_body.msgh_descriptor_count = 2;

    msg->__object__descriptor.type = MACH_MSG_PORT_DESCRIPTOR;

    requestContent.queueByteCount = queueByteCount;

    msg->queue__descriptor.type = MACH_MSG_PORT_DESCRIPTOR;
    requestContent.queue = (OSObjectRef) queue;

    __builtin_memcpy(msg->content, &requestContent, sizeof(requestContent));
    IORPC rpc = { .message = &buf.msg.mach, .reply = &buf.rpl.rpl.mach, .sendSize = sizeof(buf.msg), .replySize = sizeof(buf.rpl) };
    ret = OSMTypeID(IODataQueueDispatchSource)->Invoke(rpc);

    if (kIOReturnSuccess == ret) {
        XnuWireView view = {};
        const unsigned char replyTypes[] = {MACH_MSG_PORT_DESCRIPTOR};
        if (!xnu_wire_read(rpl, sizeof(buf.rpl), true, replyTypes, 1, view) ||
            view.descriptorCount != 1 || view.wireSize != sizeof(*rpl) ||
            view.contentOffset != __builtin_offsetof(IODataQueueDispatchSource_Create_Rpl_With_Content, content))
            return kIOReturnIPCError;
        __builtin_memcpy(&replyContent, rpl->content, sizeof(replyContent));
    }
    if (kIOReturnSuccess == ret)
    do {
        {
            if (rpl->mach.msgh.msgh_size                  != sizeof(*rpl)) { ret = kIOReturnIPCError; break; };
            if (replyContent.__hdr.msgid                  != IODataQueueDispatchSource_Create_ID) { ret = kIOReturnIPCError; break; };
            if (rpl->mach.msgh_body.msgh_descriptor_count != 1) { ret = kIOReturnIPCError; break; };
            if (IODataQueueDispatchSource_Create_Rpl_ObjRefs   != replyContent.__hdr.objectRefs) { ret = kIOReturnIPCError; break; };
        }
    }
    while (false);
    if (kIOReturnSuccess == ret)
    {
        *source = OSDynamicCast(IODataQueueDispatchSource, (OSObject *) replyContent.source);
        if (replyContent.source && !*source) ret = kIOReturnBadArgument;
    }


    return (ret);
}

kern_return_t
IODataQueueDispatchSource::SetDataAvailableHandler(
        OSAction * action,
        OSDispatchMethod supermethod)
{
    kern_return_t ret;
    union
    {
        IODataQueueDispatchSource_SetDataAvailableHandler_Msg_With_Content msg;
        struct
        {
            IODataQueueDispatchSource_SetDataAvailableHandler_Rpl_With_Content rpl;
            mach_msg_max_trailer_t trailer;
        } rpl;
    } buf;
    struct IODataQueueDispatchSource_SetDataAvailableHandler_Msg_With_Content * msg = &buf.msg;
    struct IODataQueueDispatchSource_SetDataAvailableHandler_Rpl_With_Content * rpl = &buf.rpl.rpl;

    IODataQueueDispatchSource_SetDataAvailableHandler_Msg_Content requestContent = {};
    IODataQueueDispatchSource_SetDataAvailableHandler_Rpl_Content replyContent = {};
    memset(msg, 0, sizeof(*msg));
    msg->mach.msgh.msgh_id   = kIORPCVersion190615;
    msg->mach.msgh.msgh_size = sizeof(*msg);
    requestContent.__hdr.flags = 0*kIORPCMessageOneway
                             | 1*kIORPCMessageSimpleReply
                             | 0*kIORPCMessageLocalHost
                             | 0*kIORPCMessageOnqueue;
    requestContent.__hdr.msgid = IODataQueueDispatchSource_SetDataAvailableHandler_ID;
    requestContent.__object = (OSObjectRef) this;
    requestContent.__hdr.objectRefs = IODataQueueDispatchSource_SetDataAvailableHandler_Msg_ObjRefs;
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
            view.contentOffset != __builtin_offsetof(IODataQueueDispatchSource_SetDataAvailableHandler_Rpl_With_Content, content))
            return kIOReturnIPCError;
        __builtin_memcpy(&replyContent, rpl->content, sizeof(replyContent));
    }
    if (kIOReturnSuccess == ret)
    do {
        {
            if (rpl->mach.msgh.msgh_size                  != sizeof(*rpl)) { ret = kIOReturnIPCError; break; };
            if (replyContent.__hdr.msgid                  != IODataQueueDispatchSource_SetDataAvailableHandler_ID) { ret = kIOReturnIPCError; break; };
            if (rpl->mach.msgh_body.msgh_descriptor_count != 0) { ret = kIOReturnIPCError; break; };
            if (IODataQueueDispatchSource_SetDataAvailableHandler_Rpl_ObjRefs   != replyContent.__hdr.objectRefs) { ret = kIOReturnIPCError; break; };
        }
    }
    while (false);
    if (kIOReturnSuccess == ret)
    {
    }


    return (ret);
}

kern_return_t
IODataQueueDispatchSource::SetDataServicedHandler(
        OSAction * action,
        OSDispatchMethod supermethod)
{
    kern_return_t ret;
    union
    {
        IODataQueueDispatchSource_SetDataServicedHandler_Msg_With_Content msg;
        struct
        {
            IODataQueueDispatchSource_SetDataServicedHandler_Rpl_With_Content rpl;
            mach_msg_max_trailer_t trailer;
        } rpl;
    } buf;
    struct IODataQueueDispatchSource_SetDataServicedHandler_Msg_With_Content * msg = &buf.msg;
    struct IODataQueueDispatchSource_SetDataServicedHandler_Rpl_With_Content * rpl = &buf.rpl.rpl;

    IODataQueueDispatchSource_SetDataServicedHandler_Msg_Content requestContent = {};
    IODataQueueDispatchSource_SetDataServicedHandler_Rpl_Content replyContent = {};
    memset(msg, 0, sizeof(*msg));
    msg->mach.msgh.msgh_id   = kIORPCVersion190615;
    msg->mach.msgh.msgh_size = sizeof(*msg);
    requestContent.__hdr.flags = 0*kIORPCMessageOneway
                             | 1*kIORPCMessageSimpleReply
                             | 0*kIORPCMessageLocalHost
                             | 0*kIORPCMessageOnqueue;
    requestContent.__hdr.msgid = IODataQueueDispatchSource_SetDataServicedHandler_ID;
    requestContent.__object = (OSObjectRef) this;
    requestContent.__hdr.objectRefs = IODataQueueDispatchSource_SetDataServicedHandler_Msg_ObjRefs;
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
            view.contentOffset != __builtin_offsetof(IODataQueueDispatchSource_SetDataServicedHandler_Rpl_With_Content, content))
            return kIOReturnIPCError;
        __builtin_memcpy(&replyContent, rpl->content, sizeof(replyContent));
    }
    if (kIOReturnSuccess == ret)
    do {
        {
            if (rpl->mach.msgh.msgh_size                  != sizeof(*rpl)) { ret = kIOReturnIPCError; break; };
            if (replyContent.__hdr.msgid                  != IODataQueueDispatchSource_SetDataServicedHandler_ID) { ret = kIOReturnIPCError; break; };
            if (rpl->mach.msgh_body.msgh_descriptor_count != 0) { ret = kIOReturnIPCError; break; };
            if (IODataQueueDispatchSource_SetDataServicedHandler_Rpl_ObjRefs   != replyContent.__hdr.objectRefs) { ret = kIOReturnIPCError; break; };
        }
    }
    while (false);
    if (kIOReturnSuccess == ret)
    {
    }


    return (ret);
}

kern_return_t
IODataQueueDispatchSource::CopyMemory(
        IOMemoryDescriptor ** memory,
        OSDispatchMethod supermethod)
{
    kern_return_t ret;
    union
    {
        IODataQueueDispatchSource_CopyMemory_Msg_With_Content msg;
        struct
        {
            IODataQueueDispatchSource_CopyMemory_Rpl_With_Content rpl;
            mach_msg_max_trailer_t trailer;
        } rpl;
    } buf;
    struct IODataQueueDispatchSource_CopyMemory_Msg_With_Content * msg = &buf.msg;
    struct IODataQueueDispatchSource_CopyMemory_Rpl_With_Content * rpl = &buf.rpl.rpl;

    IODataQueueDispatchSource_CopyMemory_Msg_Content requestContent = {};
    IODataQueueDispatchSource_CopyMemory_Rpl_Content replyContent = {};
    memset(msg, 0, sizeof(*msg));
    msg->mach.msgh.msgh_id   = kIORPCVersion190615;
    msg->mach.msgh.msgh_size = sizeof(*msg);
    requestContent.__hdr.flags = 0*kIORPCMessageOneway
                             | 0*kIORPCMessageSimpleReply
                             | 0*kIORPCMessageLocalHost
                             | 0*kIORPCMessageOnqueue;
    requestContent.__hdr.msgid = IODataQueueDispatchSource_CopyMemory_ID;
    requestContent.__object = (OSObjectRef) this;
    requestContent.__hdr.objectRefs = IODataQueueDispatchSource_CopyMemory_Msg_ObjRefs;
    msg->mach.msgh_body.msgh_descriptor_count = 1;

    msg->__object__descriptor.type = MACH_MSG_PORT_DESCRIPTOR;

    __builtin_memcpy(msg->content, &requestContent, sizeof(requestContent));
    IORPC rpc = { .message = &buf.msg.mach, .reply = &buf.rpl.rpl.mach, .sendSize = sizeof(buf.msg), .replySize = sizeof(buf.rpl) };
    if (supermethod) ret = supermethod((OSObject *)this, rpc);
    else             ret = ((OSObject *)this)->Invoke(rpc);

    if (kIOReturnSuccess == ret) {
        XnuWireView view = {};
        const unsigned char replyTypes[] = {MACH_MSG_PORT_DESCRIPTOR};
        if (!xnu_wire_read(rpl, sizeof(buf.rpl), true, replyTypes, 1, view) ||
            view.descriptorCount != 1 || view.wireSize != sizeof(*rpl) ||
            view.contentOffset != __builtin_offsetof(IODataQueueDispatchSource_CopyMemory_Rpl_With_Content, content))
            return kIOReturnIPCError;
        __builtin_memcpy(&replyContent, rpl->content, sizeof(replyContent));
    }
    if (kIOReturnSuccess == ret)
    do {
        {
            if (rpl->mach.msgh.msgh_size                  != sizeof(*rpl)) { ret = kIOReturnIPCError; break; };
            if (replyContent.__hdr.msgid                  != IODataQueueDispatchSource_CopyMemory_ID) { ret = kIOReturnIPCError; break; };
            if (rpl->mach.msgh_body.msgh_descriptor_count != 1) { ret = kIOReturnIPCError; break; };
            if (IODataQueueDispatchSource_CopyMemory_Rpl_ObjRefs   != replyContent.__hdr.objectRefs) { ret = kIOReturnIPCError; break; };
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
IODataQueueDispatchSource::CopyDataAvailableHandler(
        OSAction ** action,
        OSDispatchMethod supermethod)
{
    kern_return_t ret;
    union
    {
        IODataQueueDispatchSource_CopyDataAvailableHandler_Msg_With_Content msg;
        struct
        {
            IODataQueueDispatchSource_CopyDataAvailableHandler_Rpl_With_Content rpl;
            mach_msg_max_trailer_t trailer;
        } rpl;
    } buf;
    struct IODataQueueDispatchSource_CopyDataAvailableHandler_Msg_With_Content * msg = &buf.msg;
    struct IODataQueueDispatchSource_CopyDataAvailableHandler_Rpl_With_Content * rpl = &buf.rpl.rpl;

    IODataQueueDispatchSource_CopyDataAvailableHandler_Msg_Content requestContent = {};
    IODataQueueDispatchSource_CopyDataAvailableHandler_Rpl_Content replyContent = {};
    memset(msg, 0, sizeof(*msg));
    msg->mach.msgh.msgh_id   = kIORPCVersion190615;
    msg->mach.msgh.msgh_size = sizeof(*msg);
    requestContent.__hdr.flags = 0*kIORPCMessageOneway
                             | 0*kIORPCMessageSimpleReply
                             | 0*kIORPCMessageLocalHost
                             | 0*kIORPCMessageOnqueue;
    requestContent.__hdr.msgid = IODataQueueDispatchSource_CopyDataAvailableHandler_ID;
    requestContent.__object = (OSObjectRef) this;
    requestContent.__hdr.objectRefs = IODataQueueDispatchSource_CopyDataAvailableHandler_Msg_ObjRefs;
    msg->mach.msgh_body.msgh_descriptor_count = 1;

    msg->__object__descriptor.type = MACH_MSG_PORT_DESCRIPTOR;

    __builtin_memcpy(msg->content, &requestContent, sizeof(requestContent));
    IORPC rpc = { .message = &buf.msg.mach, .reply = &buf.rpl.rpl.mach, .sendSize = sizeof(buf.msg), .replySize = sizeof(buf.rpl) };
    if (supermethod) ret = supermethod((OSObject *)this, rpc);
    else             ret = ((OSObject *)this)->Invoke(rpc);

    if (kIOReturnSuccess == ret) {
        XnuWireView view = {};
        const unsigned char replyTypes[] = {MACH_MSG_PORT_DESCRIPTOR};
        if (!xnu_wire_read(rpl, sizeof(buf.rpl), true, replyTypes, 1, view) ||
            view.descriptorCount != 1 || view.wireSize != sizeof(*rpl) ||
            view.contentOffset != __builtin_offsetof(IODataQueueDispatchSource_CopyDataAvailableHandler_Rpl_With_Content, content))
            return kIOReturnIPCError;
        __builtin_memcpy(&replyContent, rpl->content, sizeof(replyContent));
    }
    if (kIOReturnSuccess == ret)
    do {
        {
            if (rpl->mach.msgh.msgh_size                  != sizeof(*rpl)) { ret = kIOReturnIPCError; break; };
            if (replyContent.__hdr.msgid                  != IODataQueueDispatchSource_CopyDataAvailableHandler_ID) { ret = kIOReturnIPCError; break; };
            if (rpl->mach.msgh_body.msgh_descriptor_count != 1) { ret = kIOReturnIPCError; break; };
            if (IODataQueueDispatchSource_CopyDataAvailableHandler_Rpl_ObjRefs   != replyContent.__hdr.objectRefs) { ret = kIOReturnIPCError; break; };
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
IODataQueueDispatchSource::CopyDataServicedHandler(
        OSAction ** action,
        OSDispatchMethod supermethod)
{
    kern_return_t ret;
    union
    {
        IODataQueueDispatchSource_CopyDataServicedHandler_Msg_With_Content msg;
        struct
        {
            IODataQueueDispatchSource_CopyDataServicedHandler_Rpl_With_Content rpl;
            mach_msg_max_trailer_t trailer;
        } rpl;
    } buf;
    struct IODataQueueDispatchSource_CopyDataServicedHandler_Msg_With_Content * msg = &buf.msg;
    struct IODataQueueDispatchSource_CopyDataServicedHandler_Rpl_With_Content * rpl = &buf.rpl.rpl;

    IODataQueueDispatchSource_CopyDataServicedHandler_Msg_Content requestContent = {};
    IODataQueueDispatchSource_CopyDataServicedHandler_Rpl_Content replyContent = {};
    memset(msg, 0, sizeof(*msg));
    msg->mach.msgh.msgh_id   = kIORPCVersion190615;
    msg->mach.msgh.msgh_size = sizeof(*msg);
    requestContent.__hdr.flags = 0*kIORPCMessageOneway
                             | 0*kIORPCMessageSimpleReply
                             | 0*kIORPCMessageLocalHost
                             | 0*kIORPCMessageOnqueue;
    requestContent.__hdr.msgid = IODataQueueDispatchSource_CopyDataServicedHandler_ID;
    requestContent.__object = (OSObjectRef) this;
    requestContent.__hdr.objectRefs = IODataQueueDispatchSource_CopyDataServicedHandler_Msg_ObjRefs;
    msg->mach.msgh_body.msgh_descriptor_count = 1;

    msg->__object__descriptor.type = MACH_MSG_PORT_DESCRIPTOR;

    __builtin_memcpy(msg->content, &requestContent, sizeof(requestContent));
    IORPC rpc = { .message = &buf.msg.mach, .reply = &buf.rpl.rpl.mach, .sendSize = sizeof(buf.msg), .replySize = sizeof(buf.rpl) };
    if (supermethod) ret = supermethod((OSObject *)this, rpc);
    else             ret = ((OSObject *)this)->Invoke(rpc);

    if (kIOReturnSuccess == ret) {
        XnuWireView view = {};
        const unsigned char replyTypes[] = {MACH_MSG_PORT_DESCRIPTOR};
        if (!xnu_wire_read(rpl, sizeof(buf.rpl), true, replyTypes, 1, view) ||
            view.descriptorCount != 1 || view.wireSize != sizeof(*rpl) ||
            view.contentOffset != __builtin_offsetof(IODataQueueDispatchSource_CopyDataServicedHandler_Rpl_With_Content, content))
            return kIOReturnIPCError;
        __builtin_memcpy(&replyContent, rpl->content, sizeof(replyContent));
    }
    if (kIOReturnSuccess == ret)
    do {
        {
            if (rpl->mach.msgh.msgh_size                  != sizeof(*rpl)) { ret = kIOReturnIPCError; break; };
            if (replyContent.__hdr.msgid                  != IODataQueueDispatchSource_CopyDataServicedHandler_ID) { ret = kIOReturnIPCError; break; };
            if (rpl->mach.msgh_body.msgh_descriptor_count != 1) { ret = kIOReturnIPCError; break; };
            if (IODataQueueDispatchSource_CopyDataServicedHandler_Rpl_ObjRefs   != replyContent.__hdr.objectRefs) { ret = kIOReturnIPCError; break; };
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
IODataQueueDispatchSource::DataAvailable(
        OSAction * action,
        OSDispatchMethod supermethod)
{
    kern_return_t ret;
    union
    {
        IODataQueueDispatchSource_DataAvailable_Msg_With_Content msg;
    } buf;
    struct IODataQueueDispatchSource_DataAvailable_Msg_With_Content * msg = &buf.msg;

    IODataQueueDispatchSource_DataAvailable_Msg_Content requestContent = {};
    memset(msg, 0, sizeof(*msg));
    msg->mach.msgh.msgh_id   = kIORPCVersion190615;
    msg->mach.msgh.msgh_size = sizeof(*msg);
    requestContent.__hdr.flags = 1*kIORPCMessageOneway
                             | 1*kIORPCMessageSimpleReply
                             | 0*kIORPCMessageLocalHost
                             | 0*kIORPCMessageOnqueue;
    requestContent.__hdr.msgid = IODataQueueDispatchSource_DataAvailable_ID;
    requestContent.__object = (OSObjectRef) action;
    requestContent.__hdr.objectRefs = IODataQueueDispatchSource_DataAvailable_Msg_ObjRefs;
    msg->mach.msgh_body.msgh_descriptor_count = 2;

    msg->__object__descriptor.type = MACH_MSG_PORT_DESCRIPTOR;

    msg->action__descriptor.type = MACH_MSG_PORT_DESCRIPTOR;
    requestContent.action = (OSObjectRef) action;

    __builtin_memcpy(msg->content, &requestContent, sizeof(requestContent));
    IORPC rpc = { .message = &buf.msg.mach, .reply = NULL, .sendSize = sizeof(*msg), .replySize = 0 };
    ret = action->Invoke(rpc);

}

void
IODataQueueDispatchSource::DataServiced(
        OSAction * action,
        OSDispatchMethod supermethod)
{
    kern_return_t ret;
    union
    {
        IODataQueueDispatchSource_DataServiced_Msg_With_Content msg;
    } buf;
    struct IODataQueueDispatchSource_DataServiced_Msg_With_Content * msg = &buf.msg;

    IODataQueueDispatchSource_DataServiced_Msg_Content requestContent = {};
    memset(msg, 0, sizeof(*msg));
    msg->mach.msgh.msgh_id   = kIORPCVersion190615;
    msg->mach.msgh.msgh_size = sizeof(*msg);
    requestContent.__hdr.flags = 1*kIORPCMessageOneway
                             | 1*kIORPCMessageSimpleReply
                             | 0*kIORPCMessageLocalHost
                             | 0*kIORPCMessageOnqueue;
    requestContent.__hdr.msgid = IODataQueueDispatchSource_DataServiced_ID;
    requestContent.__object = (OSObjectRef) action;
    requestContent.__hdr.objectRefs = IODataQueueDispatchSource_DataServiced_Msg_ObjRefs;
    msg->mach.msgh_body.msgh_descriptor_count = 2;

    msg->__object__descriptor.type = MACH_MSG_PORT_DESCRIPTOR;

    msg->action__descriptor.type = MACH_MSG_PORT_DESCRIPTOR;
    requestContent.action = (OSObjectRef) action;

    __builtin_memcpy(msg->content, &requestContent, sizeof(requestContent));
    IORPC rpc = { .message = &buf.msg.mach, .reply = NULL, .sendSize = sizeof(*msg), .replySize = 0 };
    ret = action->Invoke(rpc);

}

kern_return_t
IODataQueueDispatchSource::Create_Invoke(const IORPC _rpc,
        Create_Handler func)
{
    const IORPC &rpc = _rpc;
    const unsigned char requestTypes[] = {MACH_MSG_PORT_DESCRIPTOR, MACH_MSG_PORT_DESCRIPTOR};
    XnuWireView view = {};
    if (!func || !rpc.message || (reinterpret_cast<uintptr_t>(rpc.message) % 4) ||
        !rpc.reply || (reinterpret_cast<uintptr_t>(rpc.reply) % 4) ||
        rpc.replySize < sizeof(IODataQueueDispatchSource_Create_Rpl_With_Content) ||
        !xnu_wire_read(rpc.message, rpc.sendSize, false, requestTypes, 2, view) ||
        view.wireSize < sizeof(IODataQueueDispatchSource_Create_Msg_With_Content) ||
        view.contentOffset != __builtin_offsetof(IODataQueueDispatchSource_Create_Msg_With_Content, content) ||
        view.header.objectRefs != IODataQueueDispatchSource_Create_Msg_ObjRefs ||
        view.header.msgid != IODataQueueDispatchSource_Create_ID || (view.header.flags & kIORPCMessageOneway))
        return kIOReturnIPCError;
    const auto *message = reinterpret_cast<const IODataQueueDispatchSource_Create_Msg_With_Content *>(rpc.message);
    IODataQueueDispatchSource_Create_Msg_Content requestContent;
    __builtin_memcpy(&requestContent, message->content, sizeof(requestContent));
    auto *reply = reinterpret_cast<IODataQueueDispatchSource_Create_Rpl_With_Content *>(rpc.reply);
    IODataQueueDispatchSource_Create_Rpl_Content replyContent = {};
    kern_return_t ret;
    IODispatchQueue * queue;
    queue = OSDynamicCast(IODispatchQueue, (OSObject *) MESSAGE_CONTENT(queue));
    if (!queue && MESSAGE_CONTENT(queue)) return (kIOReturnBadArgument);

    IODataQueueDispatchSource *resultObject = nullptr;
    ret = (*func)(        MESSAGE_CONTENT(queueByteCount),
        queue,
        &resultObject);

    if (kIOReturnSuccess != ret) return (ret);

    replyContent.source = (OSObjectRef) resultObject;
    replyContent.__hdr.msgid = IODataQueueDispatchSource_Create_ID;
    replyContent.__hdr.flags = kIORPCMessageOneway;
    reply->mach.msgh.msgh_id   = kIORPCVersion190615Reply;
    reply->mach.msgh.msgh_size = sizeof(*reply);
    reply->mach.msgh_body.msgh_descriptor_count = 1;
    replyContent.__hdr.objectRefs = IODataQueueDispatchSource_Create_Rpl_ObjRefs;
    reply->source__descriptor = {};
    reply->source__descriptor.type = MACH_MSG_PORT_DESCRIPTOR;

    __builtin_memcpy(reply->content, &replyContent, sizeof(replyContent));
    return (ret);
}

kern_return_t
IODataQueueDispatchSource::SetDataAvailableHandler_Invoke(const IORPC _rpc,
        OSMetaClassBase * target,
        SetDataAvailableHandler_Handler func)
{
    const IORPC &rpc = _rpc;
    const unsigned char requestTypes[] = {MACH_MSG_PORT_DESCRIPTOR, MACH_MSG_PORT_DESCRIPTOR};
    XnuWireView view = {};
    if (!target || !func || !rpc.message || (reinterpret_cast<uintptr_t>(rpc.message) % 4) ||
        !rpc.reply || (reinterpret_cast<uintptr_t>(rpc.reply) % 4) ||
        rpc.replySize < sizeof(IODataQueueDispatchSource_SetDataAvailableHandler_Rpl_With_Content) ||
        !xnu_wire_read(rpc.message, rpc.sendSize, false, requestTypes, 2, view) ||
        view.wireSize < sizeof(IODataQueueDispatchSource_SetDataAvailableHandler_Msg_With_Content) ||
        view.contentOffset != __builtin_offsetof(IODataQueueDispatchSource_SetDataAvailableHandler_Msg_With_Content, content) ||
        view.header.objectRefs != IODataQueueDispatchSource_SetDataAvailableHandler_Msg_ObjRefs ||
        view.header.msgid != IODataQueueDispatchSource_SetDataAvailableHandler_ID || (view.header.flags & kIORPCMessageOneway))
        return kIOReturnIPCError;
    const auto *message = reinterpret_cast<const IODataQueueDispatchSource_SetDataAvailableHandler_Msg_With_Content *>(rpc.message);
    IODataQueueDispatchSource_SetDataAvailableHandler_Msg_Content requestContent;
    __builtin_memcpy(&requestContent, message->content, sizeof(requestContent));
    auto *reply = reinterpret_cast<IODataQueueDispatchSource_SetDataAvailableHandler_Rpl_With_Content *>(rpc.reply);
    IODataQueueDispatchSource_SetDataAvailableHandler_Rpl_Content replyContent = {};
    kern_return_t ret;
    OSAction * action;
    action = OSDynamicCast(OSAction, (OSObject *) MESSAGE_CONTENT(action));
    if (!action && MESSAGE_CONTENT(action)) return (kIOReturnBadArgument);

    ret = (*func)(target,
        action);

    if (kIOReturnSuccess != ret) return (ret);

    replyContent.__hdr.msgid = IODataQueueDispatchSource_SetDataAvailableHandler_ID;
    replyContent.__hdr.flags = kIORPCMessageOneway;
    reply->mach.msgh.msgh_id   = kIORPCVersion190615Reply;
    reply->mach.msgh.msgh_size = sizeof(*reply);
    reply->mach.msgh_body.msgh_descriptor_count = 0;
    replyContent.__hdr.objectRefs = IODataQueueDispatchSource_SetDataAvailableHandler_Rpl_ObjRefs;

    __builtin_memcpy(reply->content, &replyContent, sizeof(replyContent));
    return (ret);
}

kern_return_t
IODataQueueDispatchSource::SetDataServicedHandler_Invoke(const IORPC _rpc,
        OSMetaClassBase * target,
        SetDataServicedHandler_Handler func)
{
    const IORPC &rpc = _rpc;
    const unsigned char requestTypes[] = {MACH_MSG_PORT_DESCRIPTOR, MACH_MSG_PORT_DESCRIPTOR};
    XnuWireView view = {};
    if (!target || !func || !rpc.message || (reinterpret_cast<uintptr_t>(rpc.message) % 4) ||
        !rpc.reply || (reinterpret_cast<uintptr_t>(rpc.reply) % 4) ||
        rpc.replySize < sizeof(IODataQueueDispatchSource_SetDataServicedHandler_Rpl_With_Content) ||
        !xnu_wire_read(rpc.message, rpc.sendSize, false, requestTypes, 2, view) ||
        view.wireSize < sizeof(IODataQueueDispatchSource_SetDataServicedHandler_Msg_With_Content) ||
        view.contentOffset != __builtin_offsetof(IODataQueueDispatchSource_SetDataServicedHandler_Msg_With_Content, content) ||
        view.header.objectRefs != IODataQueueDispatchSource_SetDataServicedHandler_Msg_ObjRefs ||
        view.header.msgid != IODataQueueDispatchSource_SetDataServicedHandler_ID || (view.header.flags & kIORPCMessageOneway))
        return kIOReturnIPCError;
    const auto *message = reinterpret_cast<const IODataQueueDispatchSource_SetDataServicedHandler_Msg_With_Content *>(rpc.message);
    IODataQueueDispatchSource_SetDataServicedHandler_Msg_Content requestContent;
    __builtin_memcpy(&requestContent, message->content, sizeof(requestContent));
    auto *reply = reinterpret_cast<IODataQueueDispatchSource_SetDataServicedHandler_Rpl_With_Content *>(rpc.reply);
    IODataQueueDispatchSource_SetDataServicedHandler_Rpl_Content replyContent = {};
    kern_return_t ret;
    OSAction * action;
    action = OSDynamicCast(OSAction, (OSObject *) MESSAGE_CONTENT(action));
    if (!action && MESSAGE_CONTENT(action)) return (kIOReturnBadArgument);

    ret = (*func)(target,
        action);

    if (kIOReturnSuccess != ret) return (ret);

    replyContent.__hdr.msgid = IODataQueueDispatchSource_SetDataServicedHandler_ID;
    replyContent.__hdr.flags = kIORPCMessageOneway;
    reply->mach.msgh.msgh_id   = kIORPCVersion190615Reply;
    reply->mach.msgh.msgh_size = sizeof(*reply);
    reply->mach.msgh_body.msgh_descriptor_count = 0;
    replyContent.__hdr.objectRefs = IODataQueueDispatchSource_SetDataServicedHandler_Rpl_ObjRefs;

    __builtin_memcpy(reply->content, &replyContent, sizeof(replyContent));
    return (ret);
}

kern_return_t
IODataQueueDispatchSource::CopyMemory_Invoke(const IORPC _rpc,
        OSMetaClassBase * target,
        CopyMemory_Handler func)
{
    const IORPC &rpc = _rpc;
    const unsigned char requestTypes[] = {MACH_MSG_PORT_DESCRIPTOR};
    XnuWireView view = {};
    if (!target || !func || !rpc.message || (reinterpret_cast<uintptr_t>(rpc.message) % 4) ||
        !rpc.reply || (reinterpret_cast<uintptr_t>(rpc.reply) % 4) ||
        rpc.replySize < sizeof(IODataQueueDispatchSource_CopyMemory_Rpl_With_Content) ||
        !xnu_wire_read(rpc.message, rpc.sendSize, false, requestTypes, 1, view) ||
        view.wireSize < sizeof(IODataQueueDispatchSource_CopyMemory_Msg_With_Content) ||
        view.contentOffset != __builtin_offsetof(IODataQueueDispatchSource_CopyMemory_Msg_With_Content, content) ||
        view.header.objectRefs != IODataQueueDispatchSource_CopyMemory_Msg_ObjRefs ||
        view.header.msgid != IODataQueueDispatchSource_CopyMemory_ID || (view.header.flags & kIORPCMessageOneway))
        return kIOReturnIPCError;
    const auto *message = reinterpret_cast<const IODataQueueDispatchSource_CopyMemory_Msg_With_Content *>(rpc.message);
    IODataQueueDispatchSource_CopyMemory_Msg_Content requestContent;
    __builtin_memcpy(&requestContent, message->content, sizeof(requestContent));
    auto *reply = reinterpret_cast<IODataQueueDispatchSource_CopyMemory_Rpl_With_Content *>(rpc.reply);
    IODataQueueDispatchSource_CopyMemory_Rpl_Content replyContent = {};
    kern_return_t ret;
    IOMemoryDescriptor *resultObject = nullptr;
    ret = (*func)(target,
        &resultObject);

    if (kIOReturnSuccess != ret) return (ret);

    replyContent.memory = (OSObjectRef) resultObject;
    replyContent.__hdr.msgid = IODataQueueDispatchSource_CopyMemory_ID;
    replyContent.__hdr.flags = kIORPCMessageOneway;
    reply->mach.msgh.msgh_id   = kIORPCVersion190615Reply;
    reply->mach.msgh.msgh_size = sizeof(*reply);
    reply->mach.msgh_body.msgh_descriptor_count = 1;
    replyContent.__hdr.objectRefs = IODataQueueDispatchSource_CopyMemory_Rpl_ObjRefs;
    reply->memory__descriptor = {};
    reply->memory__descriptor.type = MACH_MSG_PORT_DESCRIPTOR;

    __builtin_memcpy(reply->content, &replyContent, sizeof(replyContent));
    return (ret);
}

kern_return_t
IODataQueueDispatchSource::CopyDataAvailableHandler_Invoke(const IORPC _rpc,
        OSMetaClassBase * target,
        CopyDataAvailableHandler_Handler func)
{
    const IORPC &rpc = _rpc;
    const unsigned char requestTypes[] = {MACH_MSG_PORT_DESCRIPTOR};
    XnuWireView view = {};
    if (!target || !func || !rpc.message || (reinterpret_cast<uintptr_t>(rpc.message) % 4) ||
        !rpc.reply || (reinterpret_cast<uintptr_t>(rpc.reply) % 4) ||
        rpc.replySize < sizeof(IODataQueueDispatchSource_CopyDataAvailableHandler_Rpl_With_Content) ||
        !xnu_wire_read(rpc.message, rpc.sendSize, false, requestTypes, 1, view) ||
        view.wireSize < sizeof(IODataQueueDispatchSource_CopyDataAvailableHandler_Msg_With_Content) ||
        view.contentOffset != __builtin_offsetof(IODataQueueDispatchSource_CopyDataAvailableHandler_Msg_With_Content, content) ||
        view.header.objectRefs != IODataQueueDispatchSource_CopyDataAvailableHandler_Msg_ObjRefs ||
        view.header.msgid != IODataQueueDispatchSource_CopyDataAvailableHandler_ID || (view.header.flags & kIORPCMessageOneway))
        return kIOReturnIPCError;
    const auto *message = reinterpret_cast<const IODataQueueDispatchSource_CopyDataAvailableHandler_Msg_With_Content *>(rpc.message);
    IODataQueueDispatchSource_CopyDataAvailableHandler_Msg_Content requestContent;
    __builtin_memcpy(&requestContent, message->content, sizeof(requestContent));
    auto *reply = reinterpret_cast<IODataQueueDispatchSource_CopyDataAvailableHandler_Rpl_With_Content *>(rpc.reply);
    IODataQueueDispatchSource_CopyDataAvailableHandler_Rpl_Content replyContent = {};
    kern_return_t ret;
    OSAction *resultObject = nullptr;
    ret = (*func)(target,
        &resultObject);

    if (kIOReturnSuccess != ret) return (ret);

    replyContent.action = (OSObjectRef) resultObject;
    replyContent.__hdr.msgid = IODataQueueDispatchSource_CopyDataAvailableHandler_ID;
    replyContent.__hdr.flags = kIORPCMessageOneway;
    reply->mach.msgh.msgh_id   = kIORPCVersion190615Reply;
    reply->mach.msgh.msgh_size = sizeof(*reply);
    reply->mach.msgh_body.msgh_descriptor_count = 1;
    replyContent.__hdr.objectRefs = IODataQueueDispatchSource_CopyDataAvailableHandler_Rpl_ObjRefs;
    reply->action__descriptor = {};
    reply->action__descriptor.type = MACH_MSG_PORT_DESCRIPTOR;

    __builtin_memcpy(reply->content, &replyContent, sizeof(replyContent));
    return (ret);
}

kern_return_t
IODataQueueDispatchSource::CopyDataServicedHandler_Invoke(const IORPC _rpc,
        OSMetaClassBase * target,
        CopyDataServicedHandler_Handler func)
{
    const IORPC &rpc = _rpc;
    const unsigned char requestTypes[] = {MACH_MSG_PORT_DESCRIPTOR};
    XnuWireView view = {};
    if (!target || !func || !rpc.message || (reinterpret_cast<uintptr_t>(rpc.message) % 4) ||
        !rpc.reply || (reinterpret_cast<uintptr_t>(rpc.reply) % 4) ||
        rpc.replySize < sizeof(IODataQueueDispatchSource_CopyDataServicedHandler_Rpl_With_Content) ||
        !xnu_wire_read(rpc.message, rpc.sendSize, false, requestTypes, 1, view) ||
        view.wireSize < sizeof(IODataQueueDispatchSource_CopyDataServicedHandler_Msg_With_Content) ||
        view.contentOffset != __builtin_offsetof(IODataQueueDispatchSource_CopyDataServicedHandler_Msg_With_Content, content) ||
        view.header.objectRefs != IODataQueueDispatchSource_CopyDataServicedHandler_Msg_ObjRefs ||
        view.header.msgid != IODataQueueDispatchSource_CopyDataServicedHandler_ID || (view.header.flags & kIORPCMessageOneway))
        return kIOReturnIPCError;
    const auto *message = reinterpret_cast<const IODataQueueDispatchSource_CopyDataServicedHandler_Msg_With_Content *>(rpc.message);
    IODataQueueDispatchSource_CopyDataServicedHandler_Msg_Content requestContent;
    __builtin_memcpy(&requestContent, message->content, sizeof(requestContent));
    auto *reply = reinterpret_cast<IODataQueueDispatchSource_CopyDataServicedHandler_Rpl_With_Content *>(rpc.reply);
    IODataQueueDispatchSource_CopyDataServicedHandler_Rpl_Content replyContent = {};
    kern_return_t ret;
    OSAction *resultObject = nullptr;
    ret = (*func)(target,
        &resultObject);

    if (kIOReturnSuccess != ret) return (ret);

    replyContent.action = (OSObjectRef) resultObject;
    replyContent.__hdr.msgid = IODataQueueDispatchSource_CopyDataServicedHandler_ID;
    replyContent.__hdr.flags = kIORPCMessageOneway;
    reply->mach.msgh.msgh_id   = kIORPCVersion190615Reply;
    reply->mach.msgh.msgh_size = sizeof(*reply);
    reply->mach.msgh_body.msgh_descriptor_count = 1;
    replyContent.__hdr.objectRefs = IODataQueueDispatchSource_CopyDataServicedHandler_Rpl_ObjRefs;
    reply->action__descriptor = {};
    reply->action__descriptor.type = MACH_MSG_PORT_DESCRIPTOR;

    __builtin_memcpy(reply->content, &replyContent, sizeof(replyContent));
    return (ret);
}

kern_return_t
IODataQueueDispatchSource::DataAvailable_Invoke(const IORPC _rpc,
        OSMetaClassBase * target,
        DataAvailable_Handler func)
{
    return IODataQueueDispatchSource::DataAvailable_Invoke(_rpc, target, func, NULL);
}

kern_return_t
IODataQueueDispatchSource::DataAvailable_Invoke(const IORPC _rpc,
        OSMetaClassBase * target,
        DataAvailable_Handler func,
        const OSMetaClass * targetActionClass)
{
    const IORPC &rpc = _rpc;
    const unsigned char requestTypes[] = {MACH_MSG_PORT_DESCRIPTOR, MACH_MSG_PORT_DESCRIPTOR};
    XnuWireView view = {};
    if (!target || !func || !rpc.message || (reinterpret_cast<uintptr_t>(rpc.message) % 4) ||
        !xnu_wire_read(rpc.message, rpc.sendSize, false, requestTypes, 2, view) ||
        view.wireSize < sizeof(IODataQueueDispatchSource_DataAvailable_Msg_With_Content) ||
        view.contentOffset != __builtin_offsetof(IODataQueueDispatchSource_DataAvailable_Msg_With_Content, content) ||
        view.header.objectRefs != IODataQueueDispatchSource_DataAvailable_Msg_ObjRefs ||
        !(view.header.flags & kIORPCMessageOneway))
        return kIOReturnIPCError;
    const auto *message = reinterpret_cast<const IODataQueueDispatchSource_DataAvailable_Msg_With_Content *>(rpc.message);
    IODataQueueDispatchSource_DataAvailable_Msg_Content requestContent;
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

kern_return_t
IODataQueueDispatchSource::DataServiced_Invoke(const IORPC _rpc,
        OSMetaClassBase * target,
        DataServiced_Handler func)
{
    return IODataQueueDispatchSource::DataServiced_Invoke(_rpc, target, func, NULL);
}

kern_return_t
IODataQueueDispatchSource::DataServiced_Invoke(const IORPC _rpc,
        OSMetaClassBase * target,
        DataServiced_Handler func,
        const OSMetaClass * targetActionClass)
{
    const IORPC &rpc = _rpc;
    const unsigned char requestTypes[] = {MACH_MSG_PORT_DESCRIPTOR, MACH_MSG_PORT_DESCRIPTOR};
    XnuWireView view = {};
    if (!target || !func || !rpc.message || (reinterpret_cast<uintptr_t>(rpc.message) % 4) ||
        !xnu_wire_read(rpc.message, rpc.sendSize, false, requestTypes, 2, view) ||
        view.wireSize < sizeof(IODataQueueDispatchSource_DataServiced_Msg_With_Content) ||
        view.contentOffset != __builtin_offsetof(IODataQueueDispatchSource_DataServiced_Msg_With_Content, content) ||
        view.header.objectRefs != IODataQueueDispatchSource_DataServiced_Msg_ObjRefs ||
        !(view.header.flags & kIORPCMessageOneway))
        return kIOReturnIPCError;
    const auto *message = reinterpret_cast<const IODataQueueDispatchSource_DataServiced_Msg_With_Content *>(rpc.message);
    IODataQueueDispatchSource_DataServiced_Msg_Content requestContent;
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



