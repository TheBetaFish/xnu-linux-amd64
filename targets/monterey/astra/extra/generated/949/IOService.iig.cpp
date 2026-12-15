/* iig(DriverKit-440 portable Jan  9 2026 10:49:41) generated from IOService.iig */

#undef	IIG_IMPLEMENTATION
#define	IIG_IMPLEMENTATION 	IOService.iig

#if KERNEL
#include <libkern/c++/OSString.h>
#else
#include <DriverKit/DriverKit.h>
#endif /* KERNEL */
#include <DriverKit/IOReturn.h>
#include <DriverKit/IOService.h>

/* @iig implementation */
#include <DriverKit/IODispatchQueue.h>
#include <DriverKit/IOUserClient.h>
#include <DriverKit/IOServiceStateNotificationDispatchSource.h>
/* @iig end */



#if KERNEL
#include "wire.h"
#endif

#if __has_builtin(__builtin_load_member_function_pointer)
#define SimpleMemberFunctionCast(cfnty, self, func) (cfnty)__builtin_load_member_function_pointer(self, func)
#else
#define SimpleMemberFunctionCast(cfnty, self, func) ({ union { typeof(func) memfun; cfnty cfun; } pair; pair.memfun = func; pair.cfun; })
#endif


struct IOService_Start_Msg_Content
{
    IORPCMessage __hdr;
    OSObjectRef  __object;
    OSObjectRef  provider;
};
#pragma pack(4)
struct IOService_Start_Msg
{
    IORPCMessageMach           mach;
    mach_msg_port_descriptor_t __object__descriptor;
    mach_msg_port_descriptor_t provider__descriptor;
};
struct IOService_Start_Msg_With_Content
{
    IORPCMessageMach           mach;
    mach_msg_port_descriptor_t __object__descriptor;
    mach_msg_port_descriptor_t provider__descriptor;
    unsigned char content[sizeof(IOService_Start_Msg_Content)];
};
#pragma pack()
#define IOService_Start_Msg_ObjRefs (2)

struct IOService_Start_Rpl_Content
{
    IORPCMessage __hdr;
};
#pragma pack(4)
struct IOService_Start_Rpl
{
    IORPCMessageMach           mach;
};
struct IOService_Start_Rpl_With_Content
{
    IORPCMessageMach           mach;
    unsigned char content[sizeof(IOService_Start_Rpl_Content)];
};
#pragma pack()
#define IOService_Start_Rpl_ObjRefs (0)


typedef union
{
    const IORPC rpc;
    struct
    {
        const struct IOService_Start_Msg_With_Content * message;
        struct IOService_Start_Rpl_With_Content       * reply;
        uint32_t sendSize;
        uint32_t replySize;
    };
} IOService_Start_Invocation;
struct IOService_Stop_Msg_Content
{
    IORPCMessage __hdr;
    OSObjectRef  __object;
    OSObjectRef  provider;
};
#pragma pack(4)
struct IOService_Stop_Msg
{
    IORPCMessageMach           mach;
    mach_msg_port_descriptor_t __object__descriptor;
    mach_msg_port_descriptor_t provider__descriptor;
};
struct IOService_Stop_Msg_With_Content
{
    IORPCMessageMach           mach;
    mach_msg_port_descriptor_t __object__descriptor;
    mach_msg_port_descriptor_t provider__descriptor;
    unsigned char content[sizeof(IOService_Stop_Msg_Content)];
};
#pragma pack()
#define IOService_Stop_Msg_ObjRefs (2)

struct IOService_Stop_Rpl_Content
{
    IORPCMessage __hdr;
};
#pragma pack(4)
struct IOService_Stop_Rpl
{
    IORPCMessageMach           mach;
};
struct IOService_Stop_Rpl_With_Content
{
    IORPCMessageMach           mach;
    unsigned char content[sizeof(IOService_Stop_Rpl_Content)];
};
#pragma pack()
#define IOService_Stop_Rpl_ObjRefs (0)


typedef union
{
    const IORPC rpc;
    struct
    {
        const struct IOService_Stop_Msg_With_Content * message;
        struct IOService_Stop_Rpl_With_Content       * reply;
        uint32_t sendSize;
        uint32_t replySize;
    };
} IOService_Stop_Invocation;
struct IOService_ClientCrashed_Msg_Content
{
    IORPCMessage __hdr;
    OSObjectRef  __object;
    OSObjectRef  client;
    uint64_t  options;
};
#pragma pack(4)
struct IOService_ClientCrashed_Msg
{
    IORPCMessageMach           mach;
    mach_msg_port_descriptor_t __object__descriptor;
    mach_msg_port_descriptor_t client__descriptor;
};
struct IOService_ClientCrashed_Msg_With_Content
{
    IORPCMessageMach           mach;
    mach_msg_port_descriptor_t __object__descriptor;
    mach_msg_port_descriptor_t client__descriptor;
    unsigned char content[sizeof(IOService_ClientCrashed_Msg_Content)];
};
#pragma pack()
#define IOService_ClientCrashed_Msg_ObjRefs (2)

struct IOService_ClientCrashed_Rpl_Content
{
    IORPCMessage __hdr;
};
#pragma pack(4)
struct IOService_ClientCrashed_Rpl
{
    IORPCMessageMach           mach;
};
struct IOService_ClientCrashed_Rpl_With_Content
{
    IORPCMessageMach           mach;
    unsigned char content[sizeof(IOService_ClientCrashed_Rpl_Content)];
};
#pragma pack()
#define IOService_ClientCrashed_Rpl_ObjRefs (0)


typedef union
{
    const IORPC rpc;
    struct
    {
        const struct IOService_ClientCrashed_Msg_With_Content * message;
        struct IOService_ClientCrashed_Rpl_With_Content       * reply;
        uint32_t sendSize;
        uint32_t replySize;
    };
} IOService_ClientCrashed_Invocation;
struct IOService_GetRegistryEntryID_Msg_Content
{
    IORPCMessage __hdr;
    OSObjectRef  __object;
};
#pragma pack(4)
struct IOService_GetRegistryEntryID_Msg
{
    IORPCMessageMach           mach;
    mach_msg_port_descriptor_t __object__descriptor;
};
struct IOService_GetRegistryEntryID_Msg_With_Content
{
    IORPCMessageMach           mach;
    mach_msg_port_descriptor_t __object__descriptor;
    unsigned char content[sizeof(IOService_GetRegistryEntryID_Msg_Content)];
};
#pragma pack()
#define IOService_GetRegistryEntryID_Msg_ObjRefs (1)

struct IOService_GetRegistryEntryID_Rpl_Content
{
    IORPCMessage __hdr;
    unsigned long long  registryEntryID;
};
#pragma pack(4)
struct IOService_GetRegistryEntryID_Rpl
{
    IORPCMessageMach           mach;
};
struct IOService_GetRegistryEntryID_Rpl_With_Content
{
    IORPCMessageMach           mach;
    unsigned char content[sizeof(IOService_GetRegistryEntryID_Rpl_Content)];
};
#pragma pack()
#define IOService_GetRegistryEntryID_Rpl_ObjRefs (0)


typedef union
{
    const IORPC rpc;
    struct
    {
        const struct IOService_GetRegistryEntryID_Msg_With_Content * message;
        struct IOService_GetRegistryEntryID_Rpl_With_Content       * reply;
        uint32_t sendSize;
        uint32_t replySize;
    };
} IOService_GetRegistryEntryID_Invocation;
struct IOService_SetName_Msg_Content
{
    IORPCMessage __hdr;
    OSObjectRef  __object;
    const char *  name;
#if !defined(__LP64__)
    uint32_t __namePad;
#endif /* !defined(__LP64__) */
    char __name[128];
};
#pragma pack(4)
struct IOService_SetName_Msg
{
    IORPCMessageMach           mach;
    mach_msg_port_descriptor_t __object__descriptor;
};
struct IOService_SetName_Msg_With_Content
{
    IORPCMessageMach           mach;
    mach_msg_port_descriptor_t __object__descriptor;
    unsigned char content[sizeof(IOService_SetName_Msg_Content)];
};
#pragma pack()
#define IOService_SetName_Msg_ObjRefs (1)

struct IOService_SetName_Rpl_Content
{
    IORPCMessage __hdr;
};
#pragma pack(4)
struct IOService_SetName_Rpl
{
    IORPCMessageMach           mach;
};
struct IOService_SetName_Rpl_With_Content
{
    IORPCMessageMach           mach;
    unsigned char content[sizeof(IOService_SetName_Rpl_Content)];
};
#pragma pack()
#define IOService_SetName_Rpl_ObjRefs (0)


typedef union
{
    const IORPC rpc;
    struct
    {
        const struct IOService_SetName_Msg_With_Content * message;
        struct IOService_SetName_Rpl_With_Content       * reply;
        uint32_t sendSize;
        uint32_t replySize;
    };
} IOService_SetName_Invocation;
struct IOService_RegisterService_Msg_Content
{
    IORPCMessage __hdr;
    OSObjectRef  __object;
};
#pragma pack(4)
struct IOService_RegisterService_Msg
{
    IORPCMessageMach           mach;
    mach_msg_port_descriptor_t __object__descriptor;
};
struct IOService_RegisterService_Msg_With_Content
{
    IORPCMessageMach           mach;
    mach_msg_port_descriptor_t __object__descriptor;
    unsigned char content[sizeof(IOService_RegisterService_Msg_Content)];
};
#pragma pack()
#define IOService_RegisterService_Msg_ObjRefs (1)

struct IOService_RegisterService_Rpl_Content
{
    IORPCMessage __hdr;
};
#pragma pack(4)
struct IOService_RegisterService_Rpl
{
    IORPCMessageMach           mach;
};
struct IOService_RegisterService_Rpl_With_Content
{
    IORPCMessageMach           mach;
    unsigned char content[sizeof(IOService_RegisterService_Rpl_Content)];
};
#pragma pack()
#define IOService_RegisterService_Rpl_ObjRefs (0)


typedef union
{
    const IORPC rpc;
    struct
    {
        const struct IOService_RegisterService_Msg_With_Content * message;
        struct IOService_RegisterService_Rpl_With_Content       * reply;
        uint32_t sendSize;
        uint32_t replySize;
    };
} IOService_RegisterService_Invocation;
struct IOService_CreateDefaultDispatchQueue_Msg_Content
{
    IORPCMessage __hdr;
    OSObjectRef  __object;
};
#pragma pack(4)
struct IOService_CreateDefaultDispatchQueue_Msg
{
    IORPCMessageMach           mach;
    mach_msg_port_descriptor_t __object__descriptor;
};
struct IOService_CreateDefaultDispatchQueue_Msg_With_Content
{
    IORPCMessageMach           mach;
    mach_msg_port_descriptor_t __object__descriptor;
    unsigned char content[sizeof(IOService_CreateDefaultDispatchQueue_Msg_Content)];
};
#pragma pack()
#define IOService_CreateDefaultDispatchQueue_Msg_ObjRefs (1)

struct IOService_CreateDefaultDispatchQueue_Rpl_Content
{
    IORPCMessage __hdr;
    OSObjectRef  queue;
};
#pragma pack(4)
struct IOService_CreateDefaultDispatchQueue_Rpl
{
    IORPCMessageMach           mach;
    mach_msg_port_descriptor_t queue__descriptor;
};
struct IOService_CreateDefaultDispatchQueue_Rpl_With_Content
{
    IORPCMessageMach           mach;
    mach_msg_port_descriptor_t queue__descriptor;
    unsigned char content[sizeof(IOService_CreateDefaultDispatchQueue_Rpl_Content)];
};
#pragma pack()
#define IOService_CreateDefaultDispatchQueue_Rpl_ObjRefs (1)


typedef union
{
    const IORPC rpc;
    struct
    {
        const struct IOService_CreateDefaultDispatchQueue_Msg_With_Content * message;
        struct IOService_CreateDefaultDispatchQueue_Rpl_With_Content       * reply;
        uint32_t sendSize;
        uint32_t replySize;
    };
} IOService_CreateDefaultDispatchQueue_Invocation;
struct IOService_CopyProperties_Msg_Content
{
    IORPCMessage __hdr;
    OSObjectRef  __object;
};
#pragma pack(4)
struct IOService_CopyProperties_Msg
{
    IORPCMessageMach           mach;
    mach_msg_port_descriptor_t __object__descriptor;
};
struct IOService_CopyProperties_Msg_With_Content
{
    IORPCMessageMach           mach;
    mach_msg_port_descriptor_t __object__descriptor;
    unsigned char content[sizeof(IOService_CopyProperties_Msg_Content)];
};
#pragma pack()
#define IOService_CopyProperties_Msg_ObjRefs (1)

struct IOService_CopyProperties_Rpl_Content
{
    IORPCMessage __hdr;
    OSDictionary * properties;
#if !defined(__LP64__)
    uint32_t __propertiesPad;
#endif /* !defined(__LP64__) */
};
#pragma pack(4)
struct IOService_CopyProperties_Rpl
{
    IORPCMessageMach           mach;
    mach_msg_ool_descriptor_t  properties__descriptor;
};
struct IOService_CopyProperties_Rpl_With_Content
{
    IORPCMessageMach           mach;
    mach_msg_ool_descriptor_t  properties__descriptor;
    unsigned char content[sizeof(IOService_CopyProperties_Rpl_Content)];
};
#pragma pack()
#define IOService_CopyProperties_Rpl_ObjRefs (1)


typedef union
{
    const IORPC rpc;
    struct
    {
        const struct IOService_CopyProperties_Msg_With_Content * message;
        struct IOService_CopyProperties_Rpl_With_Content       * reply;
        uint32_t sendSize;
        uint32_t replySize;
    };
} IOService_CopyProperties_Invocation;
struct IOService_SearchProperty_Msg_Content
{
    IORPCMessage __hdr;
    OSObjectRef  __object;
    const char *  name;
#if !defined(__LP64__)
    uint32_t __namePad;
#endif /* !defined(__LP64__) */
    char __name[128];
    const char *  plane;
#if !defined(__LP64__)
    uint32_t __planePad;
#endif /* !defined(__LP64__) */
    char __plane[128];
    uint64_t  options;
};
#pragma pack(4)
struct IOService_SearchProperty_Msg
{
    IORPCMessageMach           mach;
    mach_msg_port_descriptor_t __object__descriptor;
};
struct IOService_SearchProperty_Msg_With_Content
{
    IORPCMessageMach           mach;
    mach_msg_port_descriptor_t __object__descriptor;
    unsigned char content[sizeof(IOService_SearchProperty_Msg_Content)];
};
#pragma pack()
#define IOService_SearchProperty_Msg_ObjRefs (1)

struct IOService_SearchProperty_Rpl_Content
{
    IORPCMessage __hdr;
    OSContainer * property;
#if !defined(__LP64__)
    uint32_t __propertyPad;
#endif /* !defined(__LP64__) */
};
#pragma pack(4)
struct IOService_SearchProperty_Rpl
{
    IORPCMessageMach           mach;
    mach_msg_ool_descriptor_t  property__descriptor;
};
struct IOService_SearchProperty_Rpl_With_Content
{
    IORPCMessageMach           mach;
    mach_msg_ool_descriptor_t  property__descriptor;
    unsigned char content[sizeof(IOService_SearchProperty_Rpl_Content)];
};
#pragma pack()
#define IOService_SearchProperty_Rpl_ObjRefs (1)


typedef union
{
    const IORPC rpc;
    struct
    {
        const struct IOService_SearchProperty_Msg_With_Content * message;
        struct IOService_SearchProperty_Rpl_With_Content       * reply;
        uint32_t sendSize;
        uint32_t replySize;
    };
} IOService_SearchProperty_Invocation;
struct IOService_SetProperties_Msg_Content
{
    IORPCMessage __hdr;
    OSObjectRef  __object;
    OSDictionary * properties;
#if !defined(__LP64__)
    uint32_t __propertiesPad;
#endif /* !defined(__LP64__) */
};
#pragma pack(4)
struct IOService_SetProperties_Msg
{
    IORPCMessageMach           mach;
    mach_msg_port_descriptor_t __object__descriptor;
    mach_msg_ool_descriptor_t  properties__descriptor;
};
struct IOService_SetProperties_Msg_With_Content
{
    IORPCMessageMach           mach;
    mach_msg_port_descriptor_t __object__descriptor;
    mach_msg_ool_descriptor_t  properties__descriptor;
    unsigned char content[sizeof(IOService_SetProperties_Msg_Content)];
};
#pragma pack()
#define IOService_SetProperties_Msg_ObjRefs (2)

struct IOService_SetProperties_Rpl_Content
{
    IORPCMessage __hdr;
};
#pragma pack(4)
struct IOService_SetProperties_Rpl
{
    IORPCMessageMach           mach;
};
struct IOService_SetProperties_Rpl_With_Content
{
    IORPCMessageMach           mach;
    unsigned char content[sizeof(IOService_SetProperties_Rpl_Content)];
};
#pragma pack()
#define IOService_SetProperties_Rpl_ObjRefs (0)


typedef union
{
    const IORPC rpc;
    struct
    {
        const struct IOService_SetProperties_Msg_With_Content * message;
        struct IOService_SetProperties_Rpl_With_Content       * reply;
        uint32_t sendSize;
        uint32_t replySize;
    };
} IOService_SetProperties_Invocation;
struct IOService_SetPowerState_Msg_Content
{
    IORPCMessage __hdr;
    OSObjectRef  __object;
    uint32_t  powerFlags;
};
#pragma pack(4)
struct IOService_SetPowerState_Msg
{
    IORPCMessageMach           mach;
    mach_msg_port_descriptor_t __object__descriptor;
};
struct IOService_SetPowerState_Msg_With_Content
{
    IORPCMessageMach           mach;
    mach_msg_port_descriptor_t __object__descriptor;
    unsigned char content[sizeof(IOService_SetPowerState_Msg_Content)];
};
#pragma pack()
#define IOService_SetPowerState_Msg_ObjRefs (1)

struct IOService_SetPowerState_Rpl_Content
{
    IORPCMessage __hdr;
};
#pragma pack(4)
struct IOService_SetPowerState_Rpl
{
    IORPCMessageMach           mach;
};
struct IOService_SetPowerState_Rpl_With_Content
{
    IORPCMessageMach           mach;
    unsigned char content[sizeof(IOService_SetPowerState_Rpl_Content)];
};
#pragma pack()
#define IOService_SetPowerState_Rpl_ObjRefs (0)


typedef union
{
    const IORPC rpc;
    struct
    {
        const struct IOService_SetPowerState_Msg_With_Content * message;
        struct IOService_SetPowerState_Rpl_With_Content       * reply;
        uint32_t sendSize;
        uint32_t replySize;
    };
} IOService_SetPowerState_Invocation;
struct IOService_ChangePowerState_Msg_Content
{
    IORPCMessage __hdr;
    OSObjectRef  __object;
    uint32_t  powerFlags;
};
#pragma pack(4)
struct IOService_ChangePowerState_Msg
{
    IORPCMessageMach           mach;
    mach_msg_port_descriptor_t __object__descriptor;
};
struct IOService_ChangePowerState_Msg_With_Content
{
    IORPCMessageMach           mach;
    mach_msg_port_descriptor_t __object__descriptor;
    unsigned char content[sizeof(IOService_ChangePowerState_Msg_Content)];
};
#pragma pack()
#define IOService_ChangePowerState_Msg_ObjRefs (1)

struct IOService_ChangePowerState_Rpl_Content
{
    IORPCMessage __hdr;
};
#pragma pack(4)
struct IOService_ChangePowerState_Rpl
{
    IORPCMessageMach           mach;
};
struct IOService_ChangePowerState_Rpl_With_Content
{
    IORPCMessageMach           mach;
    unsigned char content[sizeof(IOService_ChangePowerState_Rpl_Content)];
};
#pragma pack()
#define IOService_ChangePowerState_Rpl_ObjRefs (0)


typedef union
{
    const IORPC rpc;
    struct
    {
        const struct IOService_ChangePowerState_Msg_With_Content * message;
        struct IOService_ChangePowerState_Rpl_With_Content       * reply;
        uint32_t sendSize;
        uint32_t replySize;
    };
} IOService_ChangePowerState_Invocation;
struct IOService_NewUserClient_Msg_Content
{
    IORPCMessage __hdr;
    OSObjectRef  __object;
    uint32_t  type;
};
#pragma pack(4)
struct IOService_NewUserClient_Msg
{
    IORPCMessageMach           mach;
    mach_msg_port_descriptor_t __object__descriptor;
};
struct IOService_NewUserClient_Msg_With_Content
{
    IORPCMessageMach           mach;
    mach_msg_port_descriptor_t __object__descriptor;
    unsigned char content[sizeof(IOService_NewUserClient_Msg_Content)];
};
#pragma pack()
#define IOService_NewUserClient_Msg_ObjRefs (1)

struct IOService_NewUserClient_Rpl_Content
{
    IORPCMessage __hdr;
    OSObjectRef  userClient;
};
#pragma pack(4)
struct IOService_NewUserClient_Rpl
{
    IORPCMessageMach           mach;
    mach_msg_port_descriptor_t userClient__descriptor;
};
struct IOService_NewUserClient_Rpl_With_Content
{
    IORPCMessageMach           mach;
    mach_msg_port_descriptor_t userClient__descriptor;
    unsigned char content[sizeof(IOService_NewUserClient_Rpl_Content)];
};
#pragma pack()
#define IOService_NewUserClient_Rpl_ObjRefs (1)


typedef union
{
    const IORPC rpc;
    struct
    {
        const struct IOService_NewUserClient_Msg_With_Content * message;
        struct IOService_NewUserClient_Rpl_With_Content       * reply;
        uint32_t sendSize;
        uint32_t replySize;
    };
} IOService_NewUserClient_Invocation;
struct IOService_Create_Msg_Content
{
    IORPCMessage __hdr;
    OSObjectRef  __object;
    OSObjectRef  provider;
    const char *  propertiesKey;
#if !defined(__LP64__)
    uint32_t __propertiesKeyPad;
#endif /* !defined(__LP64__) */
    char __propertiesKey[128];
};
#pragma pack(4)
struct IOService_Create_Msg
{
    IORPCMessageMach           mach;
    mach_msg_port_descriptor_t __object__descriptor;
    mach_msg_port_descriptor_t provider__descriptor;
};
struct IOService_Create_Msg_With_Content
{
    IORPCMessageMach           mach;
    mach_msg_port_descriptor_t __object__descriptor;
    mach_msg_port_descriptor_t provider__descriptor;
    unsigned char content[sizeof(IOService_Create_Msg_Content)];
};
#pragma pack()
#define IOService_Create_Msg_ObjRefs (2)

struct IOService_Create_Rpl_Content
{
    IORPCMessage __hdr;
    OSObjectRef  result;
};
#pragma pack(4)
struct IOService_Create_Rpl
{
    IORPCMessageMach           mach;
    mach_msg_port_descriptor_t result__descriptor;
};
struct IOService_Create_Rpl_With_Content
{
    IORPCMessageMach           mach;
    mach_msg_port_descriptor_t result__descriptor;
    unsigned char content[sizeof(IOService_Create_Rpl_Content)];
};
#pragma pack()
#define IOService_Create_Rpl_ObjRefs (1)


typedef union
{
    const IORPC rpc;
    struct
    {
        const struct IOService_Create_Msg_With_Content * message;
        struct IOService_Create_Rpl_With_Content       * reply;
        uint32_t sendSize;
        uint32_t replySize;
    };
} IOService_Create_Invocation;
struct IOService_Terminate_Msg_Content
{
    IORPCMessage __hdr;
    OSObjectRef  __object;
    uint64_t  options;
};
#pragma pack(4)
struct IOService_Terminate_Msg
{
    IORPCMessageMach           mach;
    mach_msg_port_descriptor_t __object__descriptor;
};
struct IOService_Terminate_Msg_With_Content
{
    IORPCMessageMach           mach;
    mach_msg_port_descriptor_t __object__descriptor;
    unsigned char content[sizeof(IOService_Terminate_Msg_Content)];
};
#pragma pack()
#define IOService_Terminate_Msg_ObjRefs (1)

struct IOService_Terminate_Rpl_Content
{
    IORPCMessage __hdr;
};
#pragma pack(4)
struct IOService_Terminate_Rpl
{
    IORPCMessageMach           mach;
};
struct IOService_Terminate_Rpl_With_Content
{
    IORPCMessageMach           mach;
    unsigned char content[sizeof(IOService_Terminate_Rpl_Content)];
};
#pragma pack()
#define IOService_Terminate_Rpl_ObjRefs (0)


typedef union
{
    const IORPC rpc;
    struct
    {
        const struct IOService_Terminate_Msg_With_Content * message;
        struct IOService_Terminate_Rpl_With_Content       * reply;
        uint32_t sendSize;
        uint32_t replySize;
    };
} IOService_Terminate_Invocation;
struct IOService_CopyProviderProperties_Msg_Content
{
    IORPCMessage __hdr;
    OSObjectRef  __object;
    OSArray * propertyKeys;
#if !defined(__LP64__)
    uint32_t __propertyKeysPad;
#endif /* !defined(__LP64__) */
};
#pragma pack(4)
struct IOService_CopyProviderProperties_Msg
{
    IORPCMessageMach           mach;
    mach_msg_port_descriptor_t __object__descriptor;
    mach_msg_ool_descriptor_t  propertyKeys__descriptor;
};
struct IOService_CopyProviderProperties_Msg_With_Content
{
    IORPCMessageMach           mach;
    mach_msg_port_descriptor_t __object__descriptor;
    mach_msg_ool_descriptor_t  propertyKeys__descriptor;
    unsigned char content[sizeof(IOService_CopyProviderProperties_Msg_Content)];
};
#pragma pack()
#define IOService_CopyProviderProperties_Msg_ObjRefs (2)

struct IOService_CopyProviderProperties_Rpl_Content
{
    IORPCMessage __hdr;
    OSArray * properties;
#if !defined(__LP64__)
    uint32_t __propertiesPad;
#endif /* !defined(__LP64__) */
};
#pragma pack(4)
struct IOService_CopyProviderProperties_Rpl
{
    IORPCMessageMach           mach;
    mach_msg_ool_descriptor_t  properties__descriptor;
};
struct IOService_CopyProviderProperties_Rpl_With_Content
{
    IORPCMessageMach           mach;
    mach_msg_ool_descriptor_t  properties__descriptor;
    unsigned char content[sizeof(IOService_CopyProviderProperties_Rpl_Content)];
};
#pragma pack()
#define IOService_CopyProviderProperties_Rpl_ObjRefs (1)


typedef union
{
    const IORPC rpc;
    struct
    {
        const struct IOService_CopyProviderProperties_Msg_With_Content * message;
        struct IOService_CopyProviderProperties_Rpl_With_Content       * reply;
        uint32_t sendSize;
        uint32_t replySize;
    };
} IOService_CopyProviderProperties_Invocation;
struct IOService_RequireMaxBusStall_Msg_Content
{
    IORPCMessage __hdr;
    OSObjectRef  __object;
    uint64_t  maxBusStall;
};
#pragma pack(4)
struct IOService_RequireMaxBusStall_Msg
{
    IORPCMessageMach           mach;
    mach_msg_port_descriptor_t __object__descriptor;
};
struct IOService_RequireMaxBusStall_Msg_With_Content
{
    IORPCMessageMach           mach;
    mach_msg_port_descriptor_t __object__descriptor;
    unsigned char content[sizeof(IOService_RequireMaxBusStall_Msg_Content)];
};
#pragma pack()
#define IOService_RequireMaxBusStall_Msg_ObjRefs (1)

struct IOService_RequireMaxBusStall_Rpl_Content
{
    IORPCMessage __hdr;
};
#pragma pack(4)
struct IOService_RequireMaxBusStall_Rpl
{
    IORPCMessageMach           mach;
};
struct IOService_RequireMaxBusStall_Rpl_With_Content
{
    IORPCMessageMach           mach;
    unsigned char content[sizeof(IOService_RequireMaxBusStall_Rpl_Content)];
};
#pragma pack()
#define IOService_RequireMaxBusStall_Rpl_ObjRefs (0)


typedef union
{
    const IORPC rpc;
    struct
    {
        const struct IOService_RequireMaxBusStall_Msg_With_Content * message;
        struct IOService_RequireMaxBusStall_Rpl_With_Content       * reply;
        uint32_t sendSize;
        uint32_t replySize;
    };
} IOService_RequireMaxBusStall_Invocation;
struct IOService_AdjustBusy_Msg_Content
{
    IORPCMessage __hdr;
    OSObjectRef  __object;
    int32_t  delta;
};
#pragma pack(4)
struct IOService_AdjustBusy_Msg
{
    IORPCMessageMach           mach;
    mach_msg_port_descriptor_t __object__descriptor;
};
struct IOService_AdjustBusy_Msg_With_Content
{
    IORPCMessageMach           mach;
    mach_msg_port_descriptor_t __object__descriptor;
    unsigned char content[sizeof(IOService_AdjustBusy_Msg_Content)];
};
#pragma pack()
#define IOService_AdjustBusy_Msg_ObjRefs (1)

struct IOService_AdjustBusy_Rpl_Content
{
    IORPCMessage __hdr;
};
#pragma pack(4)
struct IOService_AdjustBusy_Rpl
{
    IORPCMessageMach           mach;
};
struct IOService_AdjustBusy_Rpl_With_Content
{
    IORPCMessageMach           mach;
    unsigned char content[sizeof(IOService_AdjustBusy_Rpl_Content)];
};
#pragma pack()
#define IOService_AdjustBusy_Rpl_ObjRefs (0)


typedef union
{
    const IORPC rpc;
    struct
    {
        const struct IOService_AdjustBusy_Msg_With_Content * message;
        struct IOService_AdjustBusy_Rpl_With_Content       * reply;
        uint32_t sendSize;
        uint32_t replySize;
    };
} IOService_AdjustBusy_Invocation;
struct IOService_GetBusyState_Msg_Content
{
    IORPCMessage __hdr;
    OSObjectRef  __object;
};
#pragma pack(4)
struct IOService_GetBusyState_Msg
{
    IORPCMessageMach           mach;
    mach_msg_port_descriptor_t __object__descriptor;
};
struct IOService_GetBusyState_Msg_With_Content
{
    IORPCMessageMach           mach;
    mach_msg_port_descriptor_t __object__descriptor;
    unsigned char content[sizeof(IOService_GetBusyState_Msg_Content)];
};
#pragma pack()
#define IOService_GetBusyState_Msg_ObjRefs (1)

struct IOService_GetBusyState_Rpl_Content
{
    IORPCMessage __hdr;
    unsigned int  busyState;
};
#pragma pack(4)
struct IOService_GetBusyState_Rpl
{
    IORPCMessageMach           mach;
};
struct IOService_GetBusyState_Rpl_With_Content
{
    IORPCMessageMach           mach;
    unsigned char content[sizeof(IOService_GetBusyState_Rpl_Content)];
};
#pragma pack()
#define IOService_GetBusyState_Rpl_ObjRefs (0)


typedef union
{
    const IORPC rpc;
    struct
    {
        const struct IOService_GetBusyState_Msg_With_Content * message;
        struct IOService_GetBusyState_Rpl_With_Content       * reply;
        uint32_t sendSize;
        uint32_t replySize;
    };
} IOService_GetBusyState_Invocation;
struct IOService_CoreAnalyticsSendEvent_Msg_Content
{
    IORPCMessage __hdr;
    OSObjectRef  __object;
    OSString * eventName;
#if !defined(__LP64__)
    uint32_t __eventNamePad;
#endif /* !defined(__LP64__) */
    OSDictionary * eventPayload;
#if !defined(__LP64__)
    uint32_t __eventPayloadPad;
#endif /* !defined(__LP64__) */
    uint64_t  options;
};
#pragma pack(4)
struct IOService_CoreAnalyticsSendEvent_Msg
{
    IORPCMessageMach           mach;
    mach_msg_port_descriptor_t __object__descriptor;
    mach_msg_ool_descriptor_t  eventName__descriptor;
    mach_msg_ool_descriptor_t  eventPayload__descriptor;
};
struct IOService_CoreAnalyticsSendEvent_Msg_With_Content
{
    IORPCMessageMach           mach;
    mach_msg_port_descriptor_t __object__descriptor;
    mach_msg_ool_descriptor_t  eventName__descriptor;
    mach_msg_ool_descriptor_t  eventPayload__descriptor;
    unsigned char content[sizeof(IOService_CoreAnalyticsSendEvent_Msg_Content)];
};
#pragma pack()
#define IOService_CoreAnalyticsSendEvent_Msg_ObjRefs (3)

struct IOService_CoreAnalyticsSendEvent_Rpl_Content
{
    IORPCMessage __hdr;
};
#pragma pack(4)
struct IOService_CoreAnalyticsSendEvent_Rpl
{
    IORPCMessageMach           mach;
};
struct IOService_CoreAnalyticsSendEvent_Rpl_With_Content
{
    IORPCMessageMach           mach;
    unsigned char content[sizeof(IOService_CoreAnalyticsSendEvent_Rpl_Content)];
};
#pragma pack()
#define IOService_CoreAnalyticsSendEvent_Rpl_ObjRefs (0)


typedef union
{
    const IORPC rpc;
    struct
    {
        const struct IOService_CoreAnalyticsSendEvent_Msg_With_Content * message;
        struct IOService_CoreAnalyticsSendEvent_Rpl_With_Content       * reply;
        uint32_t sendSize;
        uint32_t replySize;
    };
} IOService_CoreAnalyticsSendEvent_Invocation;
struct IOService_UpdateReport_Msg_Content
{
    IORPCMessage __hdr;
    OSObjectRef  __object;
    OSData * channels;
#if !defined(__LP64__)
    uint32_t __channelsPad;
#endif /* !defined(__LP64__) */
    OSObjectRef  buffer;
    uint32_t  action;
    uint64_t  offset;
    uint64_t  capacity;
};
#pragma pack(4)
struct IOService_UpdateReport_Msg
{
    IORPCMessageMach           mach;
    mach_msg_port_descriptor_t __object__descriptor;
    mach_msg_ool_descriptor_t  channels__descriptor;
    mach_msg_port_descriptor_t buffer__descriptor;
};
struct IOService_UpdateReport_Msg_With_Content
{
    IORPCMessageMach           mach;
    mach_msg_port_descriptor_t __object__descriptor;
    mach_msg_ool_descriptor_t  channels__descriptor;
    mach_msg_port_descriptor_t buffer__descriptor;
    unsigned char content[sizeof(IOService_UpdateReport_Msg_Content)];
};
#pragma pack()
#define IOService_UpdateReport_Msg_ObjRefs (3)

struct IOService_UpdateReport_Rpl_Content
{
    IORPCMessage __hdr;
    unsigned int  outElementCount;
};
#pragma pack(4)
struct IOService_UpdateReport_Rpl
{
    IORPCMessageMach           mach;
};
struct IOService_UpdateReport_Rpl_With_Content
{
    IORPCMessageMach           mach;
    unsigned char content[sizeof(IOService_UpdateReport_Rpl_Content)];
};
#pragma pack()
#define IOService_UpdateReport_Rpl_ObjRefs (0)


typedef union
{
    const IORPC rpc;
    struct
    {
        const struct IOService_UpdateReport_Msg_With_Content * message;
        struct IOService_UpdateReport_Rpl_With_Content       * reply;
        uint32_t sendSize;
        uint32_t replySize;
    };
} IOService_UpdateReport_Invocation;
struct IOService_ConfigureReport_Msg_Content
{
    IORPCMessage __hdr;
    OSObjectRef  __object;
    OSData * channels;
#if !defined(__LP64__)
    uint32_t __channelsPad;
#endif /* !defined(__LP64__) */
    uint32_t  action;
};
#pragma pack(4)
struct IOService_ConfigureReport_Msg
{
    IORPCMessageMach           mach;
    mach_msg_port_descriptor_t __object__descriptor;
    mach_msg_ool_descriptor_t  channels__descriptor;
};
struct IOService_ConfigureReport_Msg_With_Content
{
    IORPCMessageMach           mach;
    mach_msg_port_descriptor_t __object__descriptor;
    mach_msg_ool_descriptor_t  channels__descriptor;
    unsigned char content[sizeof(IOService_ConfigureReport_Msg_Content)];
};
#pragma pack()
#define IOService_ConfigureReport_Msg_ObjRefs (2)

struct IOService_ConfigureReport_Rpl_Content
{
    IORPCMessage __hdr;
    unsigned int  outCount;
};
#pragma pack(4)
struct IOService_ConfigureReport_Rpl
{
    IORPCMessageMach           mach;
};
struct IOService_ConfigureReport_Rpl_With_Content
{
    IORPCMessageMach           mach;
    unsigned char content[sizeof(IOService_ConfigureReport_Rpl_Content)];
};
#pragma pack()
#define IOService_ConfigureReport_Rpl_ObjRefs (0)


typedef union
{
    const IORPC rpc;
    struct
    {
        const struct IOService_ConfigureReport_Msg_With_Content * message;
        struct IOService_ConfigureReport_Rpl_With_Content       * reply;
        uint32_t sendSize;
        uint32_t replySize;
    };
} IOService_ConfigureReport_Invocation;
struct IOService_SetLegend_Msg_Content
{
    IORPCMessage __hdr;
    OSObjectRef  __object;
    OSArray * legend;
#if !defined(__LP64__)
    uint32_t __legendPad;
#endif /* !defined(__LP64__) */
    bool  is_public;
};
#pragma pack(4)
struct IOService_SetLegend_Msg
{
    IORPCMessageMach           mach;
    mach_msg_port_descriptor_t __object__descriptor;
    mach_msg_ool_descriptor_t  legend__descriptor;
};
struct IOService_SetLegend_Msg_With_Content
{
    IORPCMessageMach           mach;
    mach_msg_port_descriptor_t __object__descriptor;
    mach_msg_ool_descriptor_t  legend__descriptor;
    unsigned char content[sizeof(IOService_SetLegend_Msg_Content)];
};
#pragma pack()
#define IOService_SetLegend_Msg_ObjRefs (2)

struct IOService_SetLegend_Rpl_Content
{
    IORPCMessage __hdr;
};
#pragma pack(4)
struct IOService_SetLegend_Rpl
{
    IORPCMessageMach           mach;
};
struct IOService_SetLegend_Rpl_With_Content
{
    IORPCMessageMach           mach;
    unsigned char content[sizeof(IOService_SetLegend_Rpl_Content)];
};
#pragma pack()
#define IOService_SetLegend_Rpl_ObjRefs (0)


typedef union
{
    const IORPC rpc;
    struct
    {
        const struct IOService_SetLegend_Msg_With_Content * message;
        struct IOService_SetLegend_Rpl_With_Content       * reply;
        uint32_t sendSize;
        uint32_t replySize;
    };
} IOService_SetLegend_Invocation;
struct IOService_CopyName_Msg_Content
{
    IORPCMessage __hdr;
    OSObjectRef  __object;
};
#pragma pack(4)
struct IOService_CopyName_Msg
{
    IORPCMessageMach           mach;
    mach_msg_port_descriptor_t __object__descriptor;
};
struct IOService_CopyName_Msg_With_Content
{
    IORPCMessageMach           mach;
    mach_msg_port_descriptor_t __object__descriptor;
    unsigned char content[sizeof(IOService_CopyName_Msg_Content)];
};
#pragma pack()
#define IOService_CopyName_Msg_ObjRefs (1)

struct IOService_CopyName_Rpl_Content
{
    IORPCMessage __hdr;
    OSString * name;
#if !defined(__LP64__)
    uint32_t __namePad;
#endif /* !defined(__LP64__) */
};
#pragma pack(4)
struct IOService_CopyName_Rpl
{
    IORPCMessageMach           mach;
    mach_msg_ool_descriptor_t  name__descriptor;
};
struct IOService_CopyName_Rpl_With_Content
{
    IORPCMessageMach           mach;
    mach_msg_ool_descriptor_t  name__descriptor;
    unsigned char content[sizeof(IOService_CopyName_Rpl_Content)];
};
#pragma pack()
#define IOService_CopyName_Rpl_ObjRefs (1)


typedef union
{
    const IORPC rpc;
    struct
    {
        const struct IOService_CopyName_Msg_With_Content * message;
        struct IOService_CopyName_Rpl_With_Content       * reply;
        uint32_t sendSize;
        uint32_t replySize;
    };
} IOService_CopyName_Invocation;
struct IOService_StringFromReturn_Msg_Content
{
    IORPCMessage __hdr;
    OSObjectRef  __object;
    IOReturn  retval;
};
#pragma pack(4)
struct IOService_StringFromReturn_Msg
{
    IORPCMessageMach           mach;
    mach_msg_port_descriptor_t __object__descriptor;
};
struct IOService_StringFromReturn_Msg_With_Content
{
    IORPCMessageMach           mach;
    mach_msg_port_descriptor_t __object__descriptor;
    unsigned char content[sizeof(IOService_StringFromReturn_Msg_Content)];
};
#pragma pack()
#define IOService_StringFromReturn_Msg_ObjRefs (1)

struct IOService_StringFromReturn_Rpl_Content
{
    IORPCMessage __hdr;
    OSString * str;
#if !defined(__LP64__)
    uint32_t __strPad;
#endif /* !defined(__LP64__) */
};
#pragma pack(4)
struct IOService_StringFromReturn_Rpl
{
    IORPCMessageMach           mach;
    mach_msg_ool_descriptor_t  str__descriptor;
};
struct IOService_StringFromReturn_Rpl_With_Content
{
    IORPCMessageMach           mach;
    mach_msg_ool_descriptor_t  str__descriptor;
    unsigned char content[sizeof(IOService_StringFromReturn_Rpl_Content)];
};
#pragma pack()
#define IOService_StringFromReturn_Rpl_ObjRefs (1)


typedef union
{
    const IORPC rpc;
    struct
    {
        const struct IOService_StringFromReturn_Msg_With_Content * message;
        struct IOService_StringFromReturn_Rpl_With_Content       * reply;
        uint32_t sendSize;
        uint32_t replySize;
    };
} IOService_StringFromReturn_Invocation;
struct IOService__ClaimSystemWakeEvent_Msg_Content
{
    IORPCMessage __hdr;
    OSObjectRef  __object;
    OSObjectRef  device;
    OSContainer * details;
#if !defined(__LP64__)
    uint32_t __detailsPad;
#endif /* !defined(__LP64__) */
    uint64_t  flags;
    const char *  reason;
#if !defined(__LP64__)
    uint32_t __reasonPad;
#endif /* !defined(__LP64__) */
    char __reason[128];
};
#pragma pack(4)
struct IOService__ClaimSystemWakeEvent_Msg
{
    IORPCMessageMach           mach;
    mach_msg_port_descriptor_t __object__descriptor;
    mach_msg_port_descriptor_t device__descriptor;
    mach_msg_ool_descriptor_t  details__descriptor;
};
struct IOService__ClaimSystemWakeEvent_Msg_With_Content
{
    IORPCMessageMach           mach;
    mach_msg_port_descriptor_t __object__descriptor;
    mach_msg_port_descriptor_t device__descriptor;
    mach_msg_ool_descriptor_t  details__descriptor;
    unsigned char content[sizeof(IOService__ClaimSystemWakeEvent_Msg_Content)];
};
#pragma pack()
#define IOService__ClaimSystemWakeEvent_Msg_ObjRefs (3)

struct IOService__ClaimSystemWakeEvent_Rpl_Content
{
    IORPCMessage __hdr;
};
#pragma pack(4)
struct IOService__ClaimSystemWakeEvent_Rpl
{
    IORPCMessageMach           mach;
};
struct IOService__ClaimSystemWakeEvent_Rpl_With_Content
{
    IORPCMessageMach           mach;
    unsigned char content[sizeof(IOService__ClaimSystemWakeEvent_Rpl_Content)];
};
#pragma pack()
#define IOService__ClaimSystemWakeEvent_Rpl_ObjRefs (0)


typedef union
{
    const IORPC rpc;
    struct
    {
        const struct IOService__ClaimSystemWakeEvent_Msg_With_Content * message;
        struct IOService__ClaimSystemWakeEvent_Rpl_With_Content       * reply;
        uint32_t sendSize;
        uint32_t replySize;
    };
} IOService__ClaimSystemWakeEvent_Invocation;
struct IOService_UserSetProperties_Msg_Content
{
    IORPCMessage __hdr;
    OSObjectRef  __object;
    OSContainer * properties;
#if !defined(__LP64__)
    uint32_t __propertiesPad;
#endif /* !defined(__LP64__) */
};
#pragma pack(4)
struct IOService_UserSetProperties_Msg
{
    IORPCMessageMach           mach;
    mach_msg_port_descriptor_t __object__descriptor;
    mach_msg_ool_descriptor_t  properties__descriptor;
};
struct IOService_UserSetProperties_Msg_With_Content
{
    IORPCMessageMach           mach;
    mach_msg_port_descriptor_t __object__descriptor;
    mach_msg_ool_descriptor_t  properties__descriptor;
    unsigned char content[sizeof(IOService_UserSetProperties_Msg_Content)];
};
#pragma pack()
#define IOService_UserSetProperties_Msg_ObjRefs (2)

struct IOService_UserSetProperties_Rpl_Content
{
    IORPCMessage __hdr;
};
#pragma pack(4)
struct IOService_UserSetProperties_Rpl
{
    IORPCMessageMach           mach;
};
struct IOService_UserSetProperties_Rpl_With_Content
{
    IORPCMessageMach           mach;
    unsigned char content[sizeof(IOService_UserSetProperties_Rpl_Content)];
};
#pragma pack()
#define IOService_UserSetProperties_Rpl_ObjRefs (0)


typedef union
{
    const IORPC rpc;
    struct
    {
        const struct IOService_UserSetProperties_Msg_With_Content * message;
        struct IOService_UserSetProperties_Rpl_With_Content       * reply;
        uint32_t sendSize;
        uint32_t replySize;
    };
} IOService_UserSetProperties_Invocation;
struct IOService_RemoveProperty_Msg_Content
{
    IORPCMessage __hdr;
    OSObjectRef  __object;
    OSString * propertyName;
#if !defined(__LP64__)
    uint32_t __propertyNamePad;
#endif /* !defined(__LP64__) */
};
#pragma pack(4)
struct IOService_RemoveProperty_Msg
{
    IORPCMessageMach           mach;
    mach_msg_port_descriptor_t __object__descriptor;
    mach_msg_ool_descriptor_t  propertyName__descriptor;
};
struct IOService_RemoveProperty_Msg_With_Content
{
    IORPCMessageMach           mach;
    mach_msg_port_descriptor_t __object__descriptor;
    mach_msg_ool_descriptor_t  propertyName__descriptor;
    unsigned char content[sizeof(IOService_RemoveProperty_Msg_Content)];
};
#pragma pack()
#define IOService_RemoveProperty_Msg_ObjRefs (2)

struct IOService_RemoveProperty_Rpl_Content
{
    IORPCMessage __hdr;
};
#pragma pack(4)
struct IOService_RemoveProperty_Rpl
{
    IORPCMessageMach           mach;
};
struct IOService_RemoveProperty_Rpl_With_Content
{
    IORPCMessageMach           mach;
    unsigned char content[sizeof(IOService_RemoveProperty_Rpl_Content)];
};
#pragma pack()
#define IOService_RemoveProperty_Rpl_ObjRefs (0)


typedef union
{
    const IORPC rpc;
    struct
    {
        const struct IOService_RemoveProperty_Msg_With_Content * message;
        struct IOService_RemoveProperty_Rpl_With_Content       * reply;
        uint32_t sendSize;
        uint32_t replySize;
    };
} IOService_RemoveProperty_Invocation;
struct IOService_CopySystemStateNotificationService_Msg_Content
{
    IORPCMessage __hdr;
    OSObjectRef  __object;
};
#pragma pack(4)
struct IOService_CopySystemStateNotificationService_Msg
{
    IORPCMessageMach           mach;
    mach_msg_port_descriptor_t __object__descriptor;
};
struct IOService_CopySystemStateNotificationService_Msg_With_Content
{
    IORPCMessageMach           mach;
    mach_msg_port_descriptor_t __object__descriptor;
    unsigned char content[sizeof(IOService_CopySystemStateNotificationService_Msg_Content)];
};
#pragma pack()
#define IOService_CopySystemStateNotificationService_Msg_ObjRefs (1)

struct IOService_CopySystemStateNotificationService_Rpl_Content
{
    IORPCMessage __hdr;
    OSObjectRef  service;
};
#pragma pack(4)
struct IOService_CopySystemStateNotificationService_Rpl
{
    IORPCMessageMach           mach;
    mach_msg_port_descriptor_t service__descriptor;
};
struct IOService_CopySystemStateNotificationService_Rpl_With_Content
{
    IORPCMessageMach           mach;
    mach_msg_port_descriptor_t service__descriptor;
    unsigned char content[sizeof(IOService_CopySystemStateNotificationService_Rpl_Content)];
};
#pragma pack()
#define IOService_CopySystemStateNotificationService_Rpl_ObjRefs (1)


typedef union
{
    const IORPC rpc;
    struct
    {
        const struct IOService_CopySystemStateNotificationService_Msg_With_Content * message;
        struct IOService_CopySystemStateNotificationService_Rpl_With_Content       * reply;
        uint32_t sendSize;
        uint32_t replySize;
    };
} IOService_CopySystemStateNotificationService_Invocation;
struct IOService_StateNotificationItemCreate_Msg_Content
{
    IORPCMessage __hdr;
    OSObjectRef  __object;
    OSString * itemName;
#if !defined(__LP64__)
    uint32_t __itemNamePad;
#endif /* !defined(__LP64__) */
    OSDictionary * schema;
#if !defined(__LP64__)
    uint32_t __schemaPad;
#endif /* !defined(__LP64__) */
};
#pragma pack(4)
struct IOService_StateNotificationItemCreate_Msg
{
    IORPCMessageMach           mach;
    mach_msg_port_descriptor_t __object__descriptor;
    mach_msg_ool_descriptor_t  itemName__descriptor;
    mach_msg_ool_descriptor_t  schema__descriptor;
};
struct IOService_StateNotificationItemCreate_Msg_With_Content
{
    IORPCMessageMach           mach;
    mach_msg_port_descriptor_t __object__descriptor;
    mach_msg_ool_descriptor_t  itemName__descriptor;
    mach_msg_ool_descriptor_t  schema__descriptor;
    unsigned char content[sizeof(IOService_StateNotificationItemCreate_Msg_Content)];
};
#pragma pack()
#define IOService_StateNotificationItemCreate_Msg_ObjRefs (3)

struct IOService_StateNotificationItemCreate_Rpl_Content
{
    IORPCMessage __hdr;
};
#pragma pack(4)
struct IOService_StateNotificationItemCreate_Rpl
{
    IORPCMessageMach           mach;
};
struct IOService_StateNotificationItemCreate_Rpl_With_Content
{
    IORPCMessageMach           mach;
    unsigned char content[sizeof(IOService_StateNotificationItemCreate_Rpl_Content)];
};
#pragma pack()
#define IOService_StateNotificationItemCreate_Rpl_ObjRefs (0)


typedef union
{
    const IORPC rpc;
    struct
    {
        const struct IOService_StateNotificationItemCreate_Msg_With_Content * message;
        struct IOService_StateNotificationItemCreate_Rpl_With_Content       * reply;
        uint32_t sendSize;
        uint32_t replySize;
    };
} IOService_StateNotificationItemCreate_Invocation;
struct IOService_StateNotificationItemSet_Msg_Content
{
    IORPCMessage __hdr;
    OSObjectRef  __object;
    OSString * itemName;
#if !defined(__LP64__)
    uint32_t __itemNamePad;
#endif /* !defined(__LP64__) */
    OSDictionary * value;
#if !defined(__LP64__)
    uint32_t __valuePad;
#endif /* !defined(__LP64__) */
};
#pragma pack(4)
struct IOService_StateNotificationItemSet_Msg
{
    IORPCMessageMach           mach;
    mach_msg_port_descriptor_t __object__descriptor;
    mach_msg_ool_descriptor_t  itemName__descriptor;
    mach_msg_ool_descriptor_t  value__descriptor;
};
struct IOService_StateNotificationItemSet_Msg_With_Content
{
    IORPCMessageMach           mach;
    mach_msg_port_descriptor_t __object__descriptor;
    mach_msg_ool_descriptor_t  itemName__descriptor;
    mach_msg_ool_descriptor_t  value__descriptor;
    unsigned char content[sizeof(IOService_StateNotificationItemSet_Msg_Content)];
};
#pragma pack()
#define IOService_StateNotificationItemSet_Msg_ObjRefs (3)

struct IOService_StateNotificationItemSet_Rpl_Content
{
    IORPCMessage __hdr;
};
#pragma pack(4)
struct IOService_StateNotificationItemSet_Rpl
{
    IORPCMessageMach           mach;
};
struct IOService_StateNotificationItemSet_Rpl_With_Content
{
    IORPCMessageMach           mach;
    unsigned char content[sizeof(IOService_StateNotificationItemSet_Rpl_Content)];
};
#pragma pack()
#define IOService_StateNotificationItemSet_Rpl_ObjRefs (0)


typedef union
{
    const IORPC rpc;
    struct
    {
        const struct IOService_StateNotificationItemSet_Msg_With_Content * message;
        struct IOService_StateNotificationItemSet_Rpl_With_Content       * reply;
        uint32_t sendSize;
        uint32_t replySize;
    };
} IOService_StateNotificationItemSet_Invocation;
struct IOService_StateNotificationItemCopy_Msg_Content
{
    IORPCMessage __hdr;
    OSObjectRef  __object;
    OSString * itemName;
#if !defined(__LP64__)
    uint32_t __itemNamePad;
#endif /* !defined(__LP64__) */
};
#pragma pack(4)
struct IOService_StateNotificationItemCopy_Msg
{
    IORPCMessageMach           mach;
    mach_msg_port_descriptor_t __object__descriptor;
    mach_msg_ool_descriptor_t  itemName__descriptor;
};
struct IOService_StateNotificationItemCopy_Msg_With_Content
{
    IORPCMessageMach           mach;
    mach_msg_port_descriptor_t __object__descriptor;
    mach_msg_ool_descriptor_t  itemName__descriptor;
    unsigned char content[sizeof(IOService_StateNotificationItemCopy_Msg_Content)];
};
#pragma pack()
#define IOService_StateNotificationItemCopy_Msg_ObjRefs (2)

struct IOService_StateNotificationItemCopy_Rpl_Content
{
    IORPCMessage __hdr;
    OSDictionary * value;
#if !defined(__LP64__)
    uint32_t __valuePad;
#endif /* !defined(__LP64__) */
};
#pragma pack(4)
struct IOService_StateNotificationItemCopy_Rpl
{
    IORPCMessageMach           mach;
    mach_msg_ool_descriptor_t  value__descriptor;
};
struct IOService_StateNotificationItemCopy_Rpl_With_Content
{
    IORPCMessageMach           mach;
    mach_msg_ool_descriptor_t  value__descriptor;
    unsigned char content[sizeof(IOService_StateNotificationItemCopy_Rpl_Content)];
};
#pragma pack()
#define IOService_StateNotificationItemCopy_Rpl_ObjRefs (1)


typedef union
{
    const IORPC rpc;
    struct
    {
        const struct IOService_StateNotificationItemCopy_Msg_With_Content * message;
        struct IOService_StateNotificationItemCopy_Rpl_With_Content       * reply;
        uint32_t sendSize;
        uint32_t replySize;
    };
} IOService_StateNotificationItemCopy_Invocation;
struct IOService_Stop_async_Msg_Content
{
    IORPCMessage __hdr;
    OSObjectRef  __object;
    OSObjectRef  provider;
};
#pragma pack(4)
struct IOService_Stop_async_Msg
{
    IORPCMessageMach           mach;
    mach_msg_port_descriptor_t __object__descriptor;
    mach_msg_port_descriptor_t provider__descriptor;
};
struct IOService_Stop_async_Msg_With_Content
{
    IORPCMessageMach           mach;
    mach_msg_port_descriptor_t __object__descriptor;
    mach_msg_port_descriptor_t provider__descriptor;
    unsigned char content[sizeof(IOService_Stop_async_Msg_Content)];
};
#pragma pack()
#define IOService_Stop_async_Msg_ObjRefs (2)

struct IOService_Stop_async_Rpl_Content
{
    IORPCMessage __hdr;
};
#pragma pack(4)
struct IOService_Stop_async_Rpl
{
    IORPCMessageMach           mach;
};
struct IOService_Stop_async_Rpl_With_Content
{
    IORPCMessageMach           mach;
    unsigned char content[sizeof(IOService_Stop_async_Rpl_Content)];
};
#pragma pack()
#define IOService_Stop_async_Rpl_ObjRefs (0)


typedef union
{
    const IORPC rpc;
    struct
    {
        const struct IOService_Stop_async_Msg_With_Content * message;
        struct IOService_Stop_async_Rpl_With_Content       * reply;
        uint32_t sendSize;
        uint32_t replySize;
    };
} IOService_Stop_async_Invocation;
struct IOService__NewUserClient_Msg_Content
{
    IORPCMessage __hdr;
    OSObjectRef  __object;
    OSDictionary * entitlements;
#if !defined(__LP64__)
    uint32_t __entitlementsPad;
#endif /* !defined(__LP64__) */
    uint32_t  type;
};
#pragma pack(4)
struct IOService__NewUserClient_Msg
{
    IORPCMessageMach           mach;
    mach_msg_port_descriptor_t __object__descriptor;
    mach_msg_ool_descriptor_t  entitlements__descriptor;
};
struct IOService__NewUserClient_Msg_With_Content
{
    IORPCMessageMach           mach;
    mach_msg_port_descriptor_t __object__descriptor;
    mach_msg_ool_descriptor_t  entitlements__descriptor;
    unsigned char content[sizeof(IOService__NewUserClient_Msg_Content)];
};
#pragma pack()
#define IOService__NewUserClient_Msg_ObjRefs (2)

struct IOService__NewUserClient_Rpl_Content
{
    IORPCMessage __hdr;
    OSObjectRef  userClient;
};
#pragma pack(4)
struct IOService__NewUserClient_Rpl
{
    IORPCMessageMach           mach;
    mach_msg_port_descriptor_t userClient__descriptor;
};
struct IOService__NewUserClient_Rpl_With_Content
{
    IORPCMessageMach           mach;
    mach_msg_port_descriptor_t userClient__descriptor;
    unsigned char content[sizeof(IOService__NewUserClient_Rpl_Content)];
};
#pragma pack()
#define IOService__NewUserClient_Rpl_ObjRefs (1)


typedef union
{
    const IORPC rpc;
    struct
    {
        const struct IOService__NewUserClient_Msg_With_Content * message;
        struct IOService__NewUserClient_Rpl_With_Content       * reply;
        uint32_t sendSize;
        uint32_t replySize;
    };
} IOService__NewUserClient_Invocation;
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
extern OSMetaClass * gIOMemoryDescriptorMetaClass;
extern OSMetaClass * gIOBufferMemoryDescriptorMetaClass;
extern OSMetaClass * gIOUserClientMetaClass;
extern OSMetaClass * gOSActionMetaClass;
extern OSMetaClass * gIOServiceStateNotificationDispatchSourceMetaClass;
#endif /* !KERNEL */

#if !KERNEL

#define IOService_QueueNames  ""

#define IOService_MethodNames  ""

#define IOServiceMetaClass_MethodNames  ""

struct OSClassDescription_IOService_t
{
    OSClassDescription base;
    uint64_t           methodOptions[2 * 0];
    uint64_t           metaMethodOptions[2 * 0];
    char               queueNames[sizeof(IOService_QueueNames)];
    char               methodNames[sizeof(IOService_MethodNames)];
    char               metaMethodNames[sizeof(IOServiceMetaClass_MethodNames)];
};

const struct OSClassDescription_IOService_t
OSClassDescription_IOService =
{
    .base =
    {
        .descriptionSize         = sizeof(OSClassDescription_IOService_t),
        .name                    = "IOService",
        .superName               = "OSObject",
        .methodOptionsSize       = 2 * sizeof(uint64_t) * 0,
        .methodOptionsOffset     = __builtin_offsetof(struct OSClassDescription_IOService_t, methodOptions),
        .metaMethodOptionsSize   = 2 * sizeof(uint64_t) * 0,
        .metaMethodOptionsOffset = __builtin_offsetof(struct OSClassDescription_IOService_t, metaMethodOptions),
        .queueNamesSize       = sizeof(IOService_QueueNames),
        .queueNamesOffset     = __builtin_offsetof(struct OSClassDescription_IOService_t, queueNames),
        .methodNamesSize         = sizeof(IOService_MethodNames),
        .methodNamesOffset       = __builtin_offsetof(struct OSClassDescription_IOService_t, methodNames),
        .metaMethodNamesSize     = sizeof(IOServiceMetaClass_MethodNames),
        .metaMethodNamesOffset   = __builtin_offsetof(struct OSClassDescription_IOService_t, metaMethodNames),
        .flags                   = 1*kOSClassCanRemote,
        .resv1                   = {0},
    },
    .methodOptions =
    {
    },
    .metaMethodOptions =
    {
    },
    .queueNames      = IOService_QueueNames,
    .methodNames     = IOService_MethodNames,
    .metaMethodNames = IOServiceMetaClass_MethodNames,
};

OSMetaClass * gIOServiceMetaClass;

static kern_return_t
IOService_New(OSMetaClass * instance);

const OSClassLoadInformation
IOService_Class = 
{
    .description       = &OSClassDescription_IOService.base,
    .metaPointer       = &gIOServiceMetaClass,
    .version           = 1,
    .instanceSize      = sizeof(IOService),

    .resv2             = {0},

    .New               = &IOService_New,
    .resv3             = {0},

};

extern const void * const
gIOService_Declaration;
const void * const
gIOService_Declaration
__attribute__((used,visibility("hidden"),section("__DATA_CONST,__osclassinfo,regular,no_dead_strip"),no_sanitize("address")))
    = &IOService_Class;

static kern_return_t
IOService_New(OSMetaClass * instance)
{
    if (!new(instance) IOServiceMetaClass) return (kIOReturnNoMemory);
    return (kIOReturnSuccess);
}

kern_return_t
IOServiceMetaClass::New(OSObject * instance)
{
    if (!new(instance) IOService) return (kIOReturnNoMemory);
    return (kIOReturnSuccess);
}

#endif /* !KERNEL */

#if !KERNEL
#error Kernel-only experimental implementation
#endif
static_assert(sizeof(IOService_Start_Msg_With_Content) == 108, "wire layout");
static_assert(alignof(IOService_Start_Msg_With_Content) == 4, "wire layout");
static_assert(__builtin_offsetof(IOService_Start_Msg_With_Content,content) == 68, "wire layout");
static_assert(sizeof(IOService_Start_Rpl_With_Content) == 60, "wire layout");
static_assert(alignof(IOService_Start_Rpl_With_Content) == 4, "wire layout");
static_assert(__builtin_offsetof(IOService_Start_Rpl_With_Content,content) == 36, "wire layout");
static_assert(sizeof(IOService_Stop_Msg_With_Content) == 108, "wire layout");
static_assert(alignof(IOService_Stop_Msg_With_Content) == 4, "wire layout");
static_assert(__builtin_offsetof(IOService_Stop_Msg_With_Content,content) == 68, "wire layout");
static_assert(sizeof(IOService_Stop_Rpl_With_Content) == 60, "wire layout");
static_assert(alignof(IOService_Stop_Rpl_With_Content) == 4, "wire layout");
static_assert(__builtin_offsetof(IOService_Stop_Rpl_With_Content,content) == 36, "wire layout");
static_assert(sizeof(IOService_ClientCrashed_Msg_With_Content) == 116, "wire layout");
static_assert(alignof(IOService_ClientCrashed_Msg_With_Content) == 4, "wire layout");
static_assert(__builtin_offsetof(IOService_ClientCrashed_Msg_With_Content,content) == 68, "wire layout");
static_assert(sizeof(IOService_ClientCrashed_Rpl_With_Content) == 60, "wire layout");
static_assert(alignof(IOService_ClientCrashed_Rpl_With_Content) == 4, "wire layout");
static_assert(__builtin_offsetof(IOService_ClientCrashed_Rpl_With_Content,content) == 36, "wire layout");
static_assert(sizeof(IOService_GetRegistryEntryID_Msg_With_Content) == 84, "wire layout");
static_assert(alignof(IOService_GetRegistryEntryID_Msg_With_Content) == 4, "wire layout");
static_assert(__builtin_offsetof(IOService_GetRegistryEntryID_Msg_With_Content,content) == 52, "wire layout");
static_assert(sizeof(IOService_GetRegistryEntryID_Rpl_With_Content) == 68, "wire layout");
static_assert(alignof(IOService_GetRegistryEntryID_Rpl_With_Content) == 4, "wire layout");
static_assert(__builtin_offsetof(IOService_GetRegistryEntryID_Rpl_With_Content,content) == 36, "wire layout");
static_assert(sizeof(IOService_SetName_Msg_With_Content) == 220, "wire layout");
static_assert(alignof(IOService_SetName_Msg_With_Content) == 4, "wire layout");
static_assert(__builtin_offsetof(IOService_SetName_Msg_With_Content,content) == 52, "wire layout");
static_assert(sizeof(IOService_SetName_Rpl_With_Content) == 60, "wire layout");
static_assert(alignof(IOService_SetName_Rpl_With_Content) == 4, "wire layout");
static_assert(__builtin_offsetof(IOService_SetName_Rpl_With_Content,content) == 36, "wire layout");
static_assert(sizeof(IOService_RegisterService_Msg_With_Content) == 84, "wire layout");
static_assert(alignof(IOService_RegisterService_Msg_With_Content) == 4, "wire layout");
static_assert(__builtin_offsetof(IOService_RegisterService_Msg_With_Content,content) == 52, "wire layout");
static_assert(sizeof(IOService_RegisterService_Rpl_With_Content) == 60, "wire layout");
static_assert(alignof(IOService_RegisterService_Rpl_With_Content) == 4, "wire layout");
static_assert(__builtin_offsetof(IOService_RegisterService_Rpl_With_Content,content) == 36, "wire layout");
static_assert(sizeof(IOService_CreateDefaultDispatchQueue_Msg_With_Content) == 84, "wire layout");
static_assert(alignof(IOService_CreateDefaultDispatchQueue_Msg_With_Content) == 4, "wire layout");
static_assert(__builtin_offsetof(IOService_CreateDefaultDispatchQueue_Msg_With_Content,content) == 52, "wire layout");
static_assert(sizeof(IOService_CreateDefaultDispatchQueue_Rpl_With_Content) == 84, "wire layout");
static_assert(alignof(IOService_CreateDefaultDispatchQueue_Rpl_With_Content) == 4, "wire layout");
static_assert(__builtin_offsetof(IOService_CreateDefaultDispatchQueue_Rpl_With_Content,content) == 52, "wire layout");
static_assert(sizeof(IOService_CopyProperties_Msg_With_Content) == 84, "wire layout");
static_assert(alignof(IOService_CopyProperties_Msg_With_Content) == 4, "wire layout");
static_assert(__builtin_offsetof(IOService_CopyProperties_Msg_With_Content,content) == 52, "wire layout");
static_assert(sizeof(IOService_CopyProperties_Rpl_With_Content) == 84, "wire layout");
static_assert(alignof(IOService_CopyProperties_Rpl_With_Content) == 4, "wire layout");
static_assert(__builtin_offsetof(IOService_CopyProperties_Rpl_With_Content,content) == 52, "wire layout");
static_assert(sizeof(IOService_SearchProperty_Msg_With_Content) == 364, "wire layout");
static_assert(alignof(IOService_SearchProperty_Msg_With_Content) == 4, "wire layout");
static_assert(__builtin_offsetof(IOService_SearchProperty_Msg_With_Content,content) == 52, "wire layout");
static_assert(sizeof(IOService_SearchProperty_Rpl_With_Content) == 84, "wire layout");
static_assert(alignof(IOService_SearchProperty_Rpl_With_Content) == 4, "wire layout");
static_assert(__builtin_offsetof(IOService_SearchProperty_Rpl_With_Content,content) == 52, "wire layout");
static_assert(sizeof(IOService_SetProperties_Msg_With_Content) == 108, "wire layout");
static_assert(alignof(IOService_SetProperties_Msg_With_Content) == 4, "wire layout");
static_assert(__builtin_offsetof(IOService_SetProperties_Msg_With_Content,content) == 68, "wire layout");
static_assert(sizeof(IOService_SetProperties_Rpl_With_Content) == 60, "wire layout");
static_assert(alignof(IOService_SetProperties_Rpl_With_Content) == 4, "wire layout");
static_assert(__builtin_offsetof(IOService_SetProperties_Rpl_With_Content,content) == 36, "wire layout");
static_assert(sizeof(IOService_SetPowerState_Msg_With_Content) == 92, "wire layout");
static_assert(alignof(IOService_SetPowerState_Msg_With_Content) == 4, "wire layout");
static_assert(__builtin_offsetof(IOService_SetPowerState_Msg_With_Content,content) == 52, "wire layout");
static_assert(sizeof(IOService_SetPowerState_Rpl_With_Content) == 60, "wire layout");
static_assert(alignof(IOService_SetPowerState_Rpl_With_Content) == 4, "wire layout");
static_assert(__builtin_offsetof(IOService_SetPowerState_Rpl_With_Content,content) == 36, "wire layout");
static_assert(sizeof(IOService_ChangePowerState_Msg_With_Content) == 92, "wire layout");
static_assert(alignof(IOService_ChangePowerState_Msg_With_Content) == 4, "wire layout");
static_assert(__builtin_offsetof(IOService_ChangePowerState_Msg_With_Content,content) == 52, "wire layout");
static_assert(sizeof(IOService_ChangePowerState_Rpl_With_Content) == 60, "wire layout");
static_assert(alignof(IOService_ChangePowerState_Rpl_With_Content) == 4, "wire layout");
static_assert(__builtin_offsetof(IOService_ChangePowerState_Rpl_With_Content,content) == 36, "wire layout");
static_assert(sizeof(IOService_NewUserClient_Msg_With_Content) == 92, "wire layout");
static_assert(alignof(IOService_NewUserClient_Msg_With_Content) == 4, "wire layout");
static_assert(__builtin_offsetof(IOService_NewUserClient_Msg_With_Content,content) == 52, "wire layout");
static_assert(sizeof(IOService_NewUserClient_Rpl_With_Content) == 84, "wire layout");
static_assert(alignof(IOService_NewUserClient_Rpl_With_Content) == 4, "wire layout");
static_assert(__builtin_offsetof(IOService_NewUserClient_Rpl_With_Content,content) == 52, "wire layout");
static_assert(sizeof(IOService_Create_Msg_With_Content) == 244, "wire layout");
static_assert(alignof(IOService_Create_Msg_With_Content) == 4, "wire layout");
static_assert(__builtin_offsetof(IOService_Create_Msg_With_Content,content) == 68, "wire layout");
static_assert(sizeof(IOService_Create_Rpl_With_Content) == 84, "wire layout");
static_assert(alignof(IOService_Create_Rpl_With_Content) == 4, "wire layout");
static_assert(__builtin_offsetof(IOService_Create_Rpl_With_Content,content) == 52, "wire layout");
static_assert(sizeof(IOService_Terminate_Msg_With_Content) == 92, "wire layout");
static_assert(alignof(IOService_Terminate_Msg_With_Content) == 4, "wire layout");
static_assert(__builtin_offsetof(IOService_Terminate_Msg_With_Content,content) == 52, "wire layout");
static_assert(sizeof(IOService_Terminate_Rpl_With_Content) == 60, "wire layout");
static_assert(alignof(IOService_Terminate_Rpl_With_Content) == 4, "wire layout");
static_assert(__builtin_offsetof(IOService_Terminate_Rpl_With_Content,content) == 36, "wire layout");
static_assert(sizeof(IOService_CopyProviderProperties_Msg_With_Content) == 108, "wire layout");
static_assert(alignof(IOService_CopyProviderProperties_Msg_With_Content) == 4, "wire layout");
static_assert(__builtin_offsetof(IOService_CopyProviderProperties_Msg_With_Content,content) == 68, "wire layout");
static_assert(sizeof(IOService_CopyProviderProperties_Rpl_With_Content) == 84, "wire layout");
static_assert(alignof(IOService_CopyProviderProperties_Rpl_With_Content) == 4, "wire layout");
static_assert(__builtin_offsetof(IOService_CopyProviderProperties_Rpl_With_Content,content) == 52, "wire layout");
static_assert(sizeof(IOService_RequireMaxBusStall_Msg_With_Content) == 92, "wire layout");
static_assert(alignof(IOService_RequireMaxBusStall_Msg_With_Content) == 4, "wire layout");
static_assert(__builtin_offsetof(IOService_RequireMaxBusStall_Msg_With_Content,content) == 52, "wire layout");
static_assert(sizeof(IOService_RequireMaxBusStall_Rpl_With_Content) == 60, "wire layout");
static_assert(alignof(IOService_RequireMaxBusStall_Rpl_With_Content) == 4, "wire layout");
static_assert(__builtin_offsetof(IOService_RequireMaxBusStall_Rpl_With_Content,content) == 36, "wire layout");
static_assert(sizeof(IOService_AdjustBusy_Msg_With_Content) == 92, "wire layout");
static_assert(alignof(IOService_AdjustBusy_Msg_With_Content) == 4, "wire layout");
static_assert(__builtin_offsetof(IOService_AdjustBusy_Msg_With_Content,content) == 52, "wire layout");
static_assert(sizeof(IOService_AdjustBusy_Rpl_With_Content) == 60, "wire layout");
static_assert(alignof(IOService_AdjustBusy_Rpl_With_Content) == 4, "wire layout");
static_assert(__builtin_offsetof(IOService_AdjustBusy_Rpl_With_Content,content) == 36, "wire layout");
static_assert(sizeof(IOService_GetBusyState_Msg_With_Content) == 84, "wire layout");
static_assert(alignof(IOService_GetBusyState_Msg_With_Content) == 4, "wire layout");
static_assert(__builtin_offsetof(IOService_GetBusyState_Msg_With_Content,content) == 52, "wire layout");
static_assert(sizeof(IOService_GetBusyState_Rpl_With_Content) == 68, "wire layout");
static_assert(alignof(IOService_GetBusyState_Rpl_With_Content) == 4, "wire layout");
static_assert(__builtin_offsetof(IOService_GetBusyState_Rpl_With_Content,content) == 36, "wire layout");
static_assert(sizeof(IOService_CoreAnalyticsSendEvent_Msg_With_Content) == 140, "wire layout");
static_assert(alignof(IOService_CoreAnalyticsSendEvent_Msg_With_Content) == 4, "wire layout");
static_assert(__builtin_offsetof(IOService_CoreAnalyticsSendEvent_Msg_With_Content,content) == 84, "wire layout");
static_assert(sizeof(IOService_CoreAnalyticsSendEvent_Rpl_With_Content) == 60, "wire layout");
static_assert(alignof(IOService_CoreAnalyticsSendEvent_Rpl_With_Content) == 4, "wire layout");
static_assert(__builtin_offsetof(IOService_CoreAnalyticsSendEvent_Rpl_With_Content,content) == 36, "wire layout");
static_assert(sizeof(IOService_UpdateReport_Msg_With_Content) == 156, "wire layout");
static_assert(alignof(IOService_UpdateReport_Msg_With_Content) == 4, "wire layout");
static_assert(__builtin_offsetof(IOService_UpdateReport_Msg_With_Content,content) == 84, "wire layout");
static_assert(sizeof(IOService_UpdateReport_Rpl_With_Content) == 68, "wire layout");
static_assert(alignof(IOService_UpdateReport_Rpl_With_Content) == 4, "wire layout");
static_assert(__builtin_offsetof(IOService_UpdateReport_Rpl_With_Content,content) == 36, "wire layout");
static_assert(sizeof(IOService_ConfigureReport_Msg_With_Content) == 116, "wire layout");
static_assert(alignof(IOService_ConfigureReport_Msg_With_Content) == 4, "wire layout");
static_assert(__builtin_offsetof(IOService_ConfigureReport_Msg_With_Content,content) == 68, "wire layout");
static_assert(sizeof(IOService_ConfigureReport_Rpl_With_Content) == 68, "wire layout");
static_assert(alignof(IOService_ConfigureReport_Rpl_With_Content) == 4, "wire layout");
static_assert(__builtin_offsetof(IOService_ConfigureReport_Rpl_With_Content,content) == 36, "wire layout");
static_assert(sizeof(IOService_SetLegend_Msg_With_Content) == 116, "wire layout");
static_assert(alignof(IOService_SetLegend_Msg_With_Content) == 4, "wire layout");
static_assert(__builtin_offsetof(IOService_SetLegend_Msg_With_Content,content) == 68, "wire layout");
static_assert(sizeof(IOService_SetLegend_Rpl_With_Content) == 60, "wire layout");
static_assert(alignof(IOService_SetLegend_Rpl_With_Content) == 4, "wire layout");
static_assert(__builtin_offsetof(IOService_SetLegend_Rpl_With_Content,content) == 36, "wire layout");
static_assert(sizeof(IOService_CopyName_Msg_With_Content) == 84, "wire layout");
static_assert(alignof(IOService_CopyName_Msg_With_Content) == 4, "wire layout");
static_assert(__builtin_offsetof(IOService_CopyName_Msg_With_Content,content) == 52, "wire layout");
static_assert(sizeof(IOService_CopyName_Rpl_With_Content) == 84, "wire layout");
static_assert(alignof(IOService_CopyName_Rpl_With_Content) == 4, "wire layout");
static_assert(__builtin_offsetof(IOService_CopyName_Rpl_With_Content,content) == 52, "wire layout");
static_assert(sizeof(IOService_StringFromReturn_Msg_With_Content) == 92, "wire layout");
static_assert(alignof(IOService_StringFromReturn_Msg_With_Content) == 4, "wire layout");
static_assert(__builtin_offsetof(IOService_StringFromReturn_Msg_With_Content,content) == 52, "wire layout");
static_assert(sizeof(IOService_StringFromReturn_Rpl_With_Content) == 84, "wire layout");
static_assert(alignof(IOService_StringFromReturn_Rpl_With_Content) == 4, "wire layout");
static_assert(__builtin_offsetof(IOService_StringFromReturn_Rpl_With_Content,content) == 52, "wire layout");
static_assert(sizeof(IOService__ClaimSystemWakeEvent_Msg_With_Content) == 276, "wire layout");
static_assert(alignof(IOService__ClaimSystemWakeEvent_Msg_With_Content) == 4, "wire layout");
static_assert(__builtin_offsetof(IOService__ClaimSystemWakeEvent_Msg_With_Content,content) == 84, "wire layout");
static_assert(sizeof(IOService__ClaimSystemWakeEvent_Rpl_With_Content) == 60, "wire layout");
static_assert(alignof(IOService__ClaimSystemWakeEvent_Rpl_With_Content) == 4, "wire layout");
static_assert(__builtin_offsetof(IOService__ClaimSystemWakeEvent_Rpl_With_Content,content) == 36, "wire layout");
static_assert(sizeof(IOService_UserSetProperties_Msg_With_Content) == 108, "wire layout");
static_assert(alignof(IOService_UserSetProperties_Msg_With_Content) == 4, "wire layout");
static_assert(__builtin_offsetof(IOService_UserSetProperties_Msg_With_Content,content) == 68, "wire layout");
static_assert(sizeof(IOService_UserSetProperties_Rpl_With_Content) == 60, "wire layout");
static_assert(alignof(IOService_UserSetProperties_Rpl_With_Content) == 4, "wire layout");
static_assert(__builtin_offsetof(IOService_UserSetProperties_Rpl_With_Content,content) == 36, "wire layout");
static_assert(sizeof(IOService_RemoveProperty_Msg_With_Content) == 108, "wire layout");
static_assert(alignof(IOService_RemoveProperty_Msg_With_Content) == 4, "wire layout");
static_assert(__builtin_offsetof(IOService_RemoveProperty_Msg_With_Content,content) == 68, "wire layout");
static_assert(sizeof(IOService_RemoveProperty_Rpl_With_Content) == 60, "wire layout");
static_assert(alignof(IOService_RemoveProperty_Rpl_With_Content) == 4, "wire layout");
static_assert(__builtin_offsetof(IOService_RemoveProperty_Rpl_With_Content,content) == 36, "wire layout");
static_assert(sizeof(IOService_CopySystemStateNotificationService_Msg_With_Content) == 84, "wire layout");
static_assert(alignof(IOService_CopySystemStateNotificationService_Msg_With_Content) == 4, "wire layout");
static_assert(__builtin_offsetof(IOService_CopySystemStateNotificationService_Msg_With_Content,content) == 52, "wire layout");
static_assert(sizeof(IOService_CopySystemStateNotificationService_Rpl_With_Content) == 84, "wire layout");
static_assert(alignof(IOService_CopySystemStateNotificationService_Rpl_With_Content) == 4, "wire layout");
static_assert(__builtin_offsetof(IOService_CopySystemStateNotificationService_Rpl_With_Content,content) == 52, "wire layout");
static_assert(sizeof(IOService_StateNotificationItemCreate_Msg_With_Content) == 132, "wire layout");
static_assert(alignof(IOService_StateNotificationItemCreate_Msg_With_Content) == 4, "wire layout");
static_assert(__builtin_offsetof(IOService_StateNotificationItemCreate_Msg_With_Content,content) == 84, "wire layout");
static_assert(sizeof(IOService_StateNotificationItemCreate_Rpl_With_Content) == 60, "wire layout");
static_assert(alignof(IOService_StateNotificationItemCreate_Rpl_With_Content) == 4, "wire layout");
static_assert(__builtin_offsetof(IOService_StateNotificationItemCreate_Rpl_With_Content,content) == 36, "wire layout");
static_assert(sizeof(IOService_StateNotificationItemSet_Msg_With_Content) == 132, "wire layout");
static_assert(alignof(IOService_StateNotificationItemSet_Msg_With_Content) == 4, "wire layout");
static_assert(__builtin_offsetof(IOService_StateNotificationItemSet_Msg_With_Content,content) == 84, "wire layout");
static_assert(sizeof(IOService_StateNotificationItemSet_Rpl_With_Content) == 60, "wire layout");
static_assert(alignof(IOService_StateNotificationItemSet_Rpl_With_Content) == 4, "wire layout");
static_assert(__builtin_offsetof(IOService_StateNotificationItemSet_Rpl_With_Content,content) == 36, "wire layout");
static_assert(sizeof(IOService_StateNotificationItemCopy_Msg_With_Content) == 108, "wire layout");
static_assert(alignof(IOService_StateNotificationItemCopy_Msg_With_Content) == 4, "wire layout");
static_assert(__builtin_offsetof(IOService_StateNotificationItemCopy_Msg_With_Content,content) == 68, "wire layout");
static_assert(sizeof(IOService_StateNotificationItemCopy_Rpl_With_Content) == 84, "wire layout");
static_assert(alignof(IOService_StateNotificationItemCopy_Rpl_With_Content) == 4, "wire layout");
static_assert(__builtin_offsetof(IOService_StateNotificationItemCopy_Rpl_With_Content,content) == 52, "wire layout");
static_assert(sizeof(IOService_Stop_async_Msg_With_Content) == 108, "wire layout");
static_assert(alignof(IOService_Stop_async_Msg_With_Content) == 4, "wire layout");
static_assert(__builtin_offsetof(IOService_Stop_async_Msg_With_Content,content) == 68, "wire layout");
static_assert(sizeof(IOService_Stop_async_Rpl_With_Content) == 60, "wire layout");
static_assert(alignof(IOService_Stop_async_Rpl_With_Content) == 4, "wire layout");
static_assert(__builtin_offsetof(IOService_Stop_async_Rpl_With_Content,content) == 36, "wire layout");
static_assert(sizeof(IOService__NewUserClient_Msg_With_Content) == 116, "wire layout");
static_assert(alignof(IOService__NewUserClient_Msg_With_Content) == 4, "wire layout");
static_assert(__builtin_offsetof(IOService__NewUserClient_Msg_With_Content,content) == 68, "wire layout");
static_assert(sizeof(IOService__NewUserClient_Rpl_With_Content) == 84, "wire layout");
static_assert(alignof(IOService__NewUserClient_Rpl_With_Content) == 4, "wire layout");
static_assert(__builtin_offsetof(IOService__NewUserClient_Rpl_With_Content,content) == 52, "wire layout");
#define MESSAGE_CONTENT(__field) (requestContent.__field)

kern_return_t
IOService::Dispatch(const IORPC rpc)
{
    return _Dispatch(this, rpc);
}

kern_return_t
IOService::_Dispatch(IOService * self, const IORPC rpc)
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
        case IOService_Start_ID:
        {
            ret = IOService::Start_Invoke(rpc, self, +[](OSMetaClassBase *target, IOService * provider) -> kern_return_t { return static_cast<IOService *>(target)->Start_Impl(provider); });
            break;
        }
        case IOService_Stop_ID:
        {
            ret = IOService::Stop_Invoke(rpc, self, +[](OSMetaClassBase *target, IOService * provider) -> kern_return_t { return static_cast<IOService *>(target)->Stop_Impl(provider); });
            break;
        }
#if KERNEL
        case IOService_ClientCrashed_ID:
        {
            ret = IOService::ClientCrashed_Invoke(rpc, self, +[](OSMetaClassBase *target, IOService * client, uint64_t options) -> kern_return_t { return static_cast<IOService *>(target)->ClientCrashed_Impl(client, options); });
            break;
        }
#endif /* !KERNEL */
        case IOService_GetRegistryEntryID_ID:
        {
            ret = IOService::GetRegistryEntryID_Invoke(rpc, self, +[](OSMetaClassBase *target, uint64_t * registryEntryID) -> kern_return_t { return static_cast<IOService *>(target)->GetRegistryEntryID_Impl(registryEntryID); });
            break;
        }
#if KERNEL
        case IOService_SetName_ID:
        {
            ret = IOService::SetName_Invoke(rpc, self, +[](OSMetaClassBase *target, const char * name) -> kern_return_t { return static_cast<IOService *>(target)->SetName_Impl(name); });
            break;
        }
#endif /* !KERNEL */
#if KERNEL
        case IOService_RegisterService_ID:
        {
            ret = IOService::RegisterService_Invoke(rpc, self, +[](OSMetaClassBase *target) -> kern_return_t { return static_cast<IOService *>(target)->RegisterService_Impl(); });
            break;
        }
#endif /* !KERNEL */
        case OSObject_SetDispatchQueue_ID:
        {
            ret = OSObject::SetDispatchQueue_Invoke(rpc, self, +[](OSMetaClassBase *target, const char * name, IODispatchQueue * queue) -> kern_return_t { return static_cast<IOService *>(target)->SetDispatchQueue_Impl(name, queue); });
            break;
        }
#if KERNEL
        case OSObject_CopyDispatchQueue_ID:
        {
            ret = OSObject::CopyDispatchQueue_Invoke(rpc, self, +[](OSMetaClassBase *target, const char * name, IODispatchQueue ** queue) -> kern_return_t { return static_cast<IOService *>(target)->CopyDispatchQueue_Impl(name, queue); });
            break;
        }
#endif /* !KERNEL */
        case IOService_CreateDefaultDispatchQueue_ID:
        {
            ret = IOService::CreateDefaultDispatchQueue_Invoke(rpc, self, +[](OSMetaClassBase *target, IODispatchQueue ** queue) -> kern_return_t { return static_cast<IOService *>(target)->CreateDefaultDispatchQueue_Impl(queue); });
            break;
        }
#if KERNEL
        case IOService_CopyProperties_ID:
        {
            ret = IOService::CopyProperties_Invoke(rpc, self, +[](OSMetaClassBase *target, OSDictionary ** properties) -> kern_return_t { return static_cast<IOService *>(target)->CopyProperties_Impl(properties); });
            break;
        }
#endif /* !KERNEL */
#if KERNEL
        case IOService_SearchProperty_ID:
        {
            ret = IOService::SearchProperty_Invoke(rpc, self, +[](OSMetaClassBase *target, const char * name, const char * plane, uint64_t options, OSContainer ** property) -> kern_return_t { return static_cast<IOService *>(target)->SearchProperty_Impl(name, plane, options, property); });
            break;
        }
#endif /* !KERNEL */
#if KERNEL
        case IOService_SetProperties_ID:
        {
            ret = IOService::SetProperties_Invoke(rpc, self, +[](OSMetaClassBase *target, OSDictionary * properties) -> kern_return_t { return static_cast<IOService *>(target)->SetProperties_Impl(properties); });
            break;
        }
#endif /* !KERNEL */
        case IOService_SetPowerState_ID:
        {
            ret = IOService::SetPowerState_Invoke(rpc, self, +[](OSMetaClassBase *target, uint32_t powerFlags) -> kern_return_t { return static_cast<IOService *>(target)->SetPowerState_Impl(powerFlags); });
            break;
        }
#if KERNEL
        case IOService_ChangePowerState_ID:
        {
            ret = IOService::ChangePowerState_Invoke(rpc, self, +[](OSMetaClassBase *target, uint32_t powerFlags) -> kern_return_t { return static_cast<IOService *>(target)->ChangePowerState_Impl(powerFlags); });
            break;
        }
#endif /* !KERNEL */
#if KERNEL
        case IOService_NewUserClient_ID:
        {
            ret = IOService::NewUserClient_Invoke(rpc, self, +[](OSMetaClassBase *target, uint32_t type, IOUserClient ** userClient) -> kern_return_t { return static_cast<IOService *>(target)->NewUserClient_Impl(type, userClient); });
            break;
        }
#endif /* !KERNEL */
        case IOService_Create_ID:
        {
            ret = IOService::Create_Invoke(rpc, self, +[](OSMetaClassBase *target, IOService * provider, const char * propertiesKey, IOService ** result) -> kern_return_t { return static_cast<IOService *>(target)->Create_Impl(provider, propertiesKey, result); });
            break;
        }
#if KERNEL
        case IOService_Terminate_ID:
        {
            ret = IOService::Terminate_Invoke(rpc, self, +[](OSMetaClassBase *target, uint64_t options) -> kern_return_t { return static_cast<IOService *>(target)->Terminate_Impl(options); });
            break;
        }
#endif /* !KERNEL */
#if KERNEL
        case IOService_CopyProviderProperties_ID:
        {
            ret = IOService::CopyProviderProperties_Invoke(rpc, self, +[](OSMetaClassBase *target, OSArray * propertyKeys, OSArray ** properties) -> kern_return_t { return static_cast<IOService *>(target)->CopyProviderProperties_Impl(propertyKeys, properties); });
            break;
        }
#endif /* !KERNEL */
#if KERNEL
        case IOService_RequireMaxBusStall_ID:
        {
            ret = IOService::RequireMaxBusStall_Invoke(rpc, self, +[](OSMetaClassBase *target, uint64_t maxBusStall) -> kern_return_t { return static_cast<IOService *>(target)->RequireMaxBusStall_Impl(maxBusStall); });
            break;
        }
#endif /* !KERNEL */
#if KERNEL
        case IOService_AdjustBusy_ID:
        {
            ret = IOService::AdjustBusy_Invoke(rpc, self, +[](OSMetaClassBase *target, int32_t delta) -> kern_return_t { return static_cast<IOService *>(target)->AdjustBusy_Impl(delta); });
            break;
        }
#endif /* !KERNEL */
#if KERNEL
        case IOService_GetBusyState_ID:
        {
            ret = IOService::GetBusyState_Invoke(rpc, self, +[](OSMetaClassBase *target, uint32_t * busyState) -> kern_return_t { return static_cast<IOService *>(target)->GetBusyState_Impl(busyState); });
            break;
        }
#endif /* !KERNEL */
#if KERNEL
        case IOService_CoreAnalyticsSendEvent_ID:
        {
            ret = IOService::CoreAnalyticsSendEvent_Invoke(rpc, self, +[](OSMetaClassBase *target, uint64_t options, OSString * eventName, OSDictionary * eventPayload) -> kern_return_t { return static_cast<IOService *>(target)->CoreAnalyticsSendEvent_Impl(options, eventName, eventPayload); });
            break;
        }
#endif /* !KERNEL */
#if KERNEL
        case IOService_UpdateReport_ID:
        {
            ret = IOService::UpdateReport_Invoke(rpc, self, +[](OSMetaClassBase *target, OSData * channels, uint32_t action, uint32_t * outElementCount, uint64_t offset, uint64_t capacity, IOMemoryDescriptor * buffer) -> kern_return_t { return static_cast<IOService *>(target)->UpdateReport_Impl(channels, action, outElementCount, offset, capacity, buffer); });
            break;
        }
#endif /* !KERNEL */
#if KERNEL
        case IOService_ConfigureReport_ID:
        {
            ret = IOService::ConfigureReport_Invoke(rpc, self, +[](OSMetaClassBase *target, OSData * channels, uint32_t action, uint32_t * outCount) -> kern_return_t { return static_cast<IOService *>(target)->ConfigureReport_Impl(channels, action, outCount); });
            break;
        }
#endif /* !KERNEL */
#if KERNEL
        case IOService_SetLegend_ID:
        {
            ret = IOService::SetLegend_Invoke(rpc, self, +[](OSMetaClassBase *target, OSArray * legend, bool is_public) -> kern_return_t { return static_cast<IOService *>(target)->SetLegend_Impl(legend, is_public); });
            break;
        }
#endif /* !KERNEL */
#if KERNEL
        case IOService_CopyName_ID:
        {
            ret = IOService::CopyName_Invoke(rpc, self, +[](OSMetaClassBase *target, OSString ** name) -> kern_return_t { return static_cast<IOService *>(target)->CopyName_Impl(name); });
            break;
        }
#endif /* !KERNEL */
#if KERNEL
        case IOService_StringFromReturn_ID:
        {
            ret = IOService::StringFromReturn_Invoke(rpc, self, +[](OSMetaClassBase *target, IOReturn retval, OSString ** str) -> kern_return_t { return static_cast<IOService *>(target)->StringFromReturn_Impl(retval, str); });
            break;
        }
#endif /* !KERNEL */
#if KERNEL
        case IOService__ClaimSystemWakeEvent_ID:
        {
            ret = IOService::_ClaimSystemWakeEvent_Invoke(rpc, self, +[](OSMetaClassBase *target, IOService * device, uint64_t flags, const char * reason, OSContainer * details) -> kern_return_t { return static_cast<IOService *>(target)->_ClaimSystemWakeEvent_Impl(device, flags, reason, details); });
            break;
        }
#endif /* !KERNEL */
        case IOService_UserSetProperties_ID:
        {
            ret = IOService::UserSetProperties_Invoke(rpc, self, +[](OSMetaClassBase *target, OSContainer * properties) -> kern_return_t { return static_cast<IOService *>(target)->UserSetProperties_Impl(properties); });
            break;
        }
#if KERNEL
        case IOService_RemoveProperty_ID:
        {
            ret = IOService::RemoveProperty_Invoke(rpc, self, +[](OSMetaClassBase *target, OSString * propertyName) -> kern_return_t { return static_cast<IOService *>(target)->RemoveProperty_Impl(propertyName); });
            break;
        }
#endif /* !KERNEL */
#if KERNEL
        case IOService_CopySystemStateNotificationService_ID:
        {
            ret = IOService::CopySystemStateNotificationService_Invoke(rpc, self, +[](OSMetaClassBase *target, IOService ** service) -> kern_return_t { return static_cast<IOService *>(target)->CopySystemStateNotificationService_Impl(service); });
            break;
        }
#endif /* !KERNEL */
#if KERNEL
        case IOService_StateNotificationItemCreate_ID:
        {
            ret = IOService::StateNotificationItemCreate_Invoke(rpc, self, +[](OSMetaClassBase *target, OSString * itemName, OSDictionary * schema) -> kern_return_t { return static_cast<IOService *>(target)->StateNotificationItemCreate_Impl(itemName, schema); });
            break;
        }
#endif /* !KERNEL */
#if KERNEL
        case IOService_StateNotificationItemSet_ID:
        {
            ret = IOService::StateNotificationItemSet_Invoke(rpc, self, +[](OSMetaClassBase *target, OSString * itemName, OSDictionary * value) -> kern_return_t { return static_cast<IOService *>(target)->StateNotificationItemSet_Impl(itemName, value); });
            break;
        }
#endif /* !KERNEL */
#if KERNEL
        case IOService_StateNotificationItemCopy_ID:
        {
            ret = IOService::StateNotificationItemCopy_Invoke(rpc, self, +[](OSMetaClassBase *target, OSString * itemName, OSDictionary ** value) -> kern_return_t { return static_cast<IOService *>(target)->StateNotificationItemCopy_Impl(itemName, value); });
            break;
        }
#endif /* !KERNEL */
        case IOService_Stop_async_ID:
        {
            ret = IOService::Stop_async_Invoke(rpc, self, +[](OSMetaClassBase *target, IOService * provider) -> void { return static_cast<IOService *>(target)->Stop_async_Impl(provider); });
            break;
        }
        case IOService__NewUserClient_ID:
        {
            ret = IOService::_NewUserClient_Invoke(rpc, self, +[](OSMetaClassBase *target, uint32_t type, OSDictionary * entitlements, IOUserClient ** userClient) -> kern_return_t { return static_cast<IOService *>(target)->_NewUserClient_Impl(type, entitlements, userClient); });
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
IOService::MetaClass::Dispatch(const IORPC rpc)
{
#else /* KERNEL */
kern_return_t
IOServiceMetaClass::Dispatch(const IORPC rpc)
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
IOService::Start(
        IOService * provider,
        OSDispatchMethod supermethod)
{
    kern_return_t ret;
    union
    {
        IOService_Start_Msg_With_Content msg;
        struct
        {
            IOService_Start_Rpl_With_Content rpl;
            mach_msg_max_trailer_t trailer;
        } rpl;
    } buf;
    struct IOService_Start_Msg_With_Content * msg = &buf.msg;
    struct IOService_Start_Rpl_With_Content * rpl = &buf.rpl.rpl;

    IOService_Start_Msg_Content requestContent = {};
    IOService_Start_Rpl_Content replyContent = {};
    memset(msg, 0, sizeof(*msg));
    msg->mach.msgh.msgh_id   = kIORPCVersion190615;
    msg->mach.msgh.msgh_size = sizeof(*msg);
    requestContent.__hdr.flags = 0*kIORPCMessageOneway
                             | 1*kIORPCMessageSimpleReply
                             | 0*kIORPCMessageLocalHost
                             | 0*kIORPCMessageOnqueue;
    requestContent.__hdr.msgid = IOService_Start_ID;
    requestContent.__object = (OSObjectRef) this;
    requestContent.__hdr.objectRefs = IOService_Start_Msg_ObjRefs;
    msg->mach.msgh_body.msgh_descriptor_count = 2;

    msg->__object__descriptor.type = MACH_MSG_PORT_DESCRIPTOR;

    msg->provider__descriptor.type = MACH_MSG_PORT_DESCRIPTOR;
    requestContent.provider = (OSObjectRef) provider;

    __builtin_memcpy(msg->content, &requestContent, sizeof(requestContent));
    IORPC rpc = { .message = &buf.msg.mach, .reply = &buf.rpl.rpl.mach, .sendSize = sizeof(buf.msg), .replySize = sizeof(buf.rpl) };
    if (supermethod) ret = supermethod((OSObject *)this, rpc);
    else             ret = ((OSObject *)this)->Invoke(rpc);

    if (kIOReturnSuccess == ret) {
        XnuWireView view = {};
        if (!xnu_wire_read(rpl, sizeof(buf.rpl), true, nullptr, 0, view) ||
            view.descriptorCount != 0 || view.wireSize != sizeof(*rpl) ||
            view.contentOffset != __builtin_offsetof(IOService_Start_Rpl_With_Content, content))
            return kIOReturnIPCError;
        __builtin_memcpy(&replyContent, rpl->content, sizeof(replyContent));
    }
    if (kIOReturnSuccess == ret)
    do {
        {
            if (rpl->mach.msgh.msgh_size                  != sizeof(*rpl)) { ret = kIOReturnIPCError; break; };
            if (replyContent.__hdr.msgid                  != IOService_Start_ID) { ret = kIOReturnIPCError; break; };
            if (rpl->mach.msgh_body.msgh_descriptor_count != 0) { ret = kIOReturnIPCError; break; };
            if (IOService_Start_Rpl_ObjRefs   != replyContent.__hdr.objectRefs) { ret = kIOReturnIPCError; break; };
        }
    }
    while (false);
    if (kIOReturnSuccess == ret)
    {
    }


    return (ret);
}

kern_return_t
IOService::Stop(
        IOService * provider,
        OSDispatchMethod supermethod)
{
    kern_return_t ret;
    union
    {
        IOService_Stop_Msg_With_Content msg;
        struct
        {
            IOService_Stop_Rpl_With_Content rpl;
            mach_msg_max_trailer_t trailer;
        } rpl;
    } buf;
    struct IOService_Stop_Msg_With_Content * msg = &buf.msg;
    struct IOService_Stop_Rpl_With_Content * rpl = &buf.rpl.rpl;

    IOService_Stop_Msg_Content requestContent = {};
    IOService_Stop_Rpl_Content replyContent = {};
    memset(msg, 0, sizeof(*msg));
    msg->mach.msgh.msgh_id   = kIORPCVersion190615;
    msg->mach.msgh.msgh_size = sizeof(*msg);
    requestContent.__hdr.flags = 0*kIORPCMessageOneway
                             | 1*kIORPCMessageSimpleReply
                             | 0*kIORPCMessageLocalHost
                             | 0*kIORPCMessageOnqueue;
    requestContent.__hdr.msgid = IOService_Stop_ID;
    requestContent.__object = (OSObjectRef) this;
    requestContent.__hdr.objectRefs = IOService_Stop_Msg_ObjRefs;
    msg->mach.msgh_body.msgh_descriptor_count = 2;

    msg->__object__descriptor.type = MACH_MSG_PORT_DESCRIPTOR;

    msg->provider__descriptor.type = MACH_MSG_PORT_DESCRIPTOR;
    requestContent.provider = (OSObjectRef) provider;

    __builtin_memcpy(msg->content, &requestContent, sizeof(requestContent));
    IORPC rpc = { .message = &buf.msg.mach, .reply = &buf.rpl.rpl.mach, .sendSize = sizeof(buf.msg), .replySize = sizeof(buf.rpl) };
    if (supermethod) ret = supermethod((OSObject *)this, rpc);
    else             ret = ((OSObject *)this)->Invoke(rpc);

    if (kIOReturnSuccess == ret) {
        XnuWireView view = {};
        if (!xnu_wire_read(rpl, sizeof(buf.rpl), true, nullptr, 0, view) ||
            view.descriptorCount != 0 || view.wireSize != sizeof(*rpl) ||
            view.contentOffset != __builtin_offsetof(IOService_Stop_Rpl_With_Content, content))
            return kIOReturnIPCError;
        __builtin_memcpy(&replyContent, rpl->content, sizeof(replyContent));
    }
    if (kIOReturnSuccess == ret)
    do {
        {
            if (rpl->mach.msgh.msgh_size                  != sizeof(*rpl)) { ret = kIOReturnIPCError; break; };
            if (replyContent.__hdr.msgid                  != IOService_Stop_ID) { ret = kIOReturnIPCError; break; };
            if (rpl->mach.msgh_body.msgh_descriptor_count != 0) { ret = kIOReturnIPCError; break; };
            if (IOService_Stop_Rpl_ObjRefs   != replyContent.__hdr.objectRefs) { ret = kIOReturnIPCError; break; };
        }
    }
    while (false);
    if (kIOReturnSuccess == ret)
    {
    }


    return (ret);
}

kern_return_t
IOService::ClientCrashed(
        IOService * client,
        uint64_t options,
        OSDispatchMethod supermethod)
{
    kern_return_t ret;
    union
    {
        IOService_ClientCrashed_Msg_With_Content msg;
        struct
        {
            IOService_ClientCrashed_Rpl_With_Content rpl;
            mach_msg_max_trailer_t trailer;
        } rpl;
    } buf;
    struct IOService_ClientCrashed_Msg_With_Content * msg = &buf.msg;
    struct IOService_ClientCrashed_Rpl_With_Content * rpl = &buf.rpl.rpl;

    IOService_ClientCrashed_Msg_Content requestContent = {};
    IOService_ClientCrashed_Rpl_Content replyContent = {};
    memset(msg, 0, sizeof(*msg));
    msg->mach.msgh.msgh_id   = kIORPCVersion190615;
    msg->mach.msgh.msgh_size = sizeof(*msg);
    requestContent.__hdr.flags = 0*kIORPCMessageOneway
                             | 1*kIORPCMessageSimpleReply
                             | 0*kIORPCMessageLocalHost
                             | 0*kIORPCMessageOnqueue;
    requestContent.__hdr.msgid = IOService_ClientCrashed_ID;
    requestContent.__object = (OSObjectRef) this;
    requestContent.__hdr.objectRefs = IOService_ClientCrashed_Msg_ObjRefs;
    msg->mach.msgh_body.msgh_descriptor_count = 2;

    msg->__object__descriptor.type = MACH_MSG_PORT_DESCRIPTOR;

    msg->client__descriptor.type = MACH_MSG_PORT_DESCRIPTOR;
    requestContent.client = (OSObjectRef) client;

    requestContent.options = options;

    __builtin_memcpy(msg->content, &requestContent, sizeof(requestContent));
    IORPC rpc = { .message = &buf.msg.mach, .reply = &buf.rpl.rpl.mach, .sendSize = sizeof(buf.msg), .replySize = sizeof(buf.rpl) };
    if (supermethod) ret = supermethod((OSObject *)this, rpc);
    else             ret = ((OSObject *)this)->Invoke(rpc);

    if (kIOReturnSuccess == ret) {
        XnuWireView view = {};
        if (!xnu_wire_read(rpl, sizeof(buf.rpl), true, nullptr, 0, view) ||
            view.descriptorCount != 0 || view.wireSize != sizeof(*rpl) ||
            view.contentOffset != __builtin_offsetof(IOService_ClientCrashed_Rpl_With_Content, content))
            return kIOReturnIPCError;
        __builtin_memcpy(&replyContent, rpl->content, sizeof(replyContent));
    }
    if (kIOReturnSuccess == ret)
    do {
        {
            if (rpl->mach.msgh.msgh_size                  != sizeof(*rpl)) { ret = kIOReturnIPCError; break; };
            if (replyContent.__hdr.msgid                  != IOService_ClientCrashed_ID) { ret = kIOReturnIPCError; break; };
            if (rpl->mach.msgh_body.msgh_descriptor_count != 0) { ret = kIOReturnIPCError; break; };
            if (IOService_ClientCrashed_Rpl_ObjRefs   != replyContent.__hdr.objectRefs) { ret = kIOReturnIPCError; break; };
        }
    }
    while (false);
    if (kIOReturnSuccess == ret)
    {
    }


    return (ret);
}

kern_return_t
IOService::GetRegistryEntryID(
        uint64_t * registryEntryID,
        OSDispatchMethod supermethod)
{
    kern_return_t ret;
    union
    {
        IOService_GetRegistryEntryID_Msg_With_Content msg;
        struct
        {
            IOService_GetRegistryEntryID_Rpl_With_Content rpl;
            mach_msg_max_trailer_t trailer;
        } rpl;
    } buf;
    struct IOService_GetRegistryEntryID_Msg_With_Content * msg = &buf.msg;
    struct IOService_GetRegistryEntryID_Rpl_With_Content * rpl = &buf.rpl.rpl;

    IOService_GetRegistryEntryID_Msg_Content requestContent = {};
    IOService_GetRegistryEntryID_Rpl_Content replyContent = {};
    memset(msg, 0, sizeof(*msg));
    msg->mach.msgh.msgh_id   = kIORPCVersion190615;
    msg->mach.msgh.msgh_size = sizeof(*msg);
    requestContent.__hdr.flags = 0*kIORPCMessageOneway
                             | 1*kIORPCMessageSimpleReply
                             | 0*kIORPCMessageLocalHost
                             | 0*kIORPCMessageOnqueue;
    requestContent.__hdr.msgid = IOService_GetRegistryEntryID_ID;
    requestContent.__object = (OSObjectRef) this;
    requestContent.__hdr.objectRefs = IOService_GetRegistryEntryID_Msg_ObjRefs;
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
            view.contentOffset != __builtin_offsetof(IOService_GetRegistryEntryID_Rpl_With_Content, content))
            return kIOReturnIPCError;
        __builtin_memcpy(&replyContent, rpl->content, sizeof(replyContent));
    }
    if (kIOReturnSuccess == ret)
    do {
        {
            if (rpl->mach.msgh.msgh_size                  != sizeof(*rpl)) { ret = kIOReturnIPCError; break; };
            if (replyContent.__hdr.msgid                  != IOService_GetRegistryEntryID_ID) { ret = kIOReturnIPCError; break; };
            if (rpl->mach.msgh_body.msgh_descriptor_count != 0) { ret = kIOReturnIPCError; break; };
            if (IOService_GetRegistryEntryID_Rpl_ObjRefs   != replyContent.__hdr.objectRefs) { ret = kIOReturnIPCError; break; };
        }
    }
    while (false);
    if (kIOReturnSuccess == ret)
    {
        if (registryEntryID) *registryEntryID = replyContent.registryEntryID;
    }


    return (ret);
}

kern_return_t
IOService::SetName(
        const char * name,
        OSDispatchMethod supermethod)
{
    kern_return_t ret;
    union
    {
        IOService_SetName_Msg_With_Content msg;
        struct
        {
            IOService_SetName_Rpl_With_Content rpl;
            mach_msg_max_trailer_t trailer;
        } rpl;
    } buf;
    struct IOService_SetName_Msg_With_Content * msg = &buf.msg;
    struct IOService_SetName_Rpl_With_Content * rpl = &buf.rpl.rpl;

    IOService_SetName_Msg_Content requestContent = {};
    IOService_SetName_Rpl_Content replyContent = {};
    memset(msg, 0, sizeof(*msg));
    msg->mach.msgh.msgh_id   = kIORPCVersion190615;
    msg->mach.msgh.msgh_size = sizeof(*msg);
    requestContent.__hdr.flags = 0*kIORPCMessageOneway
                             | 1*kIORPCMessageSimpleReply
                             | 0*kIORPCMessageLocalHost
                             | 0*kIORPCMessageOnqueue;
    requestContent.__hdr.msgid = IOService_SetName_ID;
    requestContent.__object = (OSObjectRef) this;
    requestContent.__hdr.objectRefs = IOService_SetName_Msg_ObjRefs;
    msg->mach.msgh_body.msgh_descriptor_count = 1;

    msg->__object__descriptor.type = MACH_MSG_PORT_DESCRIPTOR;

    requestContent.name = NULL;

    if (!name) return kIOReturnBadArgument;
    strlcpy(&requestContent.__name[0], name, sizeof(requestContent.__name));

    __builtin_memcpy(msg->content, &requestContent, sizeof(requestContent));
    IORPC rpc = { .message = &buf.msg.mach, .reply = &buf.rpl.rpl.mach, .sendSize = sizeof(buf.msg), .replySize = sizeof(buf.rpl) };
    if (supermethod) ret = supermethod((OSObject *)this, rpc);
    else             ret = ((OSObject *)this)->Invoke(rpc);

    if (kIOReturnSuccess == ret) {
        XnuWireView view = {};
        if (!xnu_wire_read(rpl, sizeof(buf.rpl), true, nullptr, 0, view) ||
            view.descriptorCount != 0 || view.wireSize != sizeof(*rpl) ||
            view.contentOffset != __builtin_offsetof(IOService_SetName_Rpl_With_Content, content))
            return kIOReturnIPCError;
        __builtin_memcpy(&replyContent, rpl->content, sizeof(replyContent));
    }
    if (kIOReturnSuccess == ret)
    do {
        {
            if (rpl->mach.msgh.msgh_size                  != sizeof(*rpl)) { ret = kIOReturnIPCError; break; };
            if (replyContent.__hdr.msgid                  != IOService_SetName_ID) { ret = kIOReturnIPCError; break; };
            if (rpl->mach.msgh_body.msgh_descriptor_count != 0) { ret = kIOReturnIPCError; break; };
            if (IOService_SetName_Rpl_ObjRefs   != replyContent.__hdr.objectRefs) { ret = kIOReturnIPCError; break; };
        }
    }
    while (false);
    if (kIOReturnSuccess == ret)
    {
    }


    return (ret);
}

kern_return_t
IOService::RegisterService(        OSDispatchMethod supermethod)
{
    kern_return_t ret;
    union
    {
        IOService_RegisterService_Msg_With_Content msg;
        struct
        {
            IOService_RegisterService_Rpl_With_Content rpl;
            mach_msg_max_trailer_t trailer;
        } rpl;
    } buf;
    struct IOService_RegisterService_Msg_With_Content * msg = &buf.msg;
    struct IOService_RegisterService_Rpl_With_Content * rpl = &buf.rpl.rpl;

    IOService_RegisterService_Msg_Content requestContent = {};
    IOService_RegisterService_Rpl_Content replyContent = {};
    memset(msg, 0, sizeof(*msg));
    msg->mach.msgh.msgh_id   = kIORPCVersion190615;
    msg->mach.msgh.msgh_size = sizeof(*msg);
    requestContent.__hdr.flags = 0*kIORPCMessageOneway
                             | 1*kIORPCMessageSimpleReply
                             | 0*kIORPCMessageLocalHost
                             | 0*kIORPCMessageOnqueue;
    requestContent.__hdr.msgid = IOService_RegisterService_ID;
    requestContent.__object = (OSObjectRef) this;
    requestContent.__hdr.objectRefs = IOService_RegisterService_Msg_ObjRefs;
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
            view.contentOffset != __builtin_offsetof(IOService_RegisterService_Rpl_With_Content, content))
            return kIOReturnIPCError;
        __builtin_memcpy(&replyContent, rpl->content, sizeof(replyContent));
    }
    if (kIOReturnSuccess == ret)
    do {
        {
            if (rpl->mach.msgh.msgh_size                  != sizeof(*rpl)) { ret = kIOReturnIPCError; break; };
            if (replyContent.__hdr.msgid                  != IOService_RegisterService_ID) { ret = kIOReturnIPCError; break; };
            if (rpl->mach.msgh_body.msgh_descriptor_count != 0) { ret = kIOReturnIPCError; break; };
            if (IOService_RegisterService_Rpl_ObjRefs   != replyContent.__hdr.objectRefs) { ret = kIOReturnIPCError; break; };
        }
    }
    while (false);
    if (kIOReturnSuccess == ret)
    {
    }


    return (ret);
}

kern_return_t
IOService::CreateDefaultDispatchQueue(
        IODispatchQueue ** queue,
        OSDispatchMethod supermethod)
{
    kern_return_t ret;
    union
    {
        IOService_CreateDefaultDispatchQueue_Msg_With_Content msg;
        struct
        {
            IOService_CreateDefaultDispatchQueue_Rpl_With_Content rpl;
            mach_msg_max_trailer_t trailer;
        } rpl;
    } buf;
    struct IOService_CreateDefaultDispatchQueue_Msg_With_Content * msg = &buf.msg;
    struct IOService_CreateDefaultDispatchQueue_Rpl_With_Content * rpl = &buf.rpl.rpl;

    IOService_CreateDefaultDispatchQueue_Msg_Content requestContent = {};
    IOService_CreateDefaultDispatchQueue_Rpl_Content replyContent = {};
    memset(msg, 0, sizeof(*msg));
    msg->mach.msgh.msgh_id   = kIORPCVersion190615;
    msg->mach.msgh.msgh_size = sizeof(*msg);
    requestContent.__hdr.flags = 0*kIORPCMessageOneway
                             | 0*kIORPCMessageSimpleReply
                             | 0*kIORPCMessageLocalHost
                             | 0*kIORPCMessageOnqueue;
    requestContent.__hdr.msgid = IOService_CreateDefaultDispatchQueue_ID;
    requestContent.__object = (OSObjectRef) this;
    requestContent.__hdr.objectRefs = IOService_CreateDefaultDispatchQueue_Msg_ObjRefs;
    msg->mach.msgh_body.msgh_descriptor_count = 1;

    msg->__object__descriptor.type = MACH_MSG_PORT_DESCRIPTOR;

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
            view.contentOffset != __builtin_offsetof(IOService_CreateDefaultDispatchQueue_Rpl_With_Content, content))
            return kIOReturnIPCError;
        __builtin_memcpy(&replyContent, rpl->content, sizeof(replyContent));
    }
    if (kIOReturnSuccess == ret)
    do {
        {
            if (rpl->mach.msgh.msgh_size                  != sizeof(*rpl)) { ret = kIOReturnIPCError; break; };
            if (replyContent.__hdr.msgid                  != IOService_CreateDefaultDispatchQueue_ID) { ret = kIOReturnIPCError; break; };
            if (rpl->mach.msgh_body.msgh_descriptor_count != 1) { ret = kIOReturnIPCError; break; };
            if (IOService_CreateDefaultDispatchQueue_Rpl_ObjRefs   != replyContent.__hdr.objectRefs) { ret = kIOReturnIPCError; break; };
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
IOService::CopyProperties(
        OSDictionary ** properties,
        OSDispatchMethod supermethod)
{
    kern_return_t ret;
    union
    {
        IOService_CopyProperties_Msg_With_Content msg;
        struct
        {
            IOService_CopyProperties_Rpl_With_Content rpl;
            mach_msg_max_trailer_t trailer;
        } rpl;
    } buf;
    struct IOService_CopyProperties_Msg_With_Content * msg = &buf.msg;
    struct IOService_CopyProperties_Rpl_With_Content * rpl = &buf.rpl.rpl;

    IOService_CopyProperties_Msg_Content requestContent = {};
    IOService_CopyProperties_Rpl_Content replyContent = {};
    memset(msg, 0, sizeof(*msg));
    msg->mach.msgh.msgh_id   = kIORPCVersion190615;
    msg->mach.msgh.msgh_size = sizeof(*msg);
    requestContent.__hdr.flags = 0*kIORPCMessageOneway
                             | 0*kIORPCMessageSimpleReply
                             | 0*kIORPCMessageLocalHost
                             | 0*kIORPCMessageOnqueue;
    requestContent.__hdr.msgid = IOService_CopyProperties_ID;
    requestContent.__object = (OSObjectRef) this;
    requestContent.__hdr.objectRefs = IOService_CopyProperties_Msg_ObjRefs;
    msg->mach.msgh_body.msgh_descriptor_count = 1;

    msg->__object__descriptor.type = MACH_MSG_PORT_DESCRIPTOR;

    if (!properties) return kIOReturnBadArgument;
    __builtin_memcpy(msg->content, &requestContent, sizeof(requestContent));
    IORPC rpc = { .message = &buf.msg.mach, .reply = &buf.rpl.rpl.mach, .sendSize = sizeof(buf.msg), .replySize = sizeof(buf.rpl) };
    if (supermethod) ret = supermethod((OSObject *)this, rpc);
    else             ret = ((OSObject *)this)->Invoke(rpc);

    if (kIOReturnSuccess == ret) {
        XnuWireView view = {};
        const unsigned char replyTypes[] = {MACH_MSG_OOL_DESCRIPTOR};
        if (!xnu_wire_read(rpl, sizeof(buf.rpl), true, replyTypes, 1, view) ||
            view.descriptorCount != 1 || view.wireSize != sizeof(*rpl) ||
            view.contentOffset != __builtin_offsetof(IOService_CopyProperties_Rpl_With_Content, content))
            return kIOReturnIPCError;
        __builtin_memcpy(&replyContent, rpl->content, sizeof(replyContent));
    }
    if (kIOReturnSuccess == ret)
    do {
        {
            if (rpl->mach.msgh.msgh_size                  != sizeof(*rpl)) { ret = kIOReturnIPCError; break; };
            if (replyContent.__hdr.msgid                  != IOService_CopyProperties_ID) { ret = kIOReturnIPCError; break; };
            if (rpl->mach.msgh_body.msgh_descriptor_count != 1) { ret = kIOReturnIPCError; break; };
            if (IOService_CopyProperties_Rpl_ObjRefs   != replyContent.__hdr.objectRefs) { ret = kIOReturnIPCError; break; };
        }
    }
    while (false);
    if (kIOReturnSuccess == ret)
    {
        *properties = OSDynamicCast(OSDictionary, (OSObject *) replyContent.properties);
        if (replyContent.properties && !*properties) ret = kIOReturnBadArgument;
    }


    return (ret);
}

kern_return_t
IOService::SearchProperty(
        const char * name,
        const char * plane,
        uint64_t options,
        OSContainer ** property,
        OSDispatchMethod supermethod)
{
    kern_return_t ret;
    union
    {
        IOService_SearchProperty_Msg_With_Content msg;
        struct
        {
            IOService_SearchProperty_Rpl_With_Content rpl;
            mach_msg_max_trailer_t trailer;
        } rpl;
    } buf;
    struct IOService_SearchProperty_Msg_With_Content * msg = &buf.msg;
    struct IOService_SearchProperty_Rpl_With_Content * rpl = &buf.rpl.rpl;

    IOService_SearchProperty_Msg_Content requestContent = {};
    IOService_SearchProperty_Rpl_Content replyContent = {};
    memset(msg, 0, sizeof(*msg));
    msg->mach.msgh.msgh_id   = kIORPCVersion190615;
    msg->mach.msgh.msgh_size = sizeof(*msg);
    requestContent.__hdr.flags = 0*kIORPCMessageOneway
                             | 0*kIORPCMessageSimpleReply
                             | 0*kIORPCMessageLocalHost
                             | 0*kIORPCMessageOnqueue;
    requestContent.__hdr.msgid = IOService_SearchProperty_ID;
    requestContent.__object = (OSObjectRef) this;
    requestContent.__hdr.objectRefs = IOService_SearchProperty_Msg_ObjRefs;
    msg->mach.msgh_body.msgh_descriptor_count = 1;

    msg->__object__descriptor.type = MACH_MSG_PORT_DESCRIPTOR;

    requestContent.name = NULL;

    if (!name || !plane) return kIOReturnBadArgument;
    strlcpy(&requestContent.__name[0], name, sizeof(requestContent.__name));

    requestContent.plane = NULL;

    strlcpy(&requestContent.__plane[0], plane, sizeof(requestContent.__plane));

    requestContent.options = options;

    if (!property) return kIOReturnBadArgument;
    __builtin_memcpy(msg->content, &requestContent, sizeof(requestContent));
    IORPC rpc = { .message = &buf.msg.mach, .reply = &buf.rpl.rpl.mach, .sendSize = sizeof(buf.msg), .replySize = sizeof(buf.rpl) };
    if (supermethod) ret = supermethod((OSObject *)this, rpc);
    else             ret = ((OSObject *)this)->Invoke(rpc);

    if (kIOReturnSuccess == ret) {
        XnuWireView view = {};
        const unsigned char replyTypes[] = {MACH_MSG_OOL_DESCRIPTOR};
        if (!xnu_wire_read(rpl, sizeof(buf.rpl), true, replyTypes, 1, view) ||
            view.descriptorCount != 1 || view.wireSize != sizeof(*rpl) ||
            view.contentOffset != __builtin_offsetof(IOService_SearchProperty_Rpl_With_Content, content))
            return kIOReturnIPCError;
        __builtin_memcpy(&replyContent, rpl->content, sizeof(replyContent));
    }
    if (kIOReturnSuccess == ret)
    do {
        {
            if (rpl->mach.msgh.msgh_size                  != sizeof(*rpl)) { ret = kIOReturnIPCError; break; };
            if (replyContent.__hdr.msgid                  != IOService_SearchProperty_ID) { ret = kIOReturnIPCError; break; };
            if (rpl->mach.msgh_body.msgh_descriptor_count != 1) { ret = kIOReturnIPCError; break; };
            if (IOService_SearchProperty_Rpl_ObjRefs   != replyContent.__hdr.objectRefs) { ret = kIOReturnIPCError; break; };
        }
    }
    while (false);
    if (kIOReturnSuccess == ret)
    {
        *property = OSDynamicCast(OSContainer, (OSObject *) replyContent.property);
        if (replyContent.property && !*property) ret = kIOReturnBadArgument;
    }


    return (ret);
}

kern_return_t
IOService::SetProperties(
        OSDictionary * properties,
        OSDispatchMethod supermethod)
{
    kern_return_t ret;
    union
    {
        IOService_SetProperties_Msg_With_Content msg;
        struct
        {
            IOService_SetProperties_Rpl_With_Content rpl;
            mach_msg_max_trailer_t trailer;
        } rpl;
    } buf;
    struct IOService_SetProperties_Msg_With_Content * msg = &buf.msg;
    struct IOService_SetProperties_Rpl_With_Content * rpl = &buf.rpl.rpl;

    IOService_SetProperties_Msg_Content requestContent = {};
    IOService_SetProperties_Rpl_Content replyContent = {};
    memset(msg, 0, sizeof(*msg));
    msg->mach.msgh.msgh_id   = kIORPCVersion190615;
    msg->mach.msgh.msgh_size = sizeof(*msg);
    requestContent.__hdr.flags = 0*kIORPCMessageOneway
                             | 0*kIORPCMessageSimpleReply
                             | 0*kIORPCMessageLocalHost
                             | 0*kIORPCMessageOnqueue;
    requestContent.__hdr.msgid = IOService_SetProperties_ID;
    requestContent.__object = (OSObjectRef) this;
    requestContent.__hdr.objectRefs = IOService_SetProperties_Msg_ObjRefs;
    msg->mach.msgh_body.msgh_descriptor_count = 2;

    msg->__object__descriptor.type = MACH_MSG_PORT_DESCRIPTOR;

    msg->properties__descriptor.type = MACH_MSG_OOL_DESCRIPTOR;
    msg->properties__descriptor.copy = MACH_MSG_VIRTUAL_COPY;
    msg->properties__descriptor.address = (void *) __builtin_offsetof(IOService_SetProperties_Msg_Content, properties);
    requestContent.properties = properties;

    __builtin_memcpy(msg->content, &requestContent, sizeof(requestContent));
    IORPC rpc = { .message = &buf.msg.mach, .reply = &buf.rpl.rpl.mach, .sendSize = sizeof(buf.msg), .replySize = sizeof(buf.rpl) };
    if (supermethod) ret = supermethod((OSObject *)this, rpc);
    else             ret = ((OSObject *)this)->Invoke(rpc);

    if (kIOReturnSuccess == ret) {
        XnuWireView view = {};
        if (!xnu_wire_read(rpl, sizeof(buf.rpl), true, nullptr, 0, view) ||
            view.descriptorCount != 0 || view.wireSize != sizeof(*rpl) ||
            view.contentOffset != __builtin_offsetof(IOService_SetProperties_Rpl_With_Content, content))
            return kIOReturnIPCError;
        __builtin_memcpy(&replyContent, rpl->content, sizeof(replyContent));
    }
    if (kIOReturnSuccess == ret)
    do {
        {
            if (rpl->mach.msgh.msgh_size                  != sizeof(*rpl)) { ret = kIOReturnIPCError; break; };
            if (replyContent.__hdr.msgid                  != IOService_SetProperties_ID) { ret = kIOReturnIPCError; break; };
            if (rpl->mach.msgh_body.msgh_descriptor_count != 0) { ret = kIOReturnIPCError; break; };
            if (IOService_SetProperties_Rpl_ObjRefs   != replyContent.__hdr.objectRefs) { ret = kIOReturnIPCError; break; };
        }
    }
    while (false);
    if (kIOReturnSuccess == ret)
    {
    }


    return (ret);
}

kern_return_t
IOService::SetPowerState(
        uint32_t powerFlags,
        OSDispatchMethod supermethod)
{
    kern_return_t ret;
    union
    {
        IOService_SetPowerState_Msg_With_Content msg;
        struct
        {
            IOService_SetPowerState_Rpl_With_Content rpl;
            mach_msg_max_trailer_t trailer;
        } rpl;
    } buf;
    struct IOService_SetPowerState_Msg_With_Content * msg = &buf.msg;
    struct IOService_SetPowerState_Rpl_With_Content * rpl = &buf.rpl.rpl;

    IOService_SetPowerState_Msg_Content requestContent = {};
    IOService_SetPowerState_Rpl_Content replyContent = {};
    memset(msg, 0, sizeof(*msg));
    msg->mach.msgh.msgh_id   = kIORPCVersion190615;
    msg->mach.msgh.msgh_size = sizeof(*msg);
    requestContent.__hdr.flags = 0*kIORPCMessageOneway
                             | 1*kIORPCMessageSimpleReply
                             | 0*kIORPCMessageLocalHost
                             | 0*kIORPCMessageOnqueue;
    requestContent.__hdr.msgid = IOService_SetPowerState_ID;
    requestContent.__object = (OSObjectRef) this;
    requestContent.__hdr.objectRefs = IOService_SetPowerState_Msg_ObjRefs;
    msg->mach.msgh_body.msgh_descriptor_count = 1;

    msg->__object__descriptor.type = MACH_MSG_PORT_DESCRIPTOR;

    requestContent.powerFlags = powerFlags;

    __builtin_memcpy(msg->content, &requestContent, sizeof(requestContent));
    IORPC rpc = { .message = &buf.msg.mach, .reply = &buf.rpl.rpl.mach, .sendSize = sizeof(buf.msg), .replySize = sizeof(buf.rpl) };
    if (supermethod) ret = supermethod((OSObject *)this, rpc);
    else             ret = ((OSObject *)this)->Invoke(rpc);

    if (kIOReturnSuccess == ret) {
        XnuWireView view = {};
        if (!xnu_wire_read(rpl, sizeof(buf.rpl), true, nullptr, 0, view) ||
            view.descriptorCount != 0 || view.wireSize != sizeof(*rpl) ||
            view.contentOffset != __builtin_offsetof(IOService_SetPowerState_Rpl_With_Content, content))
            return kIOReturnIPCError;
        __builtin_memcpy(&replyContent, rpl->content, sizeof(replyContent));
    }
    if (kIOReturnSuccess == ret)
    do {
        {
            if (rpl->mach.msgh.msgh_size                  != sizeof(*rpl)) { ret = kIOReturnIPCError; break; };
            if (replyContent.__hdr.msgid                  != IOService_SetPowerState_ID) { ret = kIOReturnIPCError; break; };
            if (rpl->mach.msgh_body.msgh_descriptor_count != 0) { ret = kIOReturnIPCError; break; };
            if (IOService_SetPowerState_Rpl_ObjRefs   != replyContent.__hdr.objectRefs) { ret = kIOReturnIPCError; break; };
        }
    }
    while (false);
    if (kIOReturnSuccess == ret)
    {
    }


    return (ret);
}

kern_return_t
IOService::ChangePowerState(
        uint32_t powerFlags,
        OSDispatchMethod supermethod)
{
    kern_return_t ret;
    union
    {
        IOService_ChangePowerState_Msg_With_Content msg;
        struct
        {
            IOService_ChangePowerState_Rpl_With_Content rpl;
            mach_msg_max_trailer_t trailer;
        } rpl;
    } buf;
    struct IOService_ChangePowerState_Msg_With_Content * msg = &buf.msg;
    struct IOService_ChangePowerState_Rpl_With_Content * rpl = &buf.rpl.rpl;

    IOService_ChangePowerState_Msg_Content requestContent = {};
    IOService_ChangePowerState_Rpl_Content replyContent = {};
    memset(msg, 0, sizeof(*msg));
    msg->mach.msgh.msgh_id   = kIORPCVersion190615;
    msg->mach.msgh.msgh_size = sizeof(*msg);
    requestContent.__hdr.flags = 0*kIORPCMessageOneway
                             | 1*kIORPCMessageSimpleReply
                             | 0*kIORPCMessageLocalHost
                             | 0*kIORPCMessageOnqueue;
    requestContent.__hdr.msgid = IOService_ChangePowerState_ID;
    requestContent.__object = (OSObjectRef) this;
    requestContent.__hdr.objectRefs = IOService_ChangePowerState_Msg_ObjRefs;
    msg->mach.msgh_body.msgh_descriptor_count = 1;

    msg->__object__descriptor.type = MACH_MSG_PORT_DESCRIPTOR;

    requestContent.powerFlags = powerFlags;

    __builtin_memcpy(msg->content, &requestContent, sizeof(requestContent));
    IORPC rpc = { .message = &buf.msg.mach, .reply = &buf.rpl.rpl.mach, .sendSize = sizeof(buf.msg), .replySize = sizeof(buf.rpl) };
    if (supermethod) ret = supermethod((OSObject *)this, rpc);
    else             ret = ((OSObject *)this)->Invoke(rpc);

    if (kIOReturnSuccess == ret) {
        XnuWireView view = {};
        if (!xnu_wire_read(rpl, sizeof(buf.rpl), true, nullptr, 0, view) ||
            view.descriptorCount != 0 || view.wireSize != sizeof(*rpl) ||
            view.contentOffset != __builtin_offsetof(IOService_ChangePowerState_Rpl_With_Content, content))
            return kIOReturnIPCError;
        __builtin_memcpy(&replyContent, rpl->content, sizeof(replyContent));
    }
    if (kIOReturnSuccess == ret)
    do {
        {
            if (rpl->mach.msgh.msgh_size                  != sizeof(*rpl)) { ret = kIOReturnIPCError; break; };
            if (replyContent.__hdr.msgid                  != IOService_ChangePowerState_ID) { ret = kIOReturnIPCError; break; };
            if (rpl->mach.msgh_body.msgh_descriptor_count != 0) { ret = kIOReturnIPCError; break; };
            if (IOService_ChangePowerState_Rpl_ObjRefs   != replyContent.__hdr.objectRefs) { ret = kIOReturnIPCError; break; };
        }
    }
    while (false);
    if (kIOReturnSuccess == ret)
    {
    }


    return (ret);
}

kern_return_t
IOService::NewUserClient(
        uint32_t type,
        IOUserClient ** userClient,
        OSDispatchMethod supermethod)
{
    kern_return_t ret;
    union
    {
        IOService_NewUserClient_Msg_With_Content msg;
        struct
        {
            IOService_NewUserClient_Rpl_With_Content rpl;
            mach_msg_max_trailer_t trailer;
        } rpl;
    } buf;
    struct IOService_NewUserClient_Msg_With_Content * msg = &buf.msg;
    struct IOService_NewUserClient_Rpl_With_Content * rpl = &buf.rpl.rpl;

    IOService_NewUserClient_Msg_Content requestContent = {};
    IOService_NewUserClient_Rpl_Content replyContent = {};
    memset(msg, 0, sizeof(*msg));
    msg->mach.msgh.msgh_id   = kIORPCVersion190615;
    msg->mach.msgh.msgh_size = sizeof(*msg);
    requestContent.__hdr.flags = 0*kIORPCMessageOneway
                             | 0*kIORPCMessageSimpleReply
                             | 0*kIORPCMessageLocalHost
                             | 0*kIORPCMessageOnqueue;
    requestContent.__hdr.msgid = IOService_NewUserClient_ID;
    requestContent.__object = (OSObjectRef) this;
    requestContent.__hdr.objectRefs = IOService_NewUserClient_Msg_ObjRefs;
    msg->mach.msgh_body.msgh_descriptor_count = 1;

    msg->__object__descriptor.type = MACH_MSG_PORT_DESCRIPTOR;

    requestContent.type = type;

    if (!userClient) return kIOReturnBadArgument;
    __builtin_memcpy(msg->content, &requestContent, sizeof(requestContent));
    IORPC rpc = { .message = &buf.msg.mach, .reply = &buf.rpl.rpl.mach, .sendSize = sizeof(buf.msg), .replySize = sizeof(buf.rpl) };
    if (supermethod) ret = supermethod((OSObject *)this, rpc);
    else             ret = ((OSObject *)this)->Invoke(rpc);

    if (kIOReturnSuccess == ret) {
        XnuWireView view = {};
        const unsigned char replyTypes[] = {MACH_MSG_PORT_DESCRIPTOR};
        if (!xnu_wire_read(rpl, sizeof(buf.rpl), true, replyTypes, 1, view) ||
            view.descriptorCount != 1 || view.wireSize != sizeof(*rpl) ||
            view.contentOffset != __builtin_offsetof(IOService_NewUserClient_Rpl_With_Content, content))
            return kIOReturnIPCError;
        __builtin_memcpy(&replyContent, rpl->content, sizeof(replyContent));
    }
    if (kIOReturnSuccess == ret)
    do {
        {
            if (rpl->mach.msgh.msgh_size                  != sizeof(*rpl)) { ret = kIOReturnIPCError; break; };
            if (replyContent.__hdr.msgid                  != IOService_NewUserClient_ID) { ret = kIOReturnIPCError; break; };
            if (rpl->mach.msgh_body.msgh_descriptor_count != 1) { ret = kIOReturnIPCError; break; };
            if (IOService_NewUserClient_Rpl_ObjRefs   != replyContent.__hdr.objectRefs) { ret = kIOReturnIPCError; break; };
        }
    }
    while (false);
    if (kIOReturnSuccess == ret)
    {
        *userClient = OSDynamicCast(IOUserClient, (OSObject *) replyContent.userClient);
        if (replyContent.userClient && !*userClient) ret = kIOReturnBadArgument;
    }


    return (ret);
}

kern_return_t
IOService::Create(
        IOService * provider,
        const char * propertiesKey,
        IOService ** result,
        OSDispatchMethod supermethod)
{
    kern_return_t ret;
    union
    {
        IOService_Create_Msg_With_Content msg;
        struct
        {
            IOService_Create_Rpl_With_Content rpl;
            mach_msg_max_trailer_t trailer;
        } rpl;
    } buf;
    struct IOService_Create_Msg_With_Content * msg = &buf.msg;
    struct IOService_Create_Rpl_With_Content * rpl = &buf.rpl.rpl;

    IOService_Create_Msg_Content requestContent = {};
    IOService_Create_Rpl_Content replyContent = {};
    memset(msg, 0, sizeof(*msg));
    msg->mach.msgh.msgh_id   = kIORPCVersion190615;
    msg->mach.msgh.msgh_size = sizeof(*msg);
    requestContent.__hdr.flags = 0*kIORPCMessageOneway
                             | 0*kIORPCMessageSimpleReply
                             | 0*kIORPCMessageLocalHost
                             | 0*kIORPCMessageOnqueue;
    requestContent.__hdr.msgid = IOService_Create_ID;
    requestContent.__object = (OSObjectRef) this;
    requestContent.__hdr.objectRefs = IOService_Create_Msg_ObjRefs;
    msg->mach.msgh_body.msgh_descriptor_count = 2;

    msg->__object__descriptor.type = MACH_MSG_PORT_DESCRIPTOR;

    msg->provider__descriptor.type = MACH_MSG_PORT_DESCRIPTOR;
    requestContent.provider = (OSObjectRef) provider;

    requestContent.propertiesKey = NULL;

    if (!propertiesKey) return kIOReturnBadArgument;
    strlcpy(&requestContent.__propertiesKey[0], propertiesKey, sizeof(requestContent.__propertiesKey));

    if (!result) return kIOReturnBadArgument;
    __builtin_memcpy(msg->content, &requestContent, sizeof(requestContent));
    IORPC rpc = { .message = &buf.msg.mach, .reply = &buf.rpl.rpl.mach, .sendSize = sizeof(buf.msg), .replySize = sizeof(buf.rpl) };
    if (supermethod) ret = supermethod((OSObject *)this, rpc);
    else             ret = ((OSObject *)this)->Invoke(rpc);

    if (kIOReturnSuccess == ret) {
        XnuWireView view = {};
        const unsigned char replyTypes[] = {MACH_MSG_PORT_DESCRIPTOR};
        if (!xnu_wire_read(rpl, sizeof(buf.rpl), true, replyTypes, 1, view) ||
            view.descriptorCount != 1 || view.wireSize != sizeof(*rpl) ||
            view.contentOffset != __builtin_offsetof(IOService_Create_Rpl_With_Content, content))
            return kIOReturnIPCError;
        __builtin_memcpy(&replyContent, rpl->content, sizeof(replyContent));
    }
    if (kIOReturnSuccess == ret)
    do {
        {
            if (rpl->mach.msgh.msgh_size                  != sizeof(*rpl)) { ret = kIOReturnIPCError; break; };
            if (replyContent.__hdr.msgid                  != IOService_Create_ID) { ret = kIOReturnIPCError; break; };
            if (rpl->mach.msgh_body.msgh_descriptor_count != 1) { ret = kIOReturnIPCError; break; };
            if (IOService_Create_Rpl_ObjRefs   != replyContent.__hdr.objectRefs) { ret = kIOReturnIPCError; break; };
        }
    }
    while (false);
    if (kIOReturnSuccess == ret)
    {
        *result = OSDynamicCast(IOService, (OSObject *) replyContent.result);
        if (replyContent.result && !*result) ret = kIOReturnBadArgument;
    }


    return (ret);
}

kern_return_t
IOService::Terminate(
        uint64_t options,
        OSDispatchMethod supermethod)
{
    kern_return_t ret;
    union
    {
        IOService_Terminate_Msg_With_Content msg;
        struct
        {
            IOService_Terminate_Rpl_With_Content rpl;
            mach_msg_max_trailer_t trailer;
        } rpl;
    } buf;
    struct IOService_Terminate_Msg_With_Content * msg = &buf.msg;
    struct IOService_Terminate_Rpl_With_Content * rpl = &buf.rpl.rpl;

    IOService_Terminate_Msg_Content requestContent = {};
    IOService_Terminate_Rpl_Content replyContent = {};
    memset(msg, 0, sizeof(*msg));
    msg->mach.msgh.msgh_id   = kIORPCVersion190615;
    msg->mach.msgh.msgh_size = sizeof(*msg);
    requestContent.__hdr.flags = 0*kIORPCMessageOneway
                             | 1*kIORPCMessageSimpleReply
                             | 0*kIORPCMessageLocalHost
                             | 0*kIORPCMessageOnqueue;
    requestContent.__hdr.msgid = IOService_Terminate_ID;
    requestContent.__object = (OSObjectRef) this;
    requestContent.__hdr.objectRefs = IOService_Terminate_Msg_ObjRefs;
    msg->mach.msgh_body.msgh_descriptor_count = 1;

    msg->__object__descriptor.type = MACH_MSG_PORT_DESCRIPTOR;

    requestContent.options = options;

    __builtin_memcpy(msg->content, &requestContent, sizeof(requestContent));
    IORPC rpc = { .message = &buf.msg.mach, .reply = &buf.rpl.rpl.mach, .sendSize = sizeof(buf.msg), .replySize = sizeof(buf.rpl) };
    if (supermethod) ret = supermethod((OSObject *)this, rpc);
    else             ret = ((OSObject *)this)->Invoke(rpc);

    if (kIOReturnSuccess == ret) {
        XnuWireView view = {};
        if (!xnu_wire_read(rpl, sizeof(buf.rpl), true, nullptr, 0, view) ||
            view.descriptorCount != 0 || view.wireSize != sizeof(*rpl) ||
            view.contentOffset != __builtin_offsetof(IOService_Terminate_Rpl_With_Content, content))
            return kIOReturnIPCError;
        __builtin_memcpy(&replyContent, rpl->content, sizeof(replyContent));
    }
    if (kIOReturnSuccess == ret)
    do {
        {
            if (rpl->mach.msgh.msgh_size                  != sizeof(*rpl)) { ret = kIOReturnIPCError; break; };
            if (replyContent.__hdr.msgid                  != IOService_Terminate_ID) { ret = kIOReturnIPCError; break; };
            if (rpl->mach.msgh_body.msgh_descriptor_count != 0) { ret = kIOReturnIPCError; break; };
            if (IOService_Terminate_Rpl_ObjRefs   != replyContent.__hdr.objectRefs) { ret = kIOReturnIPCError; break; };
        }
    }
    while (false);
    if (kIOReturnSuccess == ret)
    {
    }


    return (ret);
}

kern_return_t
IOService::CopyProviderProperties(
        OSArray * propertyKeys,
        OSArray ** properties,
        OSDispatchMethod supermethod)
{
    kern_return_t ret;
    union
    {
        IOService_CopyProviderProperties_Msg_With_Content msg;
        struct
        {
            IOService_CopyProviderProperties_Rpl_With_Content rpl;
            mach_msg_max_trailer_t trailer;
        } rpl;
    } buf;
    struct IOService_CopyProviderProperties_Msg_With_Content * msg = &buf.msg;
    struct IOService_CopyProviderProperties_Rpl_With_Content * rpl = &buf.rpl.rpl;

    IOService_CopyProviderProperties_Msg_Content requestContent = {};
    IOService_CopyProviderProperties_Rpl_Content replyContent = {};
    memset(msg, 0, sizeof(*msg));
    msg->mach.msgh.msgh_id   = kIORPCVersion190615;
    msg->mach.msgh.msgh_size = sizeof(*msg);
    requestContent.__hdr.flags = 0*kIORPCMessageOneway
                             | 0*kIORPCMessageSimpleReply
                             | 0*kIORPCMessageLocalHost
                             | 0*kIORPCMessageOnqueue;
    requestContent.__hdr.msgid = IOService_CopyProviderProperties_ID;
    requestContent.__object = (OSObjectRef) this;
    requestContent.__hdr.objectRefs = IOService_CopyProviderProperties_Msg_ObjRefs;
    msg->mach.msgh_body.msgh_descriptor_count = 2;

    msg->__object__descriptor.type = MACH_MSG_PORT_DESCRIPTOR;

    msg->propertyKeys__descriptor.type = MACH_MSG_OOL_DESCRIPTOR;
    msg->propertyKeys__descriptor.copy = MACH_MSG_VIRTUAL_COPY;
    msg->propertyKeys__descriptor.address = (void *) __builtin_offsetof(IOService_CopyProviderProperties_Msg_Content, propertyKeys);
    requestContent.propertyKeys = propertyKeys;

    if (!properties) return kIOReturnBadArgument;
    __builtin_memcpy(msg->content, &requestContent, sizeof(requestContent));
    IORPC rpc = { .message = &buf.msg.mach, .reply = &buf.rpl.rpl.mach, .sendSize = sizeof(buf.msg), .replySize = sizeof(buf.rpl) };
    if (supermethod) ret = supermethod((OSObject *)this, rpc);
    else             ret = ((OSObject *)this)->Invoke(rpc);

    if (kIOReturnSuccess == ret) {
        XnuWireView view = {};
        const unsigned char replyTypes[] = {MACH_MSG_OOL_DESCRIPTOR};
        if (!xnu_wire_read(rpl, sizeof(buf.rpl), true, replyTypes, 1, view) ||
            view.descriptorCount != 1 || view.wireSize != sizeof(*rpl) ||
            view.contentOffset != __builtin_offsetof(IOService_CopyProviderProperties_Rpl_With_Content, content))
            return kIOReturnIPCError;
        __builtin_memcpy(&replyContent, rpl->content, sizeof(replyContent));
    }
    if (kIOReturnSuccess == ret)
    do {
        {
            if (rpl->mach.msgh.msgh_size                  != sizeof(*rpl)) { ret = kIOReturnIPCError; break; };
            if (replyContent.__hdr.msgid                  != IOService_CopyProviderProperties_ID) { ret = kIOReturnIPCError; break; };
            if (rpl->mach.msgh_body.msgh_descriptor_count != 1) { ret = kIOReturnIPCError; break; };
            if (IOService_CopyProviderProperties_Rpl_ObjRefs   != replyContent.__hdr.objectRefs) { ret = kIOReturnIPCError; break; };
        }
    }
    while (false);
    if (kIOReturnSuccess == ret)
    {
        *properties = OSDynamicCast(OSArray, (OSObject *) replyContent.properties);
        if (replyContent.properties && !*properties) ret = kIOReturnBadArgument;
    }


    return (ret);
}

kern_return_t
IOService::RequireMaxBusStall(
        uint64_t maxBusStall,
        OSDispatchMethod supermethod)
{
    kern_return_t ret;
    union
    {
        IOService_RequireMaxBusStall_Msg_With_Content msg;
        struct
        {
            IOService_RequireMaxBusStall_Rpl_With_Content rpl;
            mach_msg_max_trailer_t trailer;
        } rpl;
    } buf;
    struct IOService_RequireMaxBusStall_Msg_With_Content * msg = &buf.msg;
    struct IOService_RequireMaxBusStall_Rpl_With_Content * rpl = &buf.rpl.rpl;

    IOService_RequireMaxBusStall_Msg_Content requestContent = {};
    IOService_RequireMaxBusStall_Rpl_Content replyContent = {};
    memset(msg, 0, sizeof(*msg));
    msg->mach.msgh.msgh_id   = kIORPCVersion190615;
    msg->mach.msgh.msgh_size = sizeof(*msg);
    requestContent.__hdr.flags = 0*kIORPCMessageOneway
                             | 1*kIORPCMessageSimpleReply
                             | 0*kIORPCMessageLocalHost
                             | 0*kIORPCMessageOnqueue;
    requestContent.__hdr.msgid = IOService_RequireMaxBusStall_ID;
    requestContent.__object = (OSObjectRef) this;
    requestContent.__hdr.objectRefs = IOService_RequireMaxBusStall_Msg_ObjRefs;
    msg->mach.msgh_body.msgh_descriptor_count = 1;

    msg->__object__descriptor.type = MACH_MSG_PORT_DESCRIPTOR;

    requestContent.maxBusStall = maxBusStall;

    __builtin_memcpy(msg->content, &requestContent, sizeof(requestContent));
    IORPC rpc = { .message = &buf.msg.mach, .reply = &buf.rpl.rpl.mach, .sendSize = sizeof(buf.msg), .replySize = sizeof(buf.rpl) };
    if (supermethod) ret = supermethod((OSObject *)this, rpc);
    else             ret = ((OSObject *)this)->Invoke(rpc);

    if (kIOReturnSuccess == ret) {
        XnuWireView view = {};
        if (!xnu_wire_read(rpl, sizeof(buf.rpl), true, nullptr, 0, view) ||
            view.descriptorCount != 0 || view.wireSize != sizeof(*rpl) ||
            view.contentOffset != __builtin_offsetof(IOService_RequireMaxBusStall_Rpl_With_Content, content))
            return kIOReturnIPCError;
        __builtin_memcpy(&replyContent, rpl->content, sizeof(replyContent));
    }
    if (kIOReturnSuccess == ret)
    do {
        {
            if (rpl->mach.msgh.msgh_size                  != sizeof(*rpl)) { ret = kIOReturnIPCError; break; };
            if (replyContent.__hdr.msgid                  != IOService_RequireMaxBusStall_ID) { ret = kIOReturnIPCError; break; };
            if (rpl->mach.msgh_body.msgh_descriptor_count != 0) { ret = kIOReturnIPCError; break; };
            if (IOService_RequireMaxBusStall_Rpl_ObjRefs   != replyContent.__hdr.objectRefs) { ret = kIOReturnIPCError; break; };
        }
    }
    while (false);
    if (kIOReturnSuccess == ret)
    {
    }


    return (ret);
}

kern_return_t
IOService::AdjustBusy(
        int32_t delta,
        OSDispatchMethod supermethod)
{
    kern_return_t ret;
    union
    {
        IOService_AdjustBusy_Msg_With_Content msg;
        struct
        {
            IOService_AdjustBusy_Rpl_With_Content rpl;
            mach_msg_max_trailer_t trailer;
        } rpl;
    } buf;
    struct IOService_AdjustBusy_Msg_With_Content * msg = &buf.msg;
    struct IOService_AdjustBusy_Rpl_With_Content * rpl = &buf.rpl.rpl;

    IOService_AdjustBusy_Msg_Content requestContent = {};
    IOService_AdjustBusy_Rpl_Content replyContent = {};
    memset(msg, 0, sizeof(*msg));
    msg->mach.msgh.msgh_id   = kIORPCVersion190615;
    msg->mach.msgh.msgh_size = sizeof(*msg);
    requestContent.__hdr.flags = 0*kIORPCMessageOneway
                             | 1*kIORPCMessageSimpleReply
                             | 0*kIORPCMessageLocalHost
                             | 0*kIORPCMessageOnqueue;
    requestContent.__hdr.msgid = IOService_AdjustBusy_ID;
    requestContent.__object = (OSObjectRef) this;
    requestContent.__hdr.objectRefs = IOService_AdjustBusy_Msg_ObjRefs;
    msg->mach.msgh_body.msgh_descriptor_count = 1;

    msg->__object__descriptor.type = MACH_MSG_PORT_DESCRIPTOR;

    requestContent.delta = delta;

    __builtin_memcpy(msg->content, &requestContent, sizeof(requestContent));
    IORPC rpc = { .message = &buf.msg.mach, .reply = &buf.rpl.rpl.mach, .sendSize = sizeof(buf.msg), .replySize = sizeof(buf.rpl) };
    if (supermethod) ret = supermethod((OSObject *)this, rpc);
    else             ret = ((OSObject *)this)->Invoke(rpc);

    if (kIOReturnSuccess == ret) {
        XnuWireView view = {};
        if (!xnu_wire_read(rpl, sizeof(buf.rpl), true, nullptr, 0, view) ||
            view.descriptorCount != 0 || view.wireSize != sizeof(*rpl) ||
            view.contentOffset != __builtin_offsetof(IOService_AdjustBusy_Rpl_With_Content, content))
            return kIOReturnIPCError;
        __builtin_memcpy(&replyContent, rpl->content, sizeof(replyContent));
    }
    if (kIOReturnSuccess == ret)
    do {
        {
            if (rpl->mach.msgh.msgh_size                  != sizeof(*rpl)) { ret = kIOReturnIPCError; break; };
            if (replyContent.__hdr.msgid                  != IOService_AdjustBusy_ID) { ret = kIOReturnIPCError; break; };
            if (rpl->mach.msgh_body.msgh_descriptor_count != 0) { ret = kIOReturnIPCError; break; };
            if (IOService_AdjustBusy_Rpl_ObjRefs   != replyContent.__hdr.objectRefs) { ret = kIOReturnIPCError; break; };
        }
    }
    while (false);
    if (kIOReturnSuccess == ret)
    {
    }


    return (ret);
}

kern_return_t
IOService::GetBusyState(
        uint32_t * busyState,
        OSDispatchMethod supermethod)
{
    kern_return_t ret;
    union
    {
        IOService_GetBusyState_Msg_With_Content msg;
        struct
        {
            IOService_GetBusyState_Rpl_With_Content rpl;
            mach_msg_max_trailer_t trailer;
        } rpl;
    } buf;
    struct IOService_GetBusyState_Msg_With_Content * msg = &buf.msg;
    struct IOService_GetBusyState_Rpl_With_Content * rpl = &buf.rpl.rpl;

    IOService_GetBusyState_Msg_Content requestContent = {};
    IOService_GetBusyState_Rpl_Content replyContent = {};
    memset(msg, 0, sizeof(*msg));
    msg->mach.msgh.msgh_id   = kIORPCVersion190615;
    msg->mach.msgh.msgh_size = sizeof(*msg);
    requestContent.__hdr.flags = 0*kIORPCMessageOneway
                             | 1*kIORPCMessageSimpleReply
                             | 0*kIORPCMessageLocalHost
                             | 0*kIORPCMessageOnqueue;
    requestContent.__hdr.msgid = IOService_GetBusyState_ID;
    requestContent.__object = (OSObjectRef) this;
    requestContent.__hdr.objectRefs = IOService_GetBusyState_Msg_ObjRefs;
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
            view.contentOffset != __builtin_offsetof(IOService_GetBusyState_Rpl_With_Content, content))
            return kIOReturnIPCError;
        __builtin_memcpy(&replyContent, rpl->content, sizeof(replyContent));
    }
    if (kIOReturnSuccess == ret)
    do {
        {
            if (rpl->mach.msgh.msgh_size                  != sizeof(*rpl)) { ret = kIOReturnIPCError; break; };
            if (replyContent.__hdr.msgid                  != IOService_GetBusyState_ID) { ret = kIOReturnIPCError; break; };
            if (rpl->mach.msgh_body.msgh_descriptor_count != 0) { ret = kIOReturnIPCError; break; };
            if (IOService_GetBusyState_Rpl_ObjRefs   != replyContent.__hdr.objectRefs) { ret = kIOReturnIPCError; break; };
        }
    }
    while (false);
    if (kIOReturnSuccess == ret)
    {
        if (busyState) *busyState = replyContent.busyState;
    }


    return (ret);
}

kern_return_t
IOService::CoreAnalyticsSendEvent(
        uint64_t options,
        OSString * eventName,
        OSDictionary * eventPayload,
        OSDispatchMethod supermethod)
{
    kern_return_t ret;
    union
    {
        IOService_CoreAnalyticsSendEvent_Msg_With_Content msg;
        struct
        {
            IOService_CoreAnalyticsSendEvent_Rpl_With_Content rpl;
            mach_msg_max_trailer_t trailer;
        } rpl;
    } buf;
    struct IOService_CoreAnalyticsSendEvent_Msg_With_Content * msg = &buf.msg;
    struct IOService_CoreAnalyticsSendEvent_Rpl_With_Content * rpl = &buf.rpl.rpl;

    IOService_CoreAnalyticsSendEvent_Msg_Content requestContent = {};
    IOService_CoreAnalyticsSendEvent_Rpl_Content replyContent = {};
    memset(msg, 0, sizeof(*msg));
    msg->mach.msgh.msgh_id   = kIORPCVersion190615;
    msg->mach.msgh.msgh_size = sizeof(*msg);
    requestContent.__hdr.flags = 0*kIORPCMessageOneway
                             | 0*kIORPCMessageSimpleReply
                             | 0*kIORPCMessageLocalHost
                             | 0*kIORPCMessageOnqueue;
    requestContent.__hdr.msgid = IOService_CoreAnalyticsSendEvent_ID;
    requestContent.__object = (OSObjectRef) this;
    requestContent.__hdr.objectRefs = IOService_CoreAnalyticsSendEvent_Msg_ObjRefs;
    msg->mach.msgh_body.msgh_descriptor_count = 3;

    msg->__object__descriptor.type = MACH_MSG_PORT_DESCRIPTOR;

    requestContent.options = options;

    msg->eventName__descriptor.type = MACH_MSG_OOL_DESCRIPTOR;
    msg->eventName__descriptor.copy = MACH_MSG_VIRTUAL_COPY;
    msg->eventName__descriptor.address = (void *) __builtin_offsetof(IOService_CoreAnalyticsSendEvent_Msg_Content, eventName);
    requestContent.eventName = eventName;

    msg->eventPayload__descriptor.type = MACH_MSG_OOL_DESCRIPTOR;
    msg->eventPayload__descriptor.copy = MACH_MSG_VIRTUAL_COPY;
    msg->eventPayload__descriptor.address = (void *) __builtin_offsetof(IOService_CoreAnalyticsSendEvent_Msg_Content, eventPayload);
    requestContent.eventPayload = eventPayload;

    __builtin_memcpy(msg->content, &requestContent, sizeof(requestContent));
    IORPC rpc = { .message = &buf.msg.mach, .reply = &buf.rpl.rpl.mach, .sendSize = sizeof(buf.msg), .replySize = sizeof(buf.rpl) };
    if (supermethod) ret = supermethod((OSObject *)this, rpc);
    else             ret = ((OSObject *)this)->Invoke(rpc);

    if (kIOReturnSuccess == ret) {
        XnuWireView view = {};
        if (!xnu_wire_read(rpl, sizeof(buf.rpl), true, nullptr, 0, view) ||
            view.descriptorCount != 0 || view.wireSize != sizeof(*rpl) ||
            view.contentOffset != __builtin_offsetof(IOService_CoreAnalyticsSendEvent_Rpl_With_Content, content))
            return kIOReturnIPCError;
        __builtin_memcpy(&replyContent, rpl->content, sizeof(replyContent));
    }
    if (kIOReturnSuccess == ret)
    do {
        {
            if (rpl->mach.msgh.msgh_size                  != sizeof(*rpl)) { ret = kIOReturnIPCError; break; };
            if (replyContent.__hdr.msgid                  != IOService_CoreAnalyticsSendEvent_ID) { ret = kIOReturnIPCError; break; };
            if (rpl->mach.msgh_body.msgh_descriptor_count != 0) { ret = kIOReturnIPCError; break; };
            if (IOService_CoreAnalyticsSendEvent_Rpl_ObjRefs   != replyContent.__hdr.objectRefs) { ret = kIOReturnIPCError; break; };
        }
    }
    while (false);
    if (kIOReturnSuccess == ret)
    {
    }


    return (ret);
}

IOReturn
IOService::UpdateReport(
        OSData * channels,
        uint32_t action,
        uint32_t * outElementCount,
        uint64_t offset,
        uint64_t capacity,
        IOMemoryDescriptor * buffer,
        OSDispatchMethod supermethod)
{
    kern_return_t ret;
    union
    {
        IOService_UpdateReport_Msg_With_Content msg;
        struct
        {
            IOService_UpdateReport_Rpl_With_Content rpl;
            mach_msg_max_trailer_t trailer;
        } rpl;
    } buf;
    struct IOService_UpdateReport_Msg_With_Content * msg = &buf.msg;
    struct IOService_UpdateReport_Rpl_With_Content * rpl = &buf.rpl.rpl;

    IOService_UpdateReport_Msg_Content requestContent = {};
    IOService_UpdateReport_Rpl_Content replyContent = {};
    memset(msg, 0, sizeof(*msg));
    msg->mach.msgh.msgh_id   = kIORPCVersion190615;
    msg->mach.msgh.msgh_size = sizeof(*msg);
    requestContent.__hdr.flags = 0*kIORPCMessageOneway
                             | 0*kIORPCMessageSimpleReply
                             | 0*kIORPCMessageLocalHost
                             | 0*kIORPCMessageOnqueue;
    requestContent.__hdr.msgid = IOService_UpdateReport_ID;
    requestContent.__object = (OSObjectRef) this;
    requestContent.__hdr.objectRefs = IOService_UpdateReport_Msg_ObjRefs;
    msg->mach.msgh_body.msgh_descriptor_count = 3;

    msg->__object__descriptor.type = MACH_MSG_PORT_DESCRIPTOR;

    msg->channels__descriptor.type = MACH_MSG_OOL_DESCRIPTOR;
    msg->channels__descriptor.copy = MACH_MSG_VIRTUAL_COPY;
    msg->channels__descriptor.address = (void *) __builtin_offsetof(IOService_UpdateReport_Msg_Content, channels);
    requestContent.channels = channels;

    requestContent.action = action;

    requestContent.offset = offset;

    requestContent.capacity = capacity;

    msg->buffer__descriptor.type = MACH_MSG_PORT_DESCRIPTOR;
    requestContent.buffer = (OSObjectRef) buffer;

    __builtin_memcpy(msg->content, &requestContent, sizeof(requestContent));
    IORPC rpc = { .message = &buf.msg.mach, .reply = &buf.rpl.rpl.mach, .sendSize = sizeof(buf.msg), .replySize = sizeof(buf.rpl) };
    if (supermethod) ret = supermethod((OSObject *)this, rpc);
    else             ret = ((OSObject *)this)->Invoke(rpc);

    if (kIOReturnSuccess == ret) {
        XnuWireView view = {};
        if (!xnu_wire_read(rpl, sizeof(buf.rpl), true, nullptr, 0, view) ||
            view.descriptorCount != 0 || view.wireSize != sizeof(*rpl) ||
            view.contentOffset != __builtin_offsetof(IOService_UpdateReport_Rpl_With_Content, content))
            return kIOReturnIPCError;
        __builtin_memcpy(&replyContent, rpl->content, sizeof(replyContent));
    }
    if (kIOReturnSuccess == ret)
    do {
        {
            if (rpl->mach.msgh.msgh_size                  != sizeof(*rpl)) { ret = kIOReturnIPCError; break; };
            if (replyContent.__hdr.msgid                  != IOService_UpdateReport_ID) { ret = kIOReturnIPCError; break; };
            if (rpl->mach.msgh_body.msgh_descriptor_count != 0) { ret = kIOReturnIPCError; break; };
            if (IOService_UpdateReport_Rpl_ObjRefs   != replyContent.__hdr.objectRefs) { ret = kIOReturnIPCError; break; };
        }
    }
    while (false);
    if (kIOReturnSuccess == ret)
    {
        if (outElementCount) *outElementCount = replyContent.outElementCount;
    }


    return (ret);
}

IOReturn
IOService::ConfigureReport(
        OSData * channels,
        uint32_t action,
        uint32_t * outCount,
        OSDispatchMethod supermethod)
{
    kern_return_t ret;
    union
    {
        IOService_ConfigureReport_Msg_With_Content msg;
        struct
        {
            IOService_ConfigureReport_Rpl_With_Content rpl;
            mach_msg_max_trailer_t trailer;
        } rpl;
    } buf;
    struct IOService_ConfigureReport_Msg_With_Content * msg = &buf.msg;
    struct IOService_ConfigureReport_Rpl_With_Content * rpl = &buf.rpl.rpl;

    IOService_ConfigureReport_Msg_Content requestContent = {};
    IOService_ConfigureReport_Rpl_Content replyContent = {};
    memset(msg, 0, sizeof(*msg));
    msg->mach.msgh.msgh_id   = kIORPCVersion190615;
    msg->mach.msgh.msgh_size = sizeof(*msg);
    requestContent.__hdr.flags = 0*kIORPCMessageOneway
                             | 0*kIORPCMessageSimpleReply
                             | 0*kIORPCMessageLocalHost
                             | 0*kIORPCMessageOnqueue;
    requestContent.__hdr.msgid = IOService_ConfigureReport_ID;
    requestContent.__object = (OSObjectRef) this;
    requestContent.__hdr.objectRefs = IOService_ConfigureReport_Msg_ObjRefs;
    msg->mach.msgh_body.msgh_descriptor_count = 2;

    msg->__object__descriptor.type = MACH_MSG_PORT_DESCRIPTOR;

    msg->channels__descriptor.type = MACH_MSG_OOL_DESCRIPTOR;
    msg->channels__descriptor.copy = MACH_MSG_VIRTUAL_COPY;
    msg->channels__descriptor.address = (void *) __builtin_offsetof(IOService_ConfigureReport_Msg_Content, channels);
    requestContent.channels = channels;

    requestContent.action = action;

    __builtin_memcpy(msg->content, &requestContent, sizeof(requestContent));
    IORPC rpc = { .message = &buf.msg.mach, .reply = &buf.rpl.rpl.mach, .sendSize = sizeof(buf.msg), .replySize = sizeof(buf.rpl) };
    if (supermethod) ret = supermethod((OSObject *)this, rpc);
    else             ret = ((OSObject *)this)->Invoke(rpc);

    if (kIOReturnSuccess == ret) {
        XnuWireView view = {};
        if (!xnu_wire_read(rpl, sizeof(buf.rpl), true, nullptr, 0, view) ||
            view.descriptorCount != 0 || view.wireSize != sizeof(*rpl) ||
            view.contentOffset != __builtin_offsetof(IOService_ConfigureReport_Rpl_With_Content, content))
            return kIOReturnIPCError;
        __builtin_memcpy(&replyContent, rpl->content, sizeof(replyContent));
    }
    if (kIOReturnSuccess == ret)
    do {
        {
            if (rpl->mach.msgh.msgh_size                  != sizeof(*rpl)) { ret = kIOReturnIPCError; break; };
            if (replyContent.__hdr.msgid                  != IOService_ConfigureReport_ID) { ret = kIOReturnIPCError; break; };
            if (rpl->mach.msgh_body.msgh_descriptor_count != 0) { ret = kIOReturnIPCError; break; };
            if (IOService_ConfigureReport_Rpl_ObjRefs   != replyContent.__hdr.objectRefs) { ret = kIOReturnIPCError; break; };
        }
    }
    while (false);
    if (kIOReturnSuccess == ret)
    {
        if (outCount) *outCount = replyContent.outCount;
    }


    return (ret);
}

IOReturn
IOService::SetLegend(
        OSArray * legend,
        bool is_public,
        OSDispatchMethod supermethod)
{
    kern_return_t ret;
    union
    {
        IOService_SetLegend_Msg_With_Content msg;
        struct
        {
            IOService_SetLegend_Rpl_With_Content rpl;
            mach_msg_max_trailer_t trailer;
        } rpl;
    } buf;
    struct IOService_SetLegend_Msg_With_Content * msg = &buf.msg;
    struct IOService_SetLegend_Rpl_With_Content * rpl = &buf.rpl.rpl;

    IOService_SetLegend_Msg_Content requestContent = {};
    IOService_SetLegend_Rpl_Content replyContent = {};
    memset(msg, 0, sizeof(*msg));
    msg->mach.msgh.msgh_id   = kIORPCVersion190615;
    msg->mach.msgh.msgh_size = sizeof(*msg);
    requestContent.__hdr.flags = 0*kIORPCMessageOneway
                             | 0*kIORPCMessageSimpleReply
                             | 0*kIORPCMessageLocalHost
                             | 0*kIORPCMessageOnqueue;
    requestContent.__hdr.msgid = IOService_SetLegend_ID;
    requestContent.__object = (OSObjectRef) this;
    requestContent.__hdr.objectRefs = IOService_SetLegend_Msg_ObjRefs;
    msg->mach.msgh_body.msgh_descriptor_count = 2;

    msg->__object__descriptor.type = MACH_MSG_PORT_DESCRIPTOR;

    msg->legend__descriptor.type = MACH_MSG_OOL_DESCRIPTOR;
    msg->legend__descriptor.copy = MACH_MSG_VIRTUAL_COPY;
    msg->legend__descriptor.address = (void *) __builtin_offsetof(IOService_SetLegend_Msg_Content, legend);
    requestContent.legend = legend;

    requestContent.is_public = is_public;

    __builtin_memcpy(msg->content, &requestContent, sizeof(requestContent));
    IORPC rpc = { .message = &buf.msg.mach, .reply = &buf.rpl.rpl.mach, .sendSize = sizeof(buf.msg), .replySize = sizeof(buf.rpl) };
    if (supermethod) ret = supermethod((OSObject *)this, rpc);
    else             ret = ((OSObject *)this)->Invoke(rpc);

    if (kIOReturnSuccess == ret) {
        XnuWireView view = {};
        if (!xnu_wire_read(rpl, sizeof(buf.rpl), true, nullptr, 0, view) ||
            view.descriptorCount != 0 || view.wireSize != sizeof(*rpl) ||
            view.contentOffset != __builtin_offsetof(IOService_SetLegend_Rpl_With_Content, content))
            return kIOReturnIPCError;
        __builtin_memcpy(&replyContent, rpl->content, sizeof(replyContent));
    }
    if (kIOReturnSuccess == ret)
    do {
        {
            if (rpl->mach.msgh.msgh_size                  != sizeof(*rpl)) { ret = kIOReturnIPCError; break; };
            if (replyContent.__hdr.msgid                  != IOService_SetLegend_ID) { ret = kIOReturnIPCError; break; };
            if (rpl->mach.msgh_body.msgh_descriptor_count != 0) { ret = kIOReturnIPCError; break; };
            if (IOService_SetLegend_Rpl_ObjRefs   != replyContent.__hdr.objectRefs) { ret = kIOReturnIPCError; break; };
        }
    }
    while (false);
    if (kIOReturnSuccess == ret)
    {
    }


    return (ret);
}

kern_return_t
IOService::CopyName(
        OSString ** name,
        OSDispatchMethod supermethod)
{
    kern_return_t ret;
    union
    {
        IOService_CopyName_Msg_With_Content msg;
        struct
        {
            IOService_CopyName_Rpl_With_Content rpl;
            mach_msg_max_trailer_t trailer;
        } rpl;
    } buf;
    struct IOService_CopyName_Msg_With_Content * msg = &buf.msg;
    struct IOService_CopyName_Rpl_With_Content * rpl = &buf.rpl.rpl;

    IOService_CopyName_Msg_Content requestContent = {};
    IOService_CopyName_Rpl_Content replyContent = {};
    memset(msg, 0, sizeof(*msg));
    msg->mach.msgh.msgh_id   = kIORPCVersion190615;
    msg->mach.msgh.msgh_size = sizeof(*msg);
    requestContent.__hdr.flags = 0*kIORPCMessageOneway
                             | 0*kIORPCMessageSimpleReply
                             | 0*kIORPCMessageLocalHost
                             | 0*kIORPCMessageOnqueue;
    requestContent.__hdr.msgid = IOService_CopyName_ID;
    requestContent.__object = (OSObjectRef) this;
    requestContent.__hdr.objectRefs = IOService_CopyName_Msg_ObjRefs;
    msg->mach.msgh_body.msgh_descriptor_count = 1;

    msg->__object__descriptor.type = MACH_MSG_PORT_DESCRIPTOR;

    if (!name) return kIOReturnBadArgument;
    __builtin_memcpy(msg->content, &requestContent, sizeof(requestContent));
    IORPC rpc = { .message = &buf.msg.mach, .reply = &buf.rpl.rpl.mach, .sendSize = sizeof(buf.msg), .replySize = sizeof(buf.rpl) };
    if (supermethod) ret = supermethod((OSObject *)this, rpc);
    else             ret = ((OSObject *)this)->Invoke(rpc);

    if (kIOReturnSuccess == ret) {
        XnuWireView view = {};
        const unsigned char replyTypes[] = {MACH_MSG_OOL_DESCRIPTOR};
        if (!xnu_wire_read(rpl, sizeof(buf.rpl), true, replyTypes, 1, view) ||
            view.descriptorCount != 1 || view.wireSize != sizeof(*rpl) ||
            view.contentOffset != __builtin_offsetof(IOService_CopyName_Rpl_With_Content, content))
            return kIOReturnIPCError;
        __builtin_memcpy(&replyContent, rpl->content, sizeof(replyContent));
    }
    if (kIOReturnSuccess == ret)
    do {
        {
            if (rpl->mach.msgh.msgh_size                  != sizeof(*rpl)) { ret = kIOReturnIPCError; break; };
            if (replyContent.__hdr.msgid                  != IOService_CopyName_ID) { ret = kIOReturnIPCError; break; };
            if (rpl->mach.msgh_body.msgh_descriptor_count != 1) { ret = kIOReturnIPCError; break; };
            if (IOService_CopyName_Rpl_ObjRefs   != replyContent.__hdr.objectRefs) { ret = kIOReturnIPCError; break; };
        }
    }
    while (false);
    if (kIOReturnSuccess == ret)
    {
        *name = OSDynamicCast(OSString, (OSObject *) replyContent.name);
        if (replyContent.name && !*name) ret = kIOReturnBadArgument;
    }


    return (ret);
}

kern_return_t
IOService::StringFromReturn(
        IOReturn retval,
        OSString ** str,
        OSDispatchMethod supermethod)
{
    kern_return_t ret;
    union
    {
        IOService_StringFromReturn_Msg_With_Content msg;
        struct
        {
            IOService_StringFromReturn_Rpl_With_Content rpl;
            mach_msg_max_trailer_t trailer;
        } rpl;
    } buf;
    struct IOService_StringFromReturn_Msg_With_Content * msg = &buf.msg;
    struct IOService_StringFromReturn_Rpl_With_Content * rpl = &buf.rpl.rpl;

    IOService_StringFromReturn_Msg_Content requestContent = {};
    IOService_StringFromReturn_Rpl_Content replyContent = {};
    memset(msg, 0, sizeof(*msg));
    msg->mach.msgh.msgh_id   = kIORPCVersion190615;
    msg->mach.msgh.msgh_size = sizeof(*msg);
    requestContent.__hdr.flags = 0*kIORPCMessageOneway
                             | 0*kIORPCMessageSimpleReply
                             | 0*kIORPCMessageLocalHost
                             | 0*kIORPCMessageOnqueue;
    requestContent.__hdr.msgid = IOService_StringFromReturn_ID;
    requestContent.__object = (OSObjectRef) this;
    requestContent.__hdr.objectRefs = IOService_StringFromReturn_Msg_ObjRefs;
    msg->mach.msgh_body.msgh_descriptor_count = 1;

    msg->__object__descriptor.type = MACH_MSG_PORT_DESCRIPTOR;

    requestContent.retval = retval;

    if (!str) return kIOReturnBadArgument;
    __builtin_memcpy(msg->content, &requestContent, sizeof(requestContent));
    IORPC rpc = { .message = &buf.msg.mach, .reply = &buf.rpl.rpl.mach, .sendSize = sizeof(buf.msg), .replySize = sizeof(buf.rpl) };
    if (supermethod) ret = supermethod((OSObject *)this, rpc);
    else             ret = ((OSObject *)this)->Invoke(rpc);

    if (kIOReturnSuccess == ret) {
        XnuWireView view = {};
        const unsigned char replyTypes[] = {MACH_MSG_OOL_DESCRIPTOR};
        if (!xnu_wire_read(rpl, sizeof(buf.rpl), true, replyTypes, 1, view) ||
            view.descriptorCount != 1 || view.wireSize != sizeof(*rpl) ||
            view.contentOffset != __builtin_offsetof(IOService_StringFromReturn_Rpl_With_Content, content))
            return kIOReturnIPCError;
        __builtin_memcpy(&replyContent, rpl->content, sizeof(replyContent));
    }
    if (kIOReturnSuccess == ret)
    do {
        {
            if (rpl->mach.msgh.msgh_size                  != sizeof(*rpl)) { ret = kIOReturnIPCError; break; };
            if (replyContent.__hdr.msgid                  != IOService_StringFromReturn_ID) { ret = kIOReturnIPCError; break; };
            if (rpl->mach.msgh_body.msgh_descriptor_count != 1) { ret = kIOReturnIPCError; break; };
            if (IOService_StringFromReturn_Rpl_ObjRefs   != replyContent.__hdr.objectRefs) { ret = kIOReturnIPCError; break; };
        }
    }
    while (false);
    if (kIOReturnSuccess == ret)
    {
        *str = OSDynamicCast(OSString, (OSObject *) replyContent.str);
        if (replyContent.str && !*str) ret = kIOReturnBadArgument;
    }


    return (ret);
}

kern_return_t
IOService::_ClaimSystemWakeEvent(
        IOService * device,
        uint64_t flags,
        const char * reason,
        OSContainer * details,
        OSDispatchMethod supermethod)
{
    kern_return_t ret;
    union
    {
        IOService__ClaimSystemWakeEvent_Msg_With_Content msg;
        struct
        {
            IOService__ClaimSystemWakeEvent_Rpl_With_Content rpl;
            mach_msg_max_trailer_t trailer;
        } rpl;
    } buf;
    struct IOService__ClaimSystemWakeEvent_Msg_With_Content * msg = &buf.msg;
    struct IOService__ClaimSystemWakeEvent_Rpl_With_Content * rpl = &buf.rpl.rpl;

    IOService__ClaimSystemWakeEvent_Msg_Content requestContent = {};
    IOService__ClaimSystemWakeEvent_Rpl_Content replyContent = {};
    memset(msg, 0, sizeof(*msg));
    msg->mach.msgh.msgh_id   = kIORPCVersion190615;
    msg->mach.msgh.msgh_size = sizeof(*msg);
    requestContent.__hdr.flags = 0*kIORPCMessageOneway
                             | 0*kIORPCMessageSimpleReply
                             | 0*kIORPCMessageLocalHost
                             | 0*kIORPCMessageOnqueue;
    requestContent.__hdr.msgid = IOService__ClaimSystemWakeEvent_ID;
    requestContent.__object = (OSObjectRef) this;
    requestContent.__hdr.objectRefs = IOService__ClaimSystemWakeEvent_Msg_ObjRefs;
    msg->mach.msgh_body.msgh_descriptor_count = 3;

    msg->__object__descriptor.type = MACH_MSG_PORT_DESCRIPTOR;

    msg->device__descriptor.type = MACH_MSG_PORT_DESCRIPTOR;
    requestContent.device = (OSObjectRef) device;

    requestContent.flags = flags;

    requestContent.reason = NULL;

    if (!reason) return kIOReturnBadArgument;
    strlcpy(&requestContent.__reason[0], reason, sizeof(requestContent.__reason));

    msg->details__descriptor.type = MACH_MSG_OOL_DESCRIPTOR;
    msg->details__descriptor.copy = MACH_MSG_VIRTUAL_COPY;
    msg->details__descriptor.address = (void *) __builtin_offsetof(IOService__ClaimSystemWakeEvent_Msg_Content, details);
    requestContent.details = details;

    __builtin_memcpy(msg->content, &requestContent, sizeof(requestContent));
    IORPC rpc = { .message = &buf.msg.mach, .reply = &buf.rpl.rpl.mach, .sendSize = sizeof(buf.msg), .replySize = sizeof(buf.rpl) };
    if (supermethod) ret = supermethod((OSObject *)this, rpc);
    else             ret = ((OSObject *)this)->Invoke(rpc);

    if (kIOReturnSuccess == ret) {
        XnuWireView view = {};
        if (!xnu_wire_read(rpl, sizeof(buf.rpl), true, nullptr, 0, view) ||
            view.descriptorCount != 0 || view.wireSize != sizeof(*rpl) ||
            view.contentOffset != __builtin_offsetof(IOService__ClaimSystemWakeEvent_Rpl_With_Content, content))
            return kIOReturnIPCError;
        __builtin_memcpy(&replyContent, rpl->content, sizeof(replyContent));
    }
    if (kIOReturnSuccess == ret)
    do {
        {
            if (rpl->mach.msgh.msgh_size                  != sizeof(*rpl)) { ret = kIOReturnIPCError; break; };
            if (replyContent.__hdr.msgid                  != IOService__ClaimSystemWakeEvent_ID) { ret = kIOReturnIPCError; break; };
            if (rpl->mach.msgh_body.msgh_descriptor_count != 0) { ret = kIOReturnIPCError; break; };
            if (IOService__ClaimSystemWakeEvent_Rpl_ObjRefs   != replyContent.__hdr.objectRefs) { ret = kIOReturnIPCError; break; };
        }
    }
    while (false);
    if (kIOReturnSuccess == ret)
    {
    }


    return (ret);
}

kern_return_t
IOService::UserSetProperties(
        OSContainer * properties,
        OSDispatchMethod supermethod)
{
    kern_return_t ret;
    union
    {
        IOService_UserSetProperties_Msg_With_Content msg;
        struct
        {
            IOService_UserSetProperties_Rpl_With_Content rpl;
            mach_msg_max_trailer_t trailer;
        } rpl;
    } buf;
    struct IOService_UserSetProperties_Msg_With_Content * msg = &buf.msg;
    struct IOService_UserSetProperties_Rpl_With_Content * rpl = &buf.rpl.rpl;

    IOService_UserSetProperties_Msg_Content requestContent = {};
    IOService_UserSetProperties_Rpl_Content replyContent = {};
    memset(msg, 0, sizeof(*msg));
    msg->mach.msgh.msgh_id   = kIORPCVersion190615;
    msg->mach.msgh.msgh_size = sizeof(*msg);
    requestContent.__hdr.flags = 0*kIORPCMessageOneway
                             | 0*kIORPCMessageSimpleReply
                             | 0*kIORPCMessageLocalHost
                             | 0*kIORPCMessageOnqueue;
    requestContent.__hdr.msgid = IOService_UserSetProperties_ID;
    requestContent.__object = (OSObjectRef) this;
    requestContent.__hdr.objectRefs = IOService_UserSetProperties_Msg_ObjRefs;
    msg->mach.msgh_body.msgh_descriptor_count = 2;

    msg->__object__descriptor.type = MACH_MSG_PORT_DESCRIPTOR;

    msg->properties__descriptor.type = MACH_MSG_OOL_DESCRIPTOR;
    msg->properties__descriptor.copy = MACH_MSG_VIRTUAL_COPY;
    msg->properties__descriptor.address = (void *) __builtin_offsetof(IOService_UserSetProperties_Msg_Content, properties);
    requestContent.properties = properties;

    __builtin_memcpy(msg->content, &requestContent, sizeof(requestContent));
    IORPC rpc = { .message = &buf.msg.mach, .reply = &buf.rpl.rpl.mach, .sendSize = sizeof(buf.msg), .replySize = sizeof(buf.rpl) };
    if (supermethod) ret = supermethod((OSObject *)this, rpc);
    else             ret = ((OSObject *)this)->Invoke(rpc);

    if (kIOReturnSuccess == ret) {
        XnuWireView view = {};
        if (!xnu_wire_read(rpl, sizeof(buf.rpl), true, nullptr, 0, view) ||
            view.descriptorCount != 0 || view.wireSize != sizeof(*rpl) ||
            view.contentOffset != __builtin_offsetof(IOService_UserSetProperties_Rpl_With_Content, content))
            return kIOReturnIPCError;
        __builtin_memcpy(&replyContent, rpl->content, sizeof(replyContent));
    }
    if (kIOReturnSuccess == ret)
    do {
        {
            if (rpl->mach.msgh.msgh_size                  != sizeof(*rpl)) { ret = kIOReturnIPCError; break; };
            if (replyContent.__hdr.msgid                  != IOService_UserSetProperties_ID) { ret = kIOReturnIPCError; break; };
            if (rpl->mach.msgh_body.msgh_descriptor_count != 0) { ret = kIOReturnIPCError; break; };
            if (IOService_UserSetProperties_Rpl_ObjRefs   != replyContent.__hdr.objectRefs) { ret = kIOReturnIPCError; break; };
        }
    }
    while (false);
    if (kIOReturnSuccess == ret)
    {
    }


    return (ret);
}

kern_return_t
IOService::RemoveProperty(
        OSString * propertyName,
        OSDispatchMethod supermethod)
{
    kern_return_t ret;
    union
    {
        IOService_RemoveProperty_Msg_With_Content msg;
        struct
        {
            IOService_RemoveProperty_Rpl_With_Content rpl;
            mach_msg_max_trailer_t trailer;
        } rpl;
    } buf;
    struct IOService_RemoveProperty_Msg_With_Content * msg = &buf.msg;
    struct IOService_RemoveProperty_Rpl_With_Content * rpl = &buf.rpl.rpl;

    IOService_RemoveProperty_Msg_Content requestContent = {};
    IOService_RemoveProperty_Rpl_Content replyContent = {};
    memset(msg, 0, sizeof(*msg));
    msg->mach.msgh.msgh_id   = kIORPCVersion190615;
    msg->mach.msgh.msgh_size = sizeof(*msg);
    requestContent.__hdr.flags = 0*kIORPCMessageOneway
                             | 0*kIORPCMessageSimpleReply
                             | 0*kIORPCMessageLocalHost
                             | 0*kIORPCMessageOnqueue;
    requestContent.__hdr.msgid = IOService_RemoveProperty_ID;
    requestContent.__object = (OSObjectRef) this;
    requestContent.__hdr.objectRefs = IOService_RemoveProperty_Msg_ObjRefs;
    msg->mach.msgh_body.msgh_descriptor_count = 2;

    msg->__object__descriptor.type = MACH_MSG_PORT_DESCRIPTOR;

    msg->propertyName__descriptor.type = MACH_MSG_OOL_DESCRIPTOR;
    msg->propertyName__descriptor.copy = MACH_MSG_VIRTUAL_COPY;
    msg->propertyName__descriptor.address = (void *) __builtin_offsetof(IOService_RemoveProperty_Msg_Content, propertyName);
    requestContent.propertyName = propertyName;

    __builtin_memcpy(msg->content, &requestContent, sizeof(requestContent));
    IORPC rpc = { .message = &buf.msg.mach, .reply = &buf.rpl.rpl.mach, .sendSize = sizeof(buf.msg), .replySize = sizeof(buf.rpl) };
    if (supermethod) ret = supermethod((OSObject *)this, rpc);
    else             ret = ((OSObject *)this)->Invoke(rpc);

    if (kIOReturnSuccess == ret) {
        XnuWireView view = {};
        if (!xnu_wire_read(rpl, sizeof(buf.rpl), true, nullptr, 0, view) ||
            view.descriptorCount != 0 || view.wireSize != sizeof(*rpl) ||
            view.contentOffset != __builtin_offsetof(IOService_RemoveProperty_Rpl_With_Content, content))
            return kIOReturnIPCError;
        __builtin_memcpy(&replyContent, rpl->content, sizeof(replyContent));
    }
    if (kIOReturnSuccess == ret)
    do {
        {
            if (rpl->mach.msgh.msgh_size                  != sizeof(*rpl)) { ret = kIOReturnIPCError; break; };
            if (replyContent.__hdr.msgid                  != IOService_RemoveProperty_ID) { ret = kIOReturnIPCError; break; };
            if (rpl->mach.msgh_body.msgh_descriptor_count != 0) { ret = kIOReturnIPCError; break; };
            if (IOService_RemoveProperty_Rpl_ObjRefs   != replyContent.__hdr.objectRefs) { ret = kIOReturnIPCError; break; };
        }
    }
    while (false);
    if (kIOReturnSuccess == ret)
    {
    }


    return (ret);
}

kern_return_t
IOService::CopySystemStateNotificationService(
        IOService ** service,
        OSDispatchMethod supermethod)
{
    kern_return_t ret;
    union
    {
        IOService_CopySystemStateNotificationService_Msg_With_Content msg;
        struct
        {
            IOService_CopySystemStateNotificationService_Rpl_With_Content rpl;
            mach_msg_max_trailer_t trailer;
        } rpl;
    } buf;
    struct IOService_CopySystemStateNotificationService_Msg_With_Content * msg = &buf.msg;
    struct IOService_CopySystemStateNotificationService_Rpl_With_Content * rpl = &buf.rpl.rpl;

    IOService_CopySystemStateNotificationService_Msg_Content requestContent = {};
    IOService_CopySystemStateNotificationService_Rpl_Content replyContent = {};
    memset(msg, 0, sizeof(*msg));
    msg->mach.msgh.msgh_id   = kIORPCVersion190615;
    msg->mach.msgh.msgh_size = sizeof(*msg);
    requestContent.__hdr.flags = 0*kIORPCMessageOneway
                             | 0*kIORPCMessageSimpleReply
                             | 0*kIORPCMessageLocalHost
                             | 0*kIORPCMessageOnqueue;
    requestContent.__hdr.msgid = IOService_CopySystemStateNotificationService_ID;
    requestContent.__object = (OSObjectRef) this;
    requestContent.__hdr.objectRefs = IOService_CopySystemStateNotificationService_Msg_ObjRefs;
    msg->mach.msgh_body.msgh_descriptor_count = 1;

    msg->__object__descriptor.type = MACH_MSG_PORT_DESCRIPTOR;

    if (!service) return kIOReturnBadArgument;
    __builtin_memcpy(msg->content, &requestContent, sizeof(requestContent));
    IORPC rpc = { .message = &buf.msg.mach, .reply = &buf.rpl.rpl.mach, .sendSize = sizeof(buf.msg), .replySize = sizeof(buf.rpl) };
    if (supermethod) ret = supermethod((OSObject *)this, rpc);
    else             ret = ((OSObject *)this)->Invoke(rpc);

    if (kIOReturnSuccess == ret) {
        XnuWireView view = {};
        const unsigned char replyTypes[] = {MACH_MSG_PORT_DESCRIPTOR};
        if (!xnu_wire_read(rpl, sizeof(buf.rpl), true, replyTypes, 1, view) ||
            view.descriptorCount != 1 || view.wireSize != sizeof(*rpl) ||
            view.contentOffset != __builtin_offsetof(IOService_CopySystemStateNotificationService_Rpl_With_Content, content))
            return kIOReturnIPCError;
        __builtin_memcpy(&replyContent, rpl->content, sizeof(replyContent));
    }
    if (kIOReturnSuccess == ret)
    do {
        {
            if (rpl->mach.msgh.msgh_size                  != sizeof(*rpl)) { ret = kIOReturnIPCError; break; };
            if (replyContent.__hdr.msgid                  != IOService_CopySystemStateNotificationService_ID) { ret = kIOReturnIPCError; break; };
            if (rpl->mach.msgh_body.msgh_descriptor_count != 1) { ret = kIOReturnIPCError; break; };
            if (IOService_CopySystemStateNotificationService_Rpl_ObjRefs   != replyContent.__hdr.objectRefs) { ret = kIOReturnIPCError; break; };
        }
    }
    while (false);
    if (kIOReturnSuccess == ret)
    {
        *service = OSDynamicCast(IOService, (OSObject *) replyContent.service);
        if (replyContent.service && !*service) ret = kIOReturnBadArgument;
    }


    return (ret);
}

kern_return_t
IOService::StateNotificationItemCreate(
        OSString * itemName,
        OSDictionary * schema,
        OSDispatchMethod supermethod)
{
    kern_return_t ret;
    union
    {
        IOService_StateNotificationItemCreate_Msg_With_Content msg;
        struct
        {
            IOService_StateNotificationItemCreate_Rpl_With_Content rpl;
            mach_msg_max_trailer_t trailer;
        } rpl;
    } buf;
    struct IOService_StateNotificationItemCreate_Msg_With_Content * msg = &buf.msg;
    struct IOService_StateNotificationItemCreate_Rpl_With_Content * rpl = &buf.rpl.rpl;

    IOService_StateNotificationItemCreate_Msg_Content requestContent = {};
    IOService_StateNotificationItemCreate_Rpl_Content replyContent = {};
    memset(msg, 0, sizeof(*msg));
    msg->mach.msgh.msgh_id   = kIORPCVersion190615;
    msg->mach.msgh.msgh_size = sizeof(*msg);
    requestContent.__hdr.flags = 0*kIORPCMessageOneway
                             | 0*kIORPCMessageSimpleReply
                             | 0*kIORPCMessageLocalHost
                             | 0*kIORPCMessageOnqueue;
    requestContent.__hdr.msgid = IOService_StateNotificationItemCreate_ID;
    requestContent.__object = (OSObjectRef) this;
    requestContent.__hdr.objectRefs = IOService_StateNotificationItemCreate_Msg_ObjRefs;
    msg->mach.msgh_body.msgh_descriptor_count = 3;

    msg->__object__descriptor.type = MACH_MSG_PORT_DESCRIPTOR;

    msg->itemName__descriptor.type = MACH_MSG_OOL_DESCRIPTOR;
    msg->itemName__descriptor.copy = MACH_MSG_VIRTUAL_COPY;
    msg->itemName__descriptor.address = (void *) __builtin_offsetof(IOService_StateNotificationItemCreate_Msg_Content, itemName);
    requestContent.itemName = itemName;

    msg->schema__descriptor.type = MACH_MSG_OOL_DESCRIPTOR;
    msg->schema__descriptor.copy = MACH_MSG_VIRTUAL_COPY;
    msg->schema__descriptor.address = (void *) __builtin_offsetof(IOService_StateNotificationItemCreate_Msg_Content, schema);
    requestContent.schema = schema;

    __builtin_memcpy(msg->content, &requestContent, sizeof(requestContent));
    IORPC rpc = { .message = &buf.msg.mach, .reply = &buf.rpl.rpl.mach, .sendSize = sizeof(buf.msg), .replySize = sizeof(buf.rpl) };
    if (supermethod) ret = supermethod((OSObject *)this, rpc);
    else             ret = ((OSObject *)this)->Invoke(rpc);

    if (kIOReturnSuccess == ret) {
        XnuWireView view = {};
        if (!xnu_wire_read(rpl, sizeof(buf.rpl), true, nullptr, 0, view) ||
            view.descriptorCount != 0 || view.wireSize != sizeof(*rpl) ||
            view.contentOffset != __builtin_offsetof(IOService_StateNotificationItemCreate_Rpl_With_Content, content))
            return kIOReturnIPCError;
        __builtin_memcpy(&replyContent, rpl->content, sizeof(replyContent));
    }
    if (kIOReturnSuccess == ret)
    do {
        {
            if (rpl->mach.msgh.msgh_size                  != sizeof(*rpl)) { ret = kIOReturnIPCError; break; };
            if (replyContent.__hdr.msgid                  != IOService_StateNotificationItemCreate_ID) { ret = kIOReturnIPCError; break; };
            if (rpl->mach.msgh_body.msgh_descriptor_count != 0) { ret = kIOReturnIPCError; break; };
            if (IOService_StateNotificationItemCreate_Rpl_ObjRefs   != replyContent.__hdr.objectRefs) { ret = kIOReturnIPCError; break; };
        }
    }
    while (false);
    if (kIOReturnSuccess == ret)
    {
    }


    return (ret);
}

kern_return_t
IOService::StateNotificationItemSet(
        OSString * itemName,
        OSDictionary * value,
        OSDispatchMethod supermethod)
{
    kern_return_t ret;
    union
    {
        IOService_StateNotificationItemSet_Msg_With_Content msg;
        struct
        {
            IOService_StateNotificationItemSet_Rpl_With_Content rpl;
            mach_msg_max_trailer_t trailer;
        } rpl;
    } buf;
    struct IOService_StateNotificationItemSet_Msg_With_Content * msg = &buf.msg;
    struct IOService_StateNotificationItemSet_Rpl_With_Content * rpl = &buf.rpl.rpl;

    IOService_StateNotificationItemSet_Msg_Content requestContent = {};
    IOService_StateNotificationItemSet_Rpl_Content replyContent = {};
    memset(msg, 0, sizeof(*msg));
    msg->mach.msgh.msgh_id   = kIORPCVersion190615;
    msg->mach.msgh.msgh_size = sizeof(*msg);
    requestContent.__hdr.flags = 0*kIORPCMessageOneway
                             | 0*kIORPCMessageSimpleReply
                             | 0*kIORPCMessageLocalHost
                             | 0*kIORPCMessageOnqueue;
    requestContent.__hdr.msgid = IOService_StateNotificationItemSet_ID;
    requestContent.__object = (OSObjectRef) this;
    requestContent.__hdr.objectRefs = IOService_StateNotificationItemSet_Msg_ObjRefs;
    msg->mach.msgh_body.msgh_descriptor_count = 3;

    msg->__object__descriptor.type = MACH_MSG_PORT_DESCRIPTOR;

    msg->itemName__descriptor.type = MACH_MSG_OOL_DESCRIPTOR;
    msg->itemName__descriptor.copy = MACH_MSG_VIRTUAL_COPY;
    msg->itemName__descriptor.address = (void *) __builtin_offsetof(IOService_StateNotificationItemSet_Msg_Content, itemName);
    requestContent.itemName = itemName;

    msg->value__descriptor.type = MACH_MSG_OOL_DESCRIPTOR;
    msg->value__descriptor.copy = MACH_MSG_VIRTUAL_COPY;
    msg->value__descriptor.address = (void *) __builtin_offsetof(IOService_StateNotificationItemSet_Msg_Content, value);
    requestContent.value = value;

    __builtin_memcpy(msg->content, &requestContent, sizeof(requestContent));
    IORPC rpc = { .message = &buf.msg.mach, .reply = &buf.rpl.rpl.mach, .sendSize = sizeof(buf.msg), .replySize = sizeof(buf.rpl) };
    if (supermethod) ret = supermethod((OSObject *)this, rpc);
    else             ret = ((OSObject *)this)->Invoke(rpc);

    if (kIOReturnSuccess == ret) {
        XnuWireView view = {};
        if (!xnu_wire_read(rpl, sizeof(buf.rpl), true, nullptr, 0, view) ||
            view.descriptorCount != 0 || view.wireSize != sizeof(*rpl) ||
            view.contentOffset != __builtin_offsetof(IOService_StateNotificationItemSet_Rpl_With_Content, content))
            return kIOReturnIPCError;
        __builtin_memcpy(&replyContent, rpl->content, sizeof(replyContent));
    }
    if (kIOReturnSuccess == ret)
    do {
        {
            if (rpl->mach.msgh.msgh_size                  != sizeof(*rpl)) { ret = kIOReturnIPCError; break; };
            if (replyContent.__hdr.msgid                  != IOService_StateNotificationItemSet_ID) { ret = kIOReturnIPCError; break; };
            if (rpl->mach.msgh_body.msgh_descriptor_count != 0) { ret = kIOReturnIPCError; break; };
            if (IOService_StateNotificationItemSet_Rpl_ObjRefs   != replyContent.__hdr.objectRefs) { ret = kIOReturnIPCError; break; };
        }
    }
    while (false);
    if (kIOReturnSuccess == ret)
    {
    }


    return (ret);
}

kern_return_t
IOService::StateNotificationItemCopy(
        OSString * itemName,
        OSDictionary ** value,
        OSDispatchMethod supermethod)
{
    kern_return_t ret;
    union
    {
        IOService_StateNotificationItemCopy_Msg_With_Content msg;
        struct
        {
            IOService_StateNotificationItemCopy_Rpl_With_Content rpl;
            mach_msg_max_trailer_t trailer;
        } rpl;
    } buf;
    struct IOService_StateNotificationItemCopy_Msg_With_Content * msg = &buf.msg;
    struct IOService_StateNotificationItemCopy_Rpl_With_Content * rpl = &buf.rpl.rpl;

    IOService_StateNotificationItemCopy_Msg_Content requestContent = {};
    IOService_StateNotificationItemCopy_Rpl_Content replyContent = {};
    memset(msg, 0, sizeof(*msg));
    msg->mach.msgh.msgh_id   = kIORPCVersion190615;
    msg->mach.msgh.msgh_size = sizeof(*msg);
    requestContent.__hdr.flags = 0*kIORPCMessageOneway
                             | 0*kIORPCMessageSimpleReply
                             | 0*kIORPCMessageLocalHost
                             | 0*kIORPCMessageOnqueue;
    requestContent.__hdr.msgid = IOService_StateNotificationItemCopy_ID;
    requestContent.__object = (OSObjectRef) this;
    requestContent.__hdr.objectRefs = IOService_StateNotificationItemCopy_Msg_ObjRefs;
    msg->mach.msgh_body.msgh_descriptor_count = 2;

    msg->__object__descriptor.type = MACH_MSG_PORT_DESCRIPTOR;

    msg->itemName__descriptor.type = MACH_MSG_OOL_DESCRIPTOR;
    msg->itemName__descriptor.copy = MACH_MSG_VIRTUAL_COPY;
    msg->itemName__descriptor.address = (void *) __builtin_offsetof(IOService_StateNotificationItemCopy_Msg_Content, itemName);
    requestContent.itemName = itemName;

    if (!value) return kIOReturnBadArgument;
    __builtin_memcpy(msg->content, &requestContent, sizeof(requestContent));
    IORPC rpc = { .message = &buf.msg.mach, .reply = &buf.rpl.rpl.mach, .sendSize = sizeof(buf.msg), .replySize = sizeof(buf.rpl) };
    if (supermethod) ret = supermethod((OSObject *)this, rpc);
    else             ret = ((OSObject *)this)->Invoke(rpc);

    if (kIOReturnSuccess == ret) {
        XnuWireView view = {};
        const unsigned char replyTypes[] = {MACH_MSG_OOL_DESCRIPTOR};
        if (!xnu_wire_read(rpl, sizeof(buf.rpl), true, replyTypes, 1, view) ||
            view.descriptorCount != 1 || view.wireSize != sizeof(*rpl) ||
            view.contentOffset != __builtin_offsetof(IOService_StateNotificationItemCopy_Rpl_With_Content, content))
            return kIOReturnIPCError;
        __builtin_memcpy(&replyContent, rpl->content, sizeof(replyContent));
    }
    if (kIOReturnSuccess == ret)
    do {
        {
            if (rpl->mach.msgh.msgh_size                  != sizeof(*rpl)) { ret = kIOReturnIPCError; break; };
            if (replyContent.__hdr.msgid                  != IOService_StateNotificationItemCopy_ID) { ret = kIOReturnIPCError; break; };
            if (rpl->mach.msgh_body.msgh_descriptor_count != 1) { ret = kIOReturnIPCError; break; };
            if (IOService_StateNotificationItemCopy_Rpl_ObjRefs   != replyContent.__hdr.objectRefs) { ret = kIOReturnIPCError; break; };
        }
    }
    while (false);
    if (kIOReturnSuccess == ret)
    {
        *value = OSDynamicCast(OSDictionary, (OSObject *) replyContent.value);
        if (replyContent.value && !*value) ret = kIOReturnBadArgument;
    }


    return (ret);
}

void
IOService::Stop_async(
        IOService * provider,
        OSDispatchMethod supermethod)
{
    kern_return_t ret;
    union
    {
        IOService_Stop_async_Msg_With_Content msg;
    } buf;
    struct IOService_Stop_async_Msg_With_Content * msg = &buf.msg;

    IOService_Stop_async_Msg_Content requestContent = {};
    memset(msg, 0, sizeof(*msg));
    msg->mach.msgh.msgh_id   = kIORPCVersion190615;
    msg->mach.msgh.msgh_size = sizeof(*msg);
    requestContent.__hdr.flags = 1*kIORPCMessageOneway
                             | 1*kIORPCMessageSimpleReply
                             | 0*kIORPCMessageLocalHost
                             | 0*kIORPCMessageOnqueue;
    requestContent.__hdr.msgid = IOService_Stop_async_ID;
    requestContent.__object = (OSObjectRef) this;
    requestContent.__hdr.objectRefs = IOService_Stop_async_Msg_ObjRefs;
    msg->mach.msgh_body.msgh_descriptor_count = 2;

    msg->__object__descriptor.type = MACH_MSG_PORT_DESCRIPTOR;

    msg->provider__descriptor.type = MACH_MSG_PORT_DESCRIPTOR;
    requestContent.provider = (OSObjectRef) provider;

    __builtin_memcpy(msg->content, &requestContent, sizeof(requestContent));
    IORPC rpc = { .message = &buf.msg.mach, .reply = NULL, .sendSize = sizeof(*msg), .replySize = 0 };
    if (supermethod) ret = supermethod((OSObject *)this, rpc);
    else             ret = ((OSObject *)this)->Invoke(rpc);

}

kern_return_t
IOService::_NewUserClient(
        uint32_t type,
        OSDictionary * entitlements,
        IOUserClient ** userClient,
        OSDispatchMethod supermethod)
{
    kern_return_t ret;
    union
    {
        IOService__NewUserClient_Msg_With_Content msg;
        struct
        {
            IOService__NewUserClient_Rpl_With_Content rpl;
            mach_msg_max_trailer_t trailer;
        } rpl;
    } buf;
    struct IOService__NewUserClient_Msg_With_Content * msg = &buf.msg;
    struct IOService__NewUserClient_Rpl_With_Content * rpl = &buf.rpl.rpl;

    IOService__NewUserClient_Msg_Content requestContent = {};
    IOService__NewUserClient_Rpl_Content replyContent = {};
    memset(msg, 0, sizeof(*msg));
    msg->mach.msgh.msgh_id   = kIORPCVersion190615;
    msg->mach.msgh.msgh_size = sizeof(*msg);
    requestContent.__hdr.flags = 0*kIORPCMessageOneway
                             | 0*kIORPCMessageSimpleReply
                             | 0*kIORPCMessageLocalHost
                             | 0*kIORPCMessageOnqueue;
    requestContent.__hdr.msgid = IOService__NewUserClient_ID;
    requestContent.__object = (OSObjectRef) this;
    requestContent.__hdr.objectRefs = IOService__NewUserClient_Msg_ObjRefs;
    msg->mach.msgh_body.msgh_descriptor_count = 2;

    msg->__object__descriptor.type = MACH_MSG_PORT_DESCRIPTOR;

    requestContent.type = type;

    msg->entitlements__descriptor.type = MACH_MSG_OOL_DESCRIPTOR;
    msg->entitlements__descriptor.copy = MACH_MSG_VIRTUAL_COPY;
    msg->entitlements__descriptor.address = (void *) __builtin_offsetof(IOService__NewUserClient_Msg_Content, entitlements);
    requestContent.entitlements = entitlements;

    if (!userClient) return kIOReturnBadArgument;
    __builtin_memcpy(msg->content, &requestContent, sizeof(requestContent));
    IORPC rpc = { .message = &buf.msg.mach, .reply = &buf.rpl.rpl.mach, .sendSize = sizeof(buf.msg), .replySize = sizeof(buf.rpl) };
    if (supermethod) ret = supermethod((OSObject *)this, rpc);
    else             ret = ((OSObject *)this)->Invoke(rpc);

    if (kIOReturnSuccess == ret) {
        XnuWireView view = {};
        const unsigned char replyTypes[] = {MACH_MSG_PORT_DESCRIPTOR};
        if (!xnu_wire_read(rpl, sizeof(buf.rpl), true, replyTypes, 1, view) ||
            view.descriptorCount != 1 || view.wireSize != sizeof(*rpl) ||
            view.contentOffset != __builtin_offsetof(IOService__NewUserClient_Rpl_With_Content, content))
            return kIOReturnIPCError;
        __builtin_memcpy(&replyContent, rpl->content, sizeof(replyContent));
    }
    if (kIOReturnSuccess == ret)
    do {
        {
            if (rpl->mach.msgh.msgh_size                  != sizeof(*rpl)) { ret = kIOReturnIPCError; break; };
            if (replyContent.__hdr.msgid                  != IOService__NewUserClient_ID) { ret = kIOReturnIPCError; break; };
            if (rpl->mach.msgh_body.msgh_descriptor_count != 1) { ret = kIOReturnIPCError; break; };
            if (IOService__NewUserClient_Rpl_ObjRefs   != replyContent.__hdr.objectRefs) { ret = kIOReturnIPCError; break; };
        }
    }
    while (false);
    if (kIOReturnSuccess == ret)
    {
        *userClient = OSDynamicCast(IOUserClient, (OSObject *) replyContent.userClient);
        if (replyContent.userClient && !*userClient) ret = kIOReturnBadArgument;
    }


    return (ret);
}

kern_return_t
IOService::Start_Invoke(const IORPC _rpc,
        OSMetaClassBase * target,
        Start_Handler func)
{
    const IORPC &rpc = _rpc;
    const unsigned char requestTypes[] = {MACH_MSG_PORT_DESCRIPTOR, MACH_MSG_PORT_DESCRIPTOR};
    XnuWireView view = {};
    if (!target || !func || !rpc.message || (reinterpret_cast<uintptr_t>(rpc.message) % 4) ||
        !rpc.reply || (reinterpret_cast<uintptr_t>(rpc.reply) % 4) ||
        rpc.replySize < sizeof(IOService_Start_Rpl_With_Content) ||
        !xnu_wire_read(rpc.message, rpc.sendSize, false, requestTypes, 2, view) ||
        view.wireSize < sizeof(IOService_Start_Msg_With_Content) ||
        view.contentOffset != __builtin_offsetof(IOService_Start_Msg_With_Content, content) ||
        view.header.objectRefs != IOService_Start_Msg_ObjRefs ||
        view.header.msgid != IOService_Start_ID || (view.header.flags & kIORPCMessageOneway))
        return kIOReturnIPCError;
    const auto *message = reinterpret_cast<const IOService_Start_Msg_With_Content *>(rpc.message);
    IOService_Start_Msg_Content requestContent;
    __builtin_memcpy(&requestContent, message->content, sizeof(requestContent));
    auto *reply = reinterpret_cast<IOService_Start_Rpl_With_Content *>(rpc.reply);
    IOService_Start_Rpl_Content replyContent = {};
    kern_return_t ret;
    IOService * provider;
    provider = OSDynamicCast(IOService, (OSObject *) MESSAGE_CONTENT(provider));
    if (!provider && MESSAGE_CONTENT(provider)) return (kIOReturnBadArgument);

    ret = (*func)(target,
        provider);

    if (kIOReturnSuccess != ret) return (ret);

    replyContent.__hdr.msgid = IOService_Start_ID;
    replyContent.__hdr.flags = kIORPCMessageOneway;
    reply->mach.msgh.msgh_id   = kIORPCVersion190615Reply;
    reply->mach.msgh.msgh_size = sizeof(*reply);
    reply->mach.msgh_body.msgh_descriptor_count = 0;
    replyContent.__hdr.objectRefs = IOService_Start_Rpl_ObjRefs;

    __builtin_memcpy(reply->content, &replyContent, sizeof(replyContent));
    return (ret);
}

kern_return_t
IOService::Stop_Invoke(const IORPC _rpc,
        OSMetaClassBase * target,
        Stop_Handler func)
{
    const IORPC &rpc = _rpc;
    const unsigned char requestTypes[] = {MACH_MSG_PORT_DESCRIPTOR, MACH_MSG_PORT_DESCRIPTOR};
    XnuWireView view = {};
    if (!target || !func || !rpc.message || (reinterpret_cast<uintptr_t>(rpc.message) % 4) ||
        !rpc.reply || (reinterpret_cast<uintptr_t>(rpc.reply) % 4) ||
        rpc.replySize < sizeof(IOService_Stop_Rpl_With_Content) ||
        !xnu_wire_read(rpc.message, rpc.sendSize, false, requestTypes, 2, view) ||
        view.wireSize < sizeof(IOService_Stop_Msg_With_Content) ||
        view.contentOffset != __builtin_offsetof(IOService_Stop_Msg_With_Content, content) ||
        view.header.objectRefs != IOService_Stop_Msg_ObjRefs ||
        view.header.msgid != IOService_Stop_ID || (view.header.flags & kIORPCMessageOneway))
        return kIOReturnIPCError;
    const auto *message = reinterpret_cast<const IOService_Stop_Msg_With_Content *>(rpc.message);
    IOService_Stop_Msg_Content requestContent;
    __builtin_memcpy(&requestContent, message->content, sizeof(requestContent));
    auto *reply = reinterpret_cast<IOService_Stop_Rpl_With_Content *>(rpc.reply);
    IOService_Stop_Rpl_Content replyContent = {};
    kern_return_t ret;
    IOService * provider;
    provider = OSDynamicCast(IOService, (OSObject *) MESSAGE_CONTENT(provider));
    if (!provider && MESSAGE_CONTENT(provider)) return (kIOReturnBadArgument);

    ret = (*func)(target,
        provider);

    if (kIOReturnSuccess != ret) return (ret);

    replyContent.__hdr.msgid = IOService_Stop_ID;
    replyContent.__hdr.flags = kIORPCMessageOneway;
    reply->mach.msgh.msgh_id   = kIORPCVersion190615Reply;
    reply->mach.msgh.msgh_size = sizeof(*reply);
    reply->mach.msgh_body.msgh_descriptor_count = 0;
    replyContent.__hdr.objectRefs = IOService_Stop_Rpl_ObjRefs;

    __builtin_memcpy(reply->content, &replyContent, sizeof(replyContent));
    return (ret);
}

kern_return_t
IOService::ClientCrashed_Invoke(const IORPC _rpc,
        OSMetaClassBase * target,
        ClientCrashed_Handler func)
{
    const IORPC &rpc = _rpc;
    const unsigned char requestTypes[] = {MACH_MSG_PORT_DESCRIPTOR, MACH_MSG_PORT_DESCRIPTOR};
    XnuWireView view = {};
    if (!target || !func || !rpc.message || (reinterpret_cast<uintptr_t>(rpc.message) % 4) ||
        !rpc.reply || (reinterpret_cast<uintptr_t>(rpc.reply) % 4) ||
        rpc.replySize < sizeof(IOService_ClientCrashed_Rpl_With_Content) ||
        !xnu_wire_read(rpc.message, rpc.sendSize, false, requestTypes, 2, view) ||
        view.wireSize < sizeof(IOService_ClientCrashed_Msg_With_Content) ||
        view.contentOffset != __builtin_offsetof(IOService_ClientCrashed_Msg_With_Content, content) ||
        view.header.objectRefs != IOService_ClientCrashed_Msg_ObjRefs ||
        view.header.msgid != IOService_ClientCrashed_ID || (view.header.flags & kIORPCMessageOneway))
        return kIOReturnIPCError;
    const auto *message = reinterpret_cast<const IOService_ClientCrashed_Msg_With_Content *>(rpc.message);
    IOService_ClientCrashed_Msg_Content requestContent;
    __builtin_memcpy(&requestContent, message->content, sizeof(requestContent));
    auto *reply = reinterpret_cast<IOService_ClientCrashed_Rpl_With_Content *>(rpc.reply);
    IOService_ClientCrashed_Rpl_Content replyContent = {};
    kern_return_t ret;
    IOService * client;
    client = OSDynamicCast(IOService, (OSObject *) MESSAGE_CONTENT(client));
    if (!client && MESSAGE_CONTENT(client)) return (kIOReturnBadArgument);

    ret = (*func)(target,
        client,
        MESSAGE_CONTENT(options));

    if (kIOReturnSuccess != ret) return (ret);

    replyContent.__hdr.msgid = IOService_ClientCrashed_ID;
    replyContent.__hdr.flags = kIORPCMessageOneway;
    reply->mach.msgh.msgh_id   = kIORPCVersion190615Reply;
    reply->mach.msgh.msgh_size = sizeof(*reply);
    reply->mach.msgh_body.msgh_descriptor_count = 0;
    replyContent.__hdr.objectRefs = IOService_ClientCrashed_Rpl_ObjRefs;

    __builtin_memcpy(reply->content, &replyContent, sizeof(replyContent));
    return (ret);
}

kern_return_t
IOService::GetRegistryEntryID_Invoke(const IORPC _rpc,
        OSMetaClassBase * target,
        GetRegistryEntryID_Handler func)
{
    const IORPC &rpc = _rpc;
    const unsigned char requestTypes[] = {MACH_MSG_PORT_DESCRIPTOR};
    XnuWireView view = {};
    if (!target || !func || !rpc.message || (reinterpret_cast<uintptr_t>(rpc.message) % 4) ||
        !rpc.reply || (reinterpret_cast<uintptr_t>(rpc.reply) % 4) ||
        rpc.replySize < sizeof(IOService_GetRegistryEntryID_Rpl_With_Content) ||
        !xnu_wire_read(rpc.message, rpc.sendSize, false, requestTypes, 1, view) ||
        view.wireSize < sizeof(IOService_GetRegistryEntryID_Msg_With_Content) ||
        view.contentOffset != __builtin_offsetof(IOService_GetRegistryEntryID_Msg_With_Content, content) ||
        view.header.objectRefs != IOService_GetRegistryEntryID_Msg_ObjRefs ||
        view.header.msgid != IOService_GetRegistryEntryID_ID || (view.header.flags & kIORPCMessageOneway))
        return kIOReturnIPCError;
    auto *reply = reinterpret_cast<IOService_GetRegistryEntryID_Rpl_With_Content *>(rpc.reply);
    IOService_GetRegistryEntryID_Rpl_Content replyContent = {};
    kern_return_t ret;


    ret = (*func)(target,
        &replyContent.registryEntryID);

    if (kIOReturnSuccess != ret) return (ret);

    replyContent.__hdr.msgid = IOService_GetRegistryEntryID_ID;
    replyContent.__hdr.flags = kIORPCMessageOneway;
    reply->mach.msgh.msgh_id   = kIORPCVersion190615Reply;
    reply->mach.msgh.msgh_size = sizeof(*reply);
    reply->mach.msgh_body.msgh_descriptor_count = 0;
    replyContent.__hdr.objectRefs = IOService_GetRegistryEntryID_Rpl_ObjRefs;

    __builtin_memcpy(reply->content, &replyContent, sizeof(replyContent));
    return (ret);
}

kern_return_t
IOService::SetName_Invoke(const IORPC _rpc,
        OSMetaClassBase * target,
        SetName_Handler func)
{
    const IORPC &rpc = _rpc;
    const unsigned char requestTypes[] = {MACH_MSG_PORT_DESCRIPTOR};
    XnuWireView view = {};
    if (!target || !func || !rpc.message || (reinterpret_cast<uintptr_t>(rpc.message) % 4) ||
        !rpc.reply || (reinterpret_cast<uintptr_t>(rpc.reply) % 4) ||
        rpc.replySize < sizeof(IOService_SetName_Rpl_With_Content) ||
        !xnu_wire_read(rpc.message, rpc.sendSize, false, requestTypes, 1, view) ||
        view.wireSize < sizeof(IOService_SetName_Msg_With_Content) ||
        view.contentOffset != __builtin_offsetof(IOService_SetName_Msg_With_Content, content) ||
        view.header.objectRefs != IOService_SetName_Msg_ObjRefs ||
        view.header.msgid != IOService_SetName_ID || (view.header.flags & kIORPCMessageOneway))
        return kIOReturnIPCError;
    const auto *message = reinterpret_cast<const IOService_SetName_Msg_With_Content *>(rpc.message);
    IOService_SetName_Msg_Content requestContent;
    __builtin_memcpy(&requestContent, message->content, sizeof(requestContent));
    auto *reply = reinterpret_cast<IOService_SetName_Rpl_With_Content *>(rpc.reply);
    IOService_SetName_Rpl_Content replyContent = {};
    kern_return_t ret;

    if (strnlen(&MESSAGE_CONTENT(__name[0]), sizeof(MESSAGE_CONTENT(__name))) >= sizeof(MESSAGE_CONTENT(__name))) return kIOReturnBadArgument;

    ret = (*func)(target,
        &MESSAGE_CONTENT(__name[0]));

    if (kIOReturnSuccess != ret) return (ret);

    replyContent.__hdr.msgid = IOService_SetName_ID;
    replyContent.__hdr.flags = kIORPCMessageOneway;
    reply->mach.msgh.msgh_id   = kIORPCVersion190615Reply;
    reply->mach.msgh.msgh_size = sizeof(*reply);
    reply->mach.msgh_body.msgh_descriptor_count = 0;
    replyContent.__hdr.objectRefs = IOService_SetName_Rpl_ObjRefs;

    __builtin_memcpy(reply->content, &replyContent, sizeof(replyContent));
    return (ret);
}

kern_return_t
IOService::RegisterService_Invoke(const IORPC _rpc,
        OSMetaClassBase * target,
        RegisterService_Handler func)
{
    const IORPC &rpc = _rpc;
    const unsigned char requestTypes[] = {MACH_MSG_PORT_DESCRIPTOR};
    XnuWireView view = {};
    if (!target || !func || !rpc.message || (reinterpret_cast<uintptr_t>(rpc.message) % 4) ||
        !rpc.reply || (reinterpret_cast<uintptr_t>(rpc.reply) % 4) ||
        rpc.replySize < sizeof(IOService_RegisterService_Rpl_With_Content) ||
        !xnu_wire_read(rpc.message, rpc.sendSize, false, requestTypes, 1, view) ||
        view.wireSize < sizeof(IOService_RegisterService_Msg_With_Content) ||
        view.contentOffset != __builtin_offsetof(IOService_RegisterService_Msg_With_Content, content) ||
        view.header.objectRefs != IOService_RegisterService_Msg_ObjRefs ||
        view.header.msgid != IOService_RegisterService_ID || (view.header.flags & kIORPCMessageOneway))
        return kIOReturnIPCError;
    auto *reply = reinterpret_cast<IOService_RegisterService_Rpl_With_Content *>(rpc.reply);
    IOService_RegisterService_Rpl_Content replyContent = {};
    kern_return_t ret;


    ret = (*func)(target);

    if (kIOReturnSuccess != ret) return (ret);

    replyContent.__hdr.msgid = IOService_RegisterService_ID;
    replyContent.__hdr.flags = kIORPCMessageOneway;
    reply->mach.msgh.msgh_id   = kIORPCVersion190615Reply;
    reply->mach.msgh.msgh_size = sizeof(*reply);
    reply->mach.msgh_body.msgh_descriptor_count = 0;
    replyContent.__hdr.objectRefs = IOService_RegisterService_Rpl_ObjRefs;

    __builtin_memcpy(reply->content, &replyContent, sizeof(replyContent));
    return (ret);
}

kern_return_t
IOService::CreateDefaultDispatchQueue_Invoke(const IORPC _rpc,
        OSMetaClassBase * target,
        CreateDefaultDispatchQueue_Handler func)
{
    const IORPC &rpc = _rpc;
    const unsigned char requestTypes[] = {MACH_MSG_PORT_DESCRIPTOR};
    XnuWireView view = {};
    if (!target || !func || !rpc.message || (reinterpret_cast<uintptr_t>(rpc.message) % 4) ||
        !rpc.reply || (reinterpret_cast<uintptr_t>(rpc.reply) % 4) ||
        rpc.replySize < sizeof(IOService_CreateDefaultDispatchQueue_Rpl_With_Content) ||
        !xnu_wire_read(rpc.message, rpc.sendSize, false, requestTypes, 1, view) ||
        view.wireSize < sizeof(IOService_CreateDefaultDispatchQueue_Msg_With_Content) ||
        view.contentOffset != __builtin_offsetof(IOService_CreateDefaultDispatchQueue_Msg_With_Content, content) ||
        view.header.objectRefs != IOService_CreateDefaultDispatchQueue_Msg_ObjRefs ||
        view.header.msgid != IOService_CreateDefaultDispatchQueue_ID || (view.header.flags & kIORPCMessageOneway))
        return kIOReturnIPCError;
    auto *reply = reinterpret_cast<IOService_CreateDefaultDispatchQueue_Rpl_With_Content *>(rpc.reply);
    IOService_CreateDefaultDispatchQueue_Rpl_Content replyContent = {};
    kern_return_t ret;


    IODispatchQueue *resultObject = nullptr;
    ret = (*func)(target,
        &resultObject);

    if (kIOReturnSuccess != ret) return (ret);

    replyContent.queue = (OSObjectRef) resultObject;
    replyContent.__hdr.msgid = IOService_CreateDefaultDispatchQueue_ID;
    replyContent.__hdr.flags = kIORPCMessageOneway;
    reply->mach.msgh.msgh_id   = kIORPCVersion190615Reply;
    reply->mach.msgh.msgh_size = sizeof(*reply);
    reply->mach.msgh_body.msgh_descriptor_count = 1;
    replyContent.__hdr.objectRefs = IOService_CreateDefaultDispatchQueue_Rpl_ObjRefs;
    reply->queue__descriptor = {};
    reply->queue__descriptor.type = MACH_MSG_PORT_DESCRIPTOR;

    __builtin_memcpy(reply->content, &replyContent, sizeof(replyContent));
    return (ret);
}

kern_return_t
IOService::CopyProperties_Invoke(const IORPC _rpc,
        OSMetaClassBase * target,
        CopyProperties_Handler func)
{
    const IORPC &rpc = _rpc;
    const unsigned char requestTypes[] = {MACH_MSG_PORT_DESCRIPTOR};
    XnuWireView view = {};
    if (!target || !func || !rpc.message || (reinterpret_cast<uintptr_t>(rpc.message) % 4) ||
        !rpc.reply || (reinterpret_cast<uintptr_t>(rpc.reply) % 4) ||
        rpc.replySize < sizeof(IOService_CopyProperties_Rpl_With_Content) ||
        !xnu_wire_read(rpc.message, rpc.sendSize, false, requestTypes, 1, view) ||
        view.wireSize < sizeof(IOService_CopyProperties_Msg_With_Content) ||
        view.contentOffset != __builtin_offsetof(IOService_CopyProperties_Msg_With_Content, content) ||
        view.header.objectRefs != IOService_CopyProperties_Msg_ObjRefs ||
        view.header.msgid != IOService_CopyProperties_ID || (view.header.flags & kIORPCMessageOneway))
        return kIOReturnIPCError;
    auto *reply = reinterpret_cast<IOService_CopyProperties_Rpl_With_Content *>(rpc.reply);
    IOService_CopyProperties_Rpl_Content replyContent = {};
    kern_return_t ret;


    ret = (*func)(target,
        &replyContent.properties);

    if (kIOReturnSuccess != ret) return (ret);

    replyContent.__hdr.msgid = IOService_CopyProperties_ID;
    replyContent.__hdr.flags = kIORPCMessageOneway;
    reply->mach.msgh.msgh_id   = kIORPCVersion190615Reply;
    reply->mach.msgh.msgh_size = sizeof(*reply);
    reply->mach.msgh_body.msgh_descriptor_count = 1;
    replyContent.__hdr.objectRefs = IOService_CopyProperties_Rpl_ObjRefs;
    reply->properties__descriptor = {};
    reply->properties__descriptor.type = MACH_MSG_OOL_DESCRIPTOR;
    reply->properties__descriptor.copy = MACH_MSG_VIRTUAL_COPY;
    reply->properties__descriptor.address = (void *) __builtin_offsetof(IOService_CopyProperties_Rpl_Content, properties);
    reply->properties__descriptor.size = 0;

    __builtin_memcpy(reply->content, &replyContent, sizeof(replyContent));
    return (ret);
}

kern_return_t
IOService::SearchProperty_Invoke(const IORPC _rpc,
        OSMetaClassBase * target,
        SearchProperty_Handler func)
{
    const IORPC &rpc = _rpc;
    const unsigned char requestTypes[] = {MACH_MSG_PORT_DESCRIPTOR};
    XnuWireView view = {};
    if (!target || !func || !rpc.message || (reinterpret_cast<uintptr_t>(rpc.message) % 4) ||
        !rpc.reply || (reinterpret_cast<uintptr_t>(rpc.reply) % 4) ||
        rpc.replySize < sizeof(IOService_SearchProperty_Rpl_With_Content) ||
        !xnu_wire_read(rpc.message, rpc.sendSize, false, requestTypes, 1, view) ||
        view.wireSize < sizeof(IOService_SearchProperty_Msg_With_Content) ||
        view.contentOffset != __builtin_offsetof(IOService_SearchProperty_Msg_With_Content, content) ||
        view.header.objectRefs != IOService_SearchProperty_Msg_ObjRefs ||
        view.header.msgid != IOService_SearchProperty_ID || (view.header.flags & kIORPCMessageOneway))
        return kIOReturnIPCError;
    const auto *message = reinterpret_cast<const IOService_SearchProperty_Msg_With_Content *>(rpc.message);
    IOService_SearchProperty_Msg_Content requestContent;
    __builtin_memcpy(&requestContent, message->content, sizeof(requestContent));
    auto *reply = reinterpret_cast<IOService_SearchProperty_Rpl_With_Content *>(rpc.reply);
    IOService_SearchProperty_Rpl_Content replyContent = {};
    kern_return_t ret;

    if (strnlen(&MESSAGE_CONTENT(__name[0]), sizeof(MESSAGE_CONTENT(__name))) >= sizeof(MESSAGE_CONTENT(__name))) return kIOReturnBadArgument;
    if (strnlen(&MESSAGE_CONTENT(__plane[0]), sizeof(MESSAGE_CONTENT(__plane))) >= sizeof(MESSAGE_CONTENT(__plane))) return kIOReturnBadArgument;

    ret = (*func)(target,
        &MESSAGE_CONTENT(__name[0]),
        &MESSAGE_CONTENT(__plane[0]),
        MESSAGE_CONTENT(options),
        &replyContent.property);

    if (kIOReturnSuccess != ret) return (ret);

    replyContent.__hdr.msgid = IOService_SearchProperty_ID;
    replyContent.__hdr.flags = kIORPCMessageOneway;
    reply->mach.msgh.msgh_id   = kIORPCVersion190615Reply;
    reply->mach.msgh.msgh_size = sizeof(*reply);
    reply->mach.msgh_body.msgh_descriptor_count = 1;
    replyContent.__hdr.objectRefs = IOService_SearchProperty_Rpl_ObjRefs;
    reply->property__descriptor = {};
    reply->property__descriptor.type = MACH_MSG_OOL_DESCRIPTOR;
    reply->property__descriptor.copy = MACH_MSG_VIRTUAL_COPY;
    reply->property__descriptor.address = (void *) __builtin_offsetof(IOService_SearchProperty_Rpl_Content, property);
    reply->property__descriptor.size = 0;

    __builtin_memcpy(reply->content, &replyContent, sizeof(replyContent));
    return (ret);
}

kern_return_t
IOService::SetProperties_Invoke(const IORPC _rpc,
        OSMetaClassBase * target,
        SetProperties_Handler func)
{
    const IORPC &rpc = _rpc;
    const unsigned char requestTypes[] = {MACH_MSG_PORT_DESCRIPTOR, MACH_MSG_OOL_DESCRIPTOR};
    XnuWireView view = {};
    if (!target || !func || !rpc.message || (reinterpret_cast<uintptr_t>(rpc.message) % 4) ||
        !rpc.reply || (reinterpret_cast<uintptr_t>(rpc.reply) % 4) ||
        rpc.replySize < sizeof(IOService_SetProperties_Rpl_With_Content) ||
        !xnu_wire_read(rpc.message, rpc.sendSize, false, requestTypes, 2, view) ||
        view.wireSize < sizeof(IOService_SetProperties_Msg_With_Content) ||
        view.contentOffset != __builtin_offsetof(IOService_SetProperties_Msg_With_Content, content) ||
        view.header.objectRefs != IOService_SetProperties_Msg_ObjRefs ||
        view.header.msgid != IOService_SetProperties_ID || (view.header.flags & kIORPCMessageOneway))
        return kIOReturnIPCError;
    const auto *message = reinterpret_cast<const IOService_SetProperties_Msg_With_Content *>(rpc.message);
    IOService_SetProperties_Msg_Content requestContent;
    __builtin_memcpy(&requestContent, message->content, sizeof(requestContent));
    auto *reply = reinterpret_cast<IOService_SetProperties_Rpl_With_Content *>(rpc.reply);
    IOService_SetProperties_Rpl_Content replyContent = {};
    kern_return_t ret;

    if (((OSObject *) MESSAGE_CONTENT(properties)) != NULL && OSDynamicCast(OSDictionary, (OSObject *) MESSAGE_CONTENT(properties)) == NULL) { return kIOReturnBadArgument; } 

    ret = (*func)(target,
        MESSAGE_CONTENT(properties));

    if (kIOReturnSuccess != ret) return (ret);

    replyContent.__hdr.msgid = IOService_SetProperties_ID;
    replyContent.__hdr.flags = kIORPCMessageOneway;
    reply->mach.msgh.msgh_id   = kIORPCVersion190615Reply;
    reply->mach.msgh.msgh_size = sizeof(*reply);
    reply->mach.msgh_body.msgh_descriptor_count = 0;
    replyContent.__hdr.objectRefs = IOService_SetProperties_Rpl_ObjRefs;

    __builtin_memcpy(reply->content, &replyContent, sizeof(replyContent));
    return (ret);
}

kern_return_t
IOService::SetPowerState_Invoke(const IORPC _rpc,
        OSMetaClassBase * target,
        SetPowerState_Handler func)
{
    const IORPC &rpc = _rpc;
    const unsigned char requestTypes[] = {MACH_MSG_PORT_DESCRIPTOR};
    XnuWireView view = {};
    if (!target || !func || !rpc.message || (reinterpret_cast<uintptr_t>(rpc.message) % 4) ||
        !rpc.reply || (reinterpret_cast<uintptr_t>(rpc.reply) % 4) ||
        rpc.replySize < sizeof(IOService_SetPowerState_Rpl_With_Content) ||
        !xnu_wire_read(rpc.message, rpc.sendSize, false, requestTypes, 1, view) ||
        view.wireSize < sizeof(IOService_SetPowerState_Msg_With_Content) ||
        view.contentOffset != __builtin_offsetof(IOService_SetPowerState_Msg_With_Content, content) ||
        view.header.objectRefs != IOService_SetPowerState_Msg_ObjRefs ||
        view.header.msgid != IOService_SetPowerState_ID || (view.header.flags & kIORPCMessageOneway))
        return kIOReturnIPCError;
    const auto *message = reinterpret_cast<const IOService_SetPowerState_Msg_With_Content *>(rpc.message);
    IOService_SetPowerState_Msg_Content requestContent;
    __builtin_memcpy(&requestContent, message->content, sizeof(requestContent));
    auto *reply = reinterpret_cast<IOService_SetPowerState_Rpl_With_Content *>(rpc.reply);
    IOService_SetPowerState_Rpl_Content replyContent = {};
    kern_return_t ret;


    ret = (*func)(target,
        MESSAGE_CONTENT(powerFlags));

    if (kIOReturnSuccess != ret) return (ret);

    replyContent.__hdr.msgid = IOService_SetPowerState_ID;
    replyContent.__hdr.flags = kIORPCMessageOneway;
    reply->mach.msgh.msgh_id   = kIORPCVersion190615Reply;
    reply->mach.msgh.msgh_size = sizeof(*reply);
    reply->mach.msgh_body.msgh_descriptor_count = 0;
    replyContent.__hdr.objectRefs = IOService_SetPowerState_Rpl_ObjRefs;

    __builtin_memcpy(reply->content, &replyContent, sizeof(replyContent));
    return (ret);
}

kern_return_t
IOService::ChangePowerState_Invoke(const IORPC _rpc,
        OSMetaClassBase * target,
        ChangePowerState_Handler func)
{
    const IORPC &rpc = _rpc;
    const unsigned char requestTypes[] = {MACH_MSG_PORT_DESCRIPTOR};
    XnuWireView view = {};
    if (!target || !func || !rpc.message || (reinterpret_cast<uintptr_t>(rpc.message) % 4) ||
        !rpc.reply || (reinterpret_cast<uintptr_t>(rpc.reply) % 4) ||
        rpc.replySize < sizeof(IOService_ChangePowerState_Rpl_With_Content) ||
        !xnu_wire_read(rpc.message, rpc.sendSize, false, requestTypes, 1, view) ||
        view.wireSize < sizeof(IOService_ChangePowerState_Msg_With_Content) ||
        view.contentOffset != __builtin_offsetof(IOService_ChangePowerState_Msg_With_Content, content) ||
        view.header.objectRefs != IOService_ChangePowerState_Msg_ObjRefs ||
        view.header.msgid != IOService_ChangePowerState_ID || (view.header.flags & kIORPCMessageOneway))
        return kIOReturnIPCError;
    const auto *message = reinterpret_cast<const IOService_ChangePowerState_Msg_With_Content *>(rpc.message);
    IOService_ChangePowerState_Msg_Content requestContent;
    __builtin_memcpy(&requestContent, message->content, sizeof(requestContent));
    auto *reply = reinterpret_cast<IOService_ChangePowerState_Rpl_With_Content *>(rpc.reply);
    IOService_ChangePowerState_Rpl_Content replyContent = {};
    kern_return_t ret;


    ret = (*func)(target,
        MESSAGE_CONTENT(powerFlags));

    if (kIOReturnSuccess != ret) return (ret);

    replyContent.__hdr.msgid = IOService_ChangePowerState_ID;
    replyContent.__hdr.flags = kIORPCMessageOneway;
    reply->mach.msgh.msgh_id   = kIORPCVersion190615Reply;
    reply->mach.msgh.msgh_size = sizeof(*reply);
    reply->mach.msgh_body.msgh_descriptor_count = 0;
    replyContent.__hdr.objectRefs = IOService_ChangePowerState_Rpl_ObjRefs;

    __builtin_memcpy(reply->content, &replyContent, sizeof(replyContent));
    return (ret);
}

kern_return_t
IOService::NewUserClient_Invoke(const IORPC _rpc,
        OSMetaClassBase * target,
        NewUserClient_Handler func)
{
    const IORPC &rpc = _rpc;
    const unsigned char requestTypes[] = {MACH_MSG_PORT_DESCRIPTOR};
    XnuWireView view = {};
    if (!target || !func || !rpc.message || (reinterpret_cast<uintptr_t>(rpc.message) % 4) ||
        !rpc.reply || (reinterpret_cast<uintptr_t>(rpc.reply) % 4) ||
        rpc.replySize < sizeof(IOService_NewUserClient_Rpl_With_Content) ||
        !xnu_wire_read(rpc.message, rpc.sendSize, false, requestTypes, 1, view) ||
        view.wireSize < sizeof(IOService_NewUserClient_Msg_With_Content) ||
        view.contentOffset != __builtin_offsetof(IOService_NewUserClient_Msg_With_Content, content) ||
        view.header.objectRefs != IOService_NewUserClient_Msg_ObjRefs ||
        view.header.msgid != IOService_NewUserClient_ID || (view.header.flags & kIORPCMessageOneway))
        return kIOReturnIPCError;
    const auto *message = reinterpret_cast<const IOService_NewUserClient_Msg_With_Content *>(rpc.message);
    IOService_NewUserClient_Msg_Content requestContent;
    __builtin_memcpy(&requestContent, message->content, sizeof(requestContent));
    auto *reply = reinterpret_cast<IOService_NewUserClient_Rpl_With_Content *>(rpc.reply);
    IOService_NewUserClient_Rpl_Content replyContent = {};
    kern_return_t ret;


    IOUserClient *resultObject = nullptr;
    ret = (*func)(target,
        MESSAGE_CONTENT(type),
        &resultObject);

    if (kIOReturnSuccess != ret) return (ret);

    replyContent.userClient = (OSObjectRef) resultObject;
    replyContent.__hdr.msgid = IOService_NewUserClient_ID;
    replyContent.__hdr.flags = kIORPCMessageOneway;
    reply->mach.msgh.msgh_id   = kIORPCVersion190615Reply;
    reply->mach.msgh.msgh_size = sizeof(*reply);
    reply->mach.msgh_body.msgh_descriptor_count = 1;
    replyContent.__hdr.objectRefs = IOService_NewUserClient_Rpl_ObjRefs;
    reply->userClient__descriptor = {};
    reply->userClient__descriptor.type = MACH_MSG_PORT_DESCRIPTOR;

    __builtin_memcpy(reply->content, &replyContent, sizeof(replyContent));
    return (ret);
}

kern_return_t
IOService::Create_Invoke(const IORPC _rpc,
        OSMetaClassBase * target,
        Create_Handler func)
{
    const IORPC &rpc = _rpc;
    const unsigned char requestTypes[] = {MACH_MSG_PORT_DESCRIPTOR, MACH_MSG_PORT_DESCRIPTOR};
    XnuWireView view = {};
    if (!target || !func || !rpc.message || (reinterpret_cast<uintptr_t>(rpc.message) % 4) ||
        !rpc.reply || (reinterpret_cast<uintptr_t>(rpc.reply) % 4) ||
        rpc.replySize < sizeof(IOService_Create_Rpl_With_Content) ||
        !xnu_wire_read(rpc.message, rpc.sendSize, false, requestTypes, 2, view) ||
        view.wireSize < sizeof(IOService_Create_Msg_With_Content) ||
        view.contentOffset != __builtin_offsetof(IOService_Create_Msg_With_Content, content) ||
        view.header.objectRefs != IOService_Create_Msg_ObjRefs ||
        view.header.msgid != IOService_Create_ID || (view.header.flags & kIORPCMessageOneway))
        return kIOReturnIPCError;
    const auto *message = reinterpret_cast<const IOService_Create_Msg_With_Content *>(rpc.message);
    IOService_Create_Msg_Content requestContent;
    __builtin_memcpy(&requestContent, message->content, sizeof(requestContent));
    auto *reply = reinterpret_cast<IOService_Create_Rpl_With_Content *>(rpc.reply);
    IOService_Create_Rpl_Content replyContent = {};
    kern_return_t ret;
    IOService * provider;
    provider = OSDynamicCast(IOService, (OSObject *) MESSAGE_CONTENT(provider));
    if (!provider && MESSAGE_CONTENT(provider)) return (kIOReturnBadArgument);
    if (strnlen(&MESSAGE_CONTENT(__propertiesKey[0]), sizeof(MESSAGE_CONTENT(__propertiesKey))) >= sizeof(MESSAGE_CONTENT(__propertiesKey))) return kIOReturnBadArgument;

    IOService *resultObject = nullptr;
    ret = (*func)(target,
        provider,
        &MESSAGE_CONTENT(__propertiesKey[0]),
        &resultObject);

    if (kIOReturnSuccess != ret) return (ret);

    replyContent.result = (OSObjectRef) resultObject;
    replyContent.__hdr.msgid = IOService_Create_ID;
    replyContent.__hdr.flags = kIORPCMessageOneway;
    reply->mach.msgh.msgh_id   = kIORPCVersion190615Reply;
    reply->mach.msgh.msgh_size = sizeof(*reply);
    reply->mach.msgh_body.msgh_descriptor_count = 1;
    replyContent.__hdr.objectRefs = IOService_Create_Rpl_ObjRefs;
    reply->result__descriptor = {};
    reply->result__descriptor.type = MACH_MSG_PORT_DESCRIPTOR;

    __builtin_memcpy(reply->content, &replyContent, sizeof(replyContent));
    return (ret);
}

kern_return_t
IOService::Terminate_Invoke(const IORPC _rpc,
        OSMetaClassBase * target,
        Terminate_Handler func)
{
    const IORPC &rpc = _rpc;
    const unsigned char requestTypes[] = {MACH_MSG_PORT_DESCRIPTOR};
    XnuWireView view = {};
    if (!target || !func || !rpc.message || (reinterpret_cast<uintptr_t>(rpc.message) % 4) ||
        !rpc.reply || (reinterpret_cast<uintptr_t>(rpc.reply) % 4) ||
        rpc.replySize < sizeof(IOService_Terminate_Rpl_With_Content) ||
        !xnu_wire_read(rpc.message, rpc.sendSize, false, requestTypes, 1, view) ||
        view.wireSize < sizeof(IOService_Terminate_Msg_With_Content) ||
        view.contentOffset != __builtin_offsetof(IOService_Terminate_Msg_With_Content, content) ||
        view.header.objectRefs != IOService_Terminate_Msg_ObjRefs ||
        view.header.msgid != IOService_Terminate_ID || (view.header.flags & kIORPCMessageOneway))
        return kIOReturnIPCError;
    const auto *message = reinterpret_cast<const IOService_Terminate_Msg_With_Content *>(rpc.message);
    IOService_Terminate_Msg_Content requestContent;
    __builtin_memcpy(&requestContent, message->content, sizeof(requestContent));
    auto *reply = reinterpret_cast<IOService_Terminate_Rpl_With_Content *>(rpc.reply);
    IOService_Terminate_Rpl_Content replyContent = {};
    kern_return_t ret;


    ret = (*func)(target,
        MESSAGE_CONTENT(options));

    if (kIOReturnSuccess != ret) return (ret);

    replyContent.__hdr.msgid = IOService_Terminate_ID;
    replyContent.__hdr.flags = kIORPCMessageOneway;
    reply->mach.msgh.msgh_id   = kIORPCVersion190615Reply;
    reply->mach.msgh.msgh_size = sizeof(*reply);
    reply->mach.msgh_body.msgh_descriptor_count = 0;
    replyContent.__hdr.objectRefs = IOService_Terminate_Rpl_ObjRefs;

    __builtin_memcpy(reply->content, &replyContent, sizeof(replyContent));
    return (ret);
}

kern_return_t
IOService::CopyProviderProperties_Invoke(const IORPC _rpc,
        OSMetaClassBase * target,
        CopyProviderProperties_Handler func)
{
    const IORPC &rpc = _rpc;
    const unsigned char requestTypes[] = {MACH_MSG_PORT_DESCRIPTOR, MACH_MSG_OOL_DESCRIPTOR};
    XnuWireView view = {};
    if (!target || !func || !rpc.message || (reinterpret_cast<uintptr_t>(rpc.message) % 4) ||
        !rpc.reply || (reinterpret_cast<uintptr_t>(rpc.reply) % 4) ||
        rpc.replySize < sizeof(IOService_CopyProviderProperties_Rpl_With_Content) ||
        !xnu_wire_read(rpc.message, rpc.sendSize, false, requestTypes, 2, view) ||
        view.wireSize < sizeof(IOService_CopyProviderProperties_Msg_With_Content) ||
        view.contentOffset != __builtin_offsetof(IOService_CopyProviderProperties_Msg_With_Content, content) ||
        view.header.objectRefs != IOService_CopyProviderProperties_Msg_ObjRefs ||
        view.header.msgid != IOService_CopyProviderProperties_ID || (view.header.flags & kIORPCMessageOneway))
        return kIOReturnIPCError;
    const auto *message = reinterpret_cast<const IOService_CopyProviderProperties_Msg_With_Content *>(rpc.message);
    IOService_CopyProviderProperties_Msg_Content requestContent;
    __builtin_memcpy(&requestContent, message->content, sizeof(requestContent));
    auto *reply = reinterpret_cast<IOService_CopyProviderProperties_Rpl_With_Content *>(rpc.reply);
    IOService_CopyProviderProperties_Rpl_Content replyContent = {};
    kern_return_t ret;

    if (((OSObject *) MESSAGE_CONTENT(propertyKeys)) != NULL && OSDynamicCast(OSArray, (OSObject *) MESSAGE_CONTENT(propertyKeys)) == NULL) { return kIOReturnBadArgument; } 

    ret = (*func)(target,
        MESSAGE_CONTENT(propertyKeys),
        &replyContent.properties);

    if (kIOReturnSuccess != ret) return (ret);

    replyContent.__hdr.msgid = IOService_CopyProviderProperties_ID;
    replyContent.__hdr.flags = kIORPCMessageOneway;
    reply->mach.msgh.msgh_id   = kIORPCVersion190615Reply;
    reply->mach.msgh.msgh_size = sizeof(*reply);
    reply->mach.msgh_body.msgh_descriptor_count = 1;
    replyContent.__hdr.objectRefs = IOService_CopyProviderProperties_Rpl_ObjRefs;
    reply->properties__descriptor = {};
    reply->properties__descriptor.type = MACH_MSG_OOL_DESCRIPTOR;
    reply->properties__descriptor.copy = MACH_MSG_VIRTUAL_COPY;
    reply->properties__descriptor.address = (void *) __builtin_offsetof(IOService_CopyProviderProperties_Rpl_Content, properties);
    reply->properties__descriptor.size = 0;

    __builtin_memcpy(reply->content, &replyContent, sizeof(replyContent));
    return (ret);
}

kern_return_t
IOService::RequireMaxBusStall_Invoke(const IORPC _rpc,
        OSMetaClassBase * target,
        RequireMaxBusStall_Handler func)
{
    const IORPC &rpc = _rpc;
    const unsigned char requestTypes[] = {MACH_MSG_PORT_DESCRIPTOR};
    XnuWireView view = {};
    if (!target || !func || !rpc.message || (reinterpret_cast<uintptr_t>(rpc.message) % 4) ||
        !rpc.reply || (reinterpret_cast<uintptr_t>(rpc.reply) % 4) ||
        rpc.replySize < sizeof(IOService_RequireMaxBusStall_Rpl_With_Content) ||
        !xnu_wire_read(rpc.message, rpc.sendSize, false, requestTypes, 1, view) ||
        view.wireSize < sizeof(IOService_RequireMaxBusStall_Msg_With_Content) ||
        view.contentOffset != __builtin_offsetof(IOService_RequireMaxBusStall_Msg_With_Content, content) ||
        view.header.objectRefs != IOService_RequireMaxBusStall_Msg_ObjRefs ||
        view.header.msgid != IOService_RequireMaxBusStall_ID || (view.header.flags & kIORPCMessageOneway))
        return kIOReturnIPCError;
    const auto *message = reinterpret_cast<const IOService_RequireMaxBusStall_Msg_With_Content *>(rpc.message);
    IOService_RequireMaxBusStall_Msg_Content requestContent;
    __builtin_memcpy(&requestContent, message->content, sizeof(requestContent));
    auto *reply = reinterpret_cast<IOService_RequireMaxBusStall_Rpl_With_Content *>(rpc.reply);
    IOService_RequireMaxBusStall_Rpl_Content replyContent = {};
    kern_return_t ret;


    ret = (*func)(target,
        MESSAGE_CONTENT(maxBusStall));

    if (kIOReturnSuccess != ret) return (ret);

    replyContent.__hdr.msgid = IOService_RequireMaxBusStall_ID;
    replyContent.__hdr.flags = kIORPCMessageOneway;
    reply->mach.msgh.msgh_id   = kIORPCVersion190615Reply;
    reply->mach.msgh.msgh_size = sizeof(*reply);
    reply->mach.msgh_body.msgh_descriptor_count = 0;
    replyContent.__hdr.objectRefs = IOService_RequireMaxBusStall_Rpl_ObjRefs;

    __builtin_memcpy(reply->content, &replyContent, sizeof(replyContent));
    return (ret);
}

kern_return_t
IOService::AdjustBusy_Invoke(const IORPC _rpc,
        OSMetaClassBase * target,
        AdjustBusy_Handler func)
{
    const IORPC &rpc = _rpc;
    const unsigned char requestTypes[] = {MACH_MSG_PORT_DESCRIPTOR};
    XnuWireView view = {};
    if (!target || !func || !rpc.message || (reinterpret_cast<uintptr_t>(rpc.message) % 4) ||
        !rpc.reply || (reinterpret_cast<uintptr_t>(rpc.reply) % 4) ||
        rpc.replySize < sizeof(IOService_AdjustBusy_Rpl_With_Content) ||
        !xnu_wire_read(rpc.message, rpc.sendSize, false, requestTypes, 1, view) ||
        view.wireSize < sizeof(IOService_AdjustBusy_Msg_With_Content) ||
        view.contentOffset != __builtin_offsetof(IOService_AdjustBusy_Msg_With_Content, content) ||
        view.header.objectRefs != IOService_AdjustBusy_Msg_ObjRefs ||
        view.header.msgid != IOService_AdjustBusy_ID || (view.header.flags & kIORPCMessageOneway))
        return kIOReturnIPCError;
    const auto *message = reinterpret_cast<const IOService_AdjustBusy_Msg_With_Content *>(rpc.message);
    IOService_AdjustBusy_Msg_Content requestContent;
    __builtin_memcpy(&requestContent, message->content, sizeof(requestContent));
    auto *reply = reinterpret_cast<IOService_AdjustBusy_Rpl_With_Content *>(rpc.reply);
    IOService_AdjustBusy_Rpl_Content replyContent = {};
    kern_return_t ret;


    ret = (*func)(target,
        MESSAGE_CONTENT(delta));

    if (kIOReturnSuccess != ret) return (ret);

    replyContent.__hdr.msgid = IOService_AdjustBusy_ID;
    replyContent.__hdr.flags = kIORPCMessageOneway;
    reply->mach.msgh.msgh_id   = kIORPCVersion190615Reply;
    reply->mach.msgh.msgh_size = sizeof(*reply);
    reply->mach.msgh_body.msgh_descriptor_count = 0;
    replyContent.__hdr.objectRefs = IOService_AdjustBusy_Rpl_ObjRefs;

    __builtin_memcpy(reply->content, &replyContent, sizeof(replyContent));
    return (ret);
}

kern_return_t
IOService::GetBusyState_Invoke(const IORPC _rpc,
        OSMetaClassBase * target,
        GetBusyState_Handler func)
{
    const IORPC &rpc = _rpc;
    const unsigned char requestTypes[] = {MACH_MSG_PORT_DESCRIPTOR};
    XnuWireView view = {};
    if (!target || !func || !rpc.message || (reinterpret_cast<uintptr_t>(rpc.message) % 4) ||
        !rpc.reply || (reinterpret_cast<uintptr_t>(rpc.reply) % 4) ||
        rpc.replySize < sizeof(IOService_GetBusyState_Rpl_With_Content) ||
        !xnu_wire_read(rpc.message, rpc.sendSize, false, requestTypes, 1, view) ||
        view.wireSize < sizeof(IOService_GetBusyState_Msg_With_Content) ||
        view.contentOffset != __builtin_offsetof(IOService_GetBusyState_Msg_With_Content, content) ||
        view.header.objectRefs != IOService_GetBusyState_Msg_ObjRefs ||
        view.header.msgid != IOService_GetBusyState_ID || (view.header.flags & kIORPCMessageOneway))
        return kIOReturnIPCError;
    auto *reply = reinterpret_cast<IOService_GetBusyState_Rpl_With_Content *>(rpc.reply);
    IOService_GetBusyState_Rpl_Content replyContent = {};
    kern_return_t ret;


    ret = (*func)(target,
        &replyContent.busyState);

    if (kIOReturnSuccess != ret) return (ret);

    replyContent.__hdr.msgid = IOService_GetBusyState_ID;
    replyContent.__hdr.flags = kIORPCMessageOneway;
    reply->mach.msgh.msgh_id   = kIORPCVersion190615Reply;
    reply->mach.msgh.msgh_size = sizeof(*reply);
    reply->mach.msgh_body.msgh_descriptor_count = 0;
    replyContent.__hdr.objectRefs = IOService_GetBusyState_Rpl_ObjRefs;

    __builtin_memcpy(reply->content, &replyContent, sizeof(replyContent));
    return (ret);
}

kern_return_t
IOService::CoreAnalyticsSendEvent_Invoke(const IORPC _rpc,
        OSMetaClassBase * target,
        CoreAnalyticsSendEvent_Handler func)
{
    const IORPC &rpc = _rpc;
    const unsigned char requestTypes[] = {MACH_MSG_PORT_DESCRIPTOR, MACH_MSG_OOL_DESCRIPTOR, MACH_MSG_OOL_DESCRIPTOR};
    XnuWireView view = {};
    if (!target || !func || !rpc.message || (reinterpret_cast<uintptr_t>(rpc.message) % 4) ||
        !rpc.reply || (reinterpret_cast<uintptr_t>(rpc.reply) % 4) ||
        rpc.replySize < sizeof(IOService_CoreAnalyticsSendEvent_Rpl_With_Content) ||
        !xnu_wire_read(rpc.message, rpc.sendSize, false, requestTypes, 3, view) ||
        view.wireSize < sizeof(IOService_CoreAnalyticsSendEvent_Msg_With_Content) ||
        view.contentOffset != __builtin_offsetof(IOService_CoreAnalyticsSendEvent_Msg_With_Content, content) ||
        view.header.objectRefs != IOService_CoreAnalyticsSendEvent_Msg_ObjRefs ||
        view.header.msgid != IOService_CoreAnalyticsSendEvent_ID || (view.header.flags & kIORPCMessageOneway))
        return kIOReturnIPCError;
    const auto *message = reinterpret_cast<const IOService_CoreAnalyticsSendEvent_Msg_With_Content *>(rpc.message);
    IOService_CoreAnalyticsSendEvent_Msg_Content requestContent;
    __builtin_memcpy(&requestContent, message->content, sizeof(requestContent));
    auto *reply = reinterpret_cast<IOService_CoreAnalyticsSendEvent_Rpl_With_Content *>(rpc.reply);
    IOService_CoreAnalyticsSendEvent_Rpl_Content replyContent = {};
    kern_return_t ret;

    if (((OSObject *) MESSAGE_CONTENT(eventName)) != NULL && OSDynamicCast(OSString, (OSObject *) MESSAGE_CONTENT(eventName)) == NULL) { return kIOReturnBadArgument; } 
    if (((OSObject *) MESSAGE_CONTENT(eventPayload)) != NULL && OSDynamicCast(OSDictionary, (OSObject *) MESSAGE_CONTENT(eventPayload)) == NULL) { return kIOReturnBadArgument; } 

    ret = (*func)(target,
        MESSAGE_CONTENT(options),
        MESSAGE_CONTENT(eventName),
        MESSAGE_CONTENT(eventPayload));

    if (kIOReturnSuccess != ret) return (ret);

    replyContent.__hdr.msgid = IOService_CoreAnalyticsSendEvent_ID;
    replyContent.__hdr.flags = kIORPCMessageOneway;
    reply->mach.msgh.msgh_id   = kIORPCVersion190615Reply;
    reply->mach.msgh.msgh_size = sizeof(*reply);
    reply->mach.msgh_body.msgh_descriptor_count = 0;
    replyContent.__hdr.objectRefs = IOService_CoreAnalyticsSendEvent_Rpl_ObjRefs;

    __builtin_memcpy(reply->content, &replyContent, sizeof(replyContent));
    return (ret);
}

kern_return_t
IOService::UpdateReport_Invoke(const IORPC _rpc,
        OSMetaClassBase * target,
        UpdateReport_Handler func)
{
    const IORPC &rpc = _rpc;
    const unsigned char requestTypes[] = {MACH_MSG_PORT_DESCRIPTOR, MACH_MSG_OOL_DESCRIPTOR, MACH_MSG_PORT_DESCRIPTOR};
    XnuWireView view = {};
    if (!target || !func || !rpc.message || (reinterpret_cast<uintptr_t>(rpc.message) % 4) ||
        !rpc.reply || (reinterpret_cast<uintptr_t>(rpc.reply) % 4) ||
        rpc.replySize < sizeof(IOService_UpdateReport_Rpl_With_Content) ||
        !xnu_wire_read(rpc.message, rpc.sendSize, false, requestTypes, 3, view) ||
        view.wireSize < sizeof(IOService_UpdateReport_Msg_With_Content) ||
        view.contentOffset != __builtin_offsetof(IOService_UpdateReport_Msg_With_Content, content) ||
        view.header.objectRefs != IOService_UpdateReport_Msg_ObjRefs ||
        view.header.msgid != IOService_UpdateReport_ID || (view.header.flags & kIORPCMessageOneway))
        return kIOReturnIPCError;
    const auto *message = reinterpret_cast<const IOService_UpdateReport_Msg_With_Content *>(rpc.message);
    IOService_UpdateReport_Msg_Content requestContent;
    __builtin_memcpy(&requestContent, message->content, sizeof(requestContent));
    auto *reply = reinterpret_cast<IOService_UpdateReport_Rpl_With_Content *>(rpc.reply);
    IOService_UpdateReport_Rpl_Content replyContent = {};
    kern_return_t ret;
    IOMemoryDescriptor * buffer;
    if (((OSObject *) MESSAGE_CONTENT(channels)) != NULL && OSDynamicCast(OSData, (OSObject *) MESSAGE_CONTENT(channels)) == NULL) { return kIOReturnBadArgument; } 
    buffer = OSDynamicCast(IOMemoryDescriptor, (OSObject *) MESSAGE_CONTENT(buffer));
    if (!buffer && MESSAGE_CONTENT(buffer)) return (kIOReturnBadArgument);

    ret = (*func)(target,
        MESSAGE_CONTENT(channels),
        MESSAGE_CONTENT(action),
        &replyContent.outElementCount,
        MESSAGE_CONTENT(offset),
        MESSAGE_CONTENT(capacity),
        buffer);

    if (kIOReturnSuccess != ret) return (ret);

    replyContent.__hdr.msgid = IOService_UpdateReport_ID;
    replyContent.__hdr.flags = kIORPCMessageOneway;
    reply->mach.msgh.msgh_id   = kIORPCVersion190615Reply;
    reply->mach.msgh.msgh_size = sizeof(*reply);
    reply->mach.msgh_body.msgh_descriptor_count = 0;
    replyContent.__hdr.objectRefs = IOService_UpdateReport_Rpl_ObjRefs;

    __builtin_memcpy(reply->content, &replyContent, sizeof(replyContent));
    return (ret);
}

kern_return_t
IOService::ConfigureReport_Invoke(const IORPC _rpc,
        OSMetaClassBase * target,
        ConfigureReport_Handler func)
{
    const IORPC &rpc = _rpc;
    const unsigned char requestTypes[] = {MACH_MSG_PORT_DESCRIPTOR, MACH_MSG_OOL_DESCRIPTOR};
    XnuWireView view = {};
    if (!target || !func || !rpc.message || (reinterpret_cast<uintptr_t>(rpc.message) % 4) ||
        !rpc.reply || (reinterpret_cast<uintptr_t>(rpc.reply) % 4) ||
        rpc.replySize < sizeof(IOService_ConfigureReport_Rpl_With_Content) ||
        !xnu_wire_read(rpc.message, rpc.sendSize, false, requestTypes, 2, view) ||
        view.wireSize < sizeof(IOService_ConfigureReport_Msg_With_Content) ||
        view.contentOffset != __builtin_offsetof(IOService_ConfigureReport_Msg_With_Content, content) ||
        view.header.objectRefs != IOService_ConfigureReport_Msg_ObjRefs ||
        view.header.msgid != IOService_ConfigureReport_ID || (view.header.flags & kIORPCMessageOneway))
        return kIOReturnIPCError;
    const auto *message = reinterpret_cast<const IOService_ConfigureReport_Msg_With_Content *>(rpc.message);
    IOService_ConfigureReport_Msg_Content requestContent;
    __builtin_memcpy(&requestContent, message->content, sizeof(requestContent));
    auto *reply = reinterpret_cast<IOService_ConfigureReport_Rpl_With_Content *>(rpc.reply);
    IOService_ConfigureReport_Rpl_Content replyContent = {};
    kern_return_t ret;

    if (((OSObject *) MESSAGE_CONTENT(channels)) != NULL && OSDynamicCast(OSData, (OSObject *) MESSAGE_CONTENT(channels)) == NULL) { return kIOReturnBadArgument; } 

    ret = (*func)(target,
        MESSAGE_CONTENT(channels),
        MESSAGE_CONTENT(action),
        &replyContent.outCount);

    if (kIOReturnSuccess != ret) return (ret);

    replyContent.__hdr.msgid = IOService_ConfigureReport_ID;
    replyContent.__hdr.flags = kIORPCMessageOneway;
    reply->mach.msgh.msgh_id   = kIORPCVersion190615Reply;
    reply->mach.msgh.msgh_size = sizeof(*reply);
    reply->mach.msgh_body.msgh_descriptor_count = 0;
    replyContent.__hdr.objectRefs = IOService_ConfigureReport_Rpl_ObjRefs;

    __builtin_memcpy(reply->content, &replyContent, sizeof(replyContent));
    return (ret);
}

kern_return_t
IOService::SetLegend_Invoke(const IORPC _rpc,
        OSMetaClassBase * target,
        SetLegend_Handler func)
{
    const IORPC &rpc = _rpc;
    const unsigned char requestTypes[] = {MACH_MSG_PORT_DESCRIPTOR, MACH_MSG_OOL_DESCRIPTOR};
    XnuWireView view = {};
    if (!target || !func || !rpc.message || (reinterpret_cast<uintptr_t>(rpc.message) % 4) ||
        !rpc.reply || (reinterpret_cast<uintptr_t>(rpc.reply) % 4) ||
        rpc.replySize < sizeof(IOService_SetLegend_Rpl_With_Content) ||
        !xnu_wire_read(rpc.message, rpc.sendSize, false, requestTypes, 2, view) ||
        view.wireSize < sizeof(IOService_SetLegend_Msg_With_Content) ||
        view.contentOffset != __builtin_offsetof(IOService_SetLegend_Msg_With_Content, content) ||
        view.header.objectRefs != IOService_SetLegend_Msg_ObjRefs ||
        view.header.msgid != IOService_SetLegend_ID || (view.header.flags & kIORPCMessageOneway))
        return kIOReturnIPCError;
    const auto *message = reinterpret_cast<const IOService_SetLegend_Msg_With_Content *>(rpc.message);
    if (message->content[__builtin_offsetof(IOService_SetLegend_Msg_Content,is_public)]>1) return kIOReturnBadArgument;
    IOService_SetLegend_Msg_Content requestContent;
    __builtin_memcpy(&requestContent, message->content, sizeof(requestContent));
    auto *reply = reinterpret_cast<IOService_SetLegend_Rpl_With_Content *>(rpc.reply);
    IOService_SetLegend_Rpl_Content replyContent = {};
    kern_return_t ret;

    if (((OSObject *) MESSAGE_CONTENT(legend)) != NULL && OSDynamicCast(OSArray, (OSObject *) MESSAGE_CONTENT(legend)) == NULL) { return kIOReturnBadArgument; } 

    ret = (*func)(target,
        MESSAGE_CONTENT(legend),
        MESSAGE_CONTENT(is_public));

    if (kIOReturnSuccess != ret) return (ret);

    replyContent.__hdr.msgid = IOService_SetLegend_ID;
    replyContent.__hdr.flags = kIORPCMessageOneway;
    reply->mach.msgh.msgh_id   = kIORPCVersion190615Reply;
    reply->mach.msgh.msgh_size = sizeof(*reply);
    reply->mach.msgh_body.msgh_descriptor_count = 0;
    replyContent.__hdr.objectRefs = IOService_SetLegend_Rpl_ObjRefs;

    __builtin_memcpy(reply->content, &replyContent, sizeof(replyContent));
    return (ret);
}

kern_return_t
IOService::CopyName_Invoke(const IORPC _rpc,
        OSMetaClassBase * target,
        CopyName_Handler func)
{
    const IORPC &rpc = _rpc;
    const unsigned char requestTypes[] = {MACH_MSG_PORT_DESCRIPTOR};
    XnuWireView view = {};
    if (!target || !func || !rpc.message || (reinterpret_cast<uintptr_t>(rpc.message) % 4) ||
        !rpc.reply || (reinterpret_cast<uintptr_t>(rpc.reply) % 4) ||
        rpc.replySize < sizeof(IOService_CopyName_Rpl_With_Content) ||
        !xnu_wire_read(rpc.message, rpc.sendSize, false, requestTypes, 1, view) ||
        view.wireSize < sizeof(IOService_CopyName_Msg_With_Content) ||
        view.contentOffset != __builtin_offsetof(IOService_CopyName_Msg_With_Content, content) ||
        view.header.objectRefs != IOService_CopyName_Msg_ObjRefs ||
        view.header.msgid != IOService_CopyName_ID || (view.header.flags & kIORPCMessageOneway))
        return kIOReturnIPCError;
    auto *reply = reinterpret_cast<IOService_CopyName_Rpl_With_Content *>(rpc.reply);
    IOService_CopyName_Rpl_Content replyContent = {};
    kern_return_t ret;


    ret = (*func)(target,
        &replyContent.name);

    if (kIOReturnSuccess != ret) return (ret);

    replyContent.__hdr.msgid = IOService_CopyName_ID;
    replyContent.__hdr.flags = kIORPCMessageOneway;
    reply->mach.msgh.msgh_id   = kIORPCVersion190615Reply;
    reply->mach.msgh.msgh_size = sizeof(*reply);
    reply->mach.msgh_body.msgh_descriptor_count = 1;
    replyContent.__hdr.objectRefs = IOService_CopyName_Rpl_ObjRefs;
    reply->name__descriptor = {};
    reply->name__descriptor.type = MACH_MSG_OOL_DESCRIPTOR;
    reply->name__descriptor.copy = MACH_MSG_VIRTUAL_COPY;
    reply->name__descriptor.address = (void *) __builtin_offsetof(IOService_CopyName_Rpl_Content, name);
    reply->name__descriptor.size = 0;

    __builtin_memcpy(reply->content, &replyContent, sizeof(replyContent));
    return (ret);
}

kern_return_t
IOService::StringFromReturn_Invoke(const IORPC _rpc,
        OSMetaClassBase * target,
        StringFromReturn_Handler func)
{
    const IORPC &rpc = _rpc;
    const unsigned char requestTypes[] = {MACH_MSG_PORT_DESCRIPTOR};
    XnuWireView view = {};
    if (!target || !func || !rpc.message || (reinterpret_cast<uintptr_t>(rpc.message) % 4) ||
        !rpc.reply || (reinterpret_cast<uintptr_t>(rpc.reply) % 4) ||
        rpc.replySize < sizeof(IOService_StringFromReturn_Rpl_With_Content) ||
        !xnu_wire_read(rpc.message, rpc.sendSize, false, requestTypes, 1, view) ||
        view.wireSize < sizeof(IOService_StringFromReturn_Msg_With_Content) ||
        view.contentOffset != __builtin_offsetof(IOService_StringFromReturn_Msg_With_Content, content) ||
        view.header.objectRefs != IOService_StringFromReturn_Msg_ObjRefs ||
        view.header.msgid != IOService_StringFromReturn_ID || (view.header.flags & kIORPCMessageOneway))
        return kIOReturnIPCError;
    const auto *message = reinterpret_cast<const IOService_StringFromReturn_Msg_With_Content *>(rpc.message);
    IOService_StringFromReturn_Msg_Content requestContent;
    __builtin_memcpy(&requestContent, message->content, sizeof(requestContent));
    auto *reply = reinterpret_cast<IOService_StringFromReturn_Rpl_With_Content *>(rpc.reply);
    IOService_StringFromReturn_Rpl_Content replyContent = {};
    kern_return_t ret;


    ret = (*func)(target,
        MESSAGE_CONTENT(retval),
        &replyContent.str);

    if (kIOReturnSuccess != ret) return (ret);

    replyContent.__hdr.msgid = IOService_StringFromReturn_ID;
    replyContent.__hdr.flags = kIORPCMessageOneway;
    reply->mach.msgh.msgh_id   = kIORPCVersion190615Reply;
    reply->mach.msgh.msgh_size = sizeof(*reply);
    reply->mach.msgh_body.msgh_descriptor_count = 1;
    replyContent.__hdr.objectRefs = IOService_StringFromReturn_Rpl_ObjRefs;
    reply->str__descriptor = {};
    reply->str__descriptor.type = MACH_MSG_OOL_DESCRIPTOR;
    reply->str__descriptor.copy = MACH_MSG_VIRTUAL_COPY;
    reply->str__descriptor.address = (void *) __builtin_offsetof(IOService_StringFromReturn_Rpl_Content, str);
    reply->str__descriptor.size = 0;

    __builtin_memcpy(reply->content, &replyContent, sizeof(replyContent));
    return (ret);
}

kern_return_t
IOService::_ClaimSystemWakeEvent_Invoke(const IORPC _rpc,
        OSMetaClassBase * target,
        _ClaimSystemWakeEvent_Handler func)
{
    const IORPC &rpc = _rpc;
    const unsigned char requestTypes[] = {MACH_MSG_PORT_DESCRIPTOR, MACH_MSG_PORT_DESCRIPTOR, MACH_MSG_OOL_DESCRIPTOR};
    XnuWireView view = {};
    if (!target || !func || !rpc.message || (reinterpret_cast<uintptr_t>(rpc.message) % 4) ||
        !rpc.reply || (reinterpret_cast<uintptr_t>(rpc.reply) % 4) ||
        rpc.replySize < sizeof(IOService__ClaimSystemWakeEvent_Rpl_With_Content) ||
        !xnu_wire_read(rpc.message, rpc.sendSize, false, requestTypes, 3, view) ||
        view.wireSize < sizeof(IOService__ClaimSystemWakeEvent_Msg_With_Content) ||
        view.contentOffset != __builtin_offsetof(IOService__ClaimSystemWakeEvent_Msg_With_Content, content) ||
        view.header.objectRefs != IOService__ClaimSystemWakeEvent_Msg_ObjRefs ||
        view.header.msgid != IOService__ClaimSystemWakeEvent_ID || (view.header.flags & kIORPCMessageOneway))
        return kIOReturnIPCError;
    const auto *message = reinterpret_cast<const IOService__ClaimSystemWakeEvent_Msg_With_Content *>(rpc.message);
    IOService__ClaimSystemWakeEvent_Msg_Content requestContent;
    __builtin_memcpy(&requestContent, message->content, sizeof(requestContent));
    auto *reply = reinterpret_cast<IOService__ClaimSystemWakeEvent_Rpl_With_Content *>(rpc.reply);
    IOService__ClaimSystemWakeEvent_Rpl_Content replyContent = {};
    kern_return_t ret;
    IOService * device;
    if (((OSObject *) MESSAGE_CONTENT(details)) != NULL && OSDynamicCast(OSContainer, (OSObject *) MESSAGE_CONTENT(details)) == NULL) { return kIOReturnBadArgument; } 
    device = OSDynamicCast(IOService, (OSObject *) MESSAGE_CONTENT(device));
    if (!device && MESSAGE_CONTENT(device)) return (kIOReturnBadArgument);
    if (strnlen(&MESSAGE_CONTENT(__reason[0]), sizeof(MESSAGE_CONTENT(__reason))) >= sizeof(MESSAGE_CONTENT(__reason))) return kIOReturnBadArgument;

    ret = (*func)(target,
        device,
        MESSAGE_CONTENT(flags),
        &MESSAGE_CONTENT(__reason[0]),
        MESSAGE_CONTENT(details));

    if (kIOReturnSuccess != ret) return (ret);

    replyContent.__hdr.msgid = IOService__ClaimSystemWakeEvent_ID;
    replyContent.__hdr.flags = kIORPCMessageOneway;
    reply->mach.msgh.msgh_id   = kIORPCVersion190615Reply;
    reply->mach.msgh.msgh_size = sizeof(*reply);
    reply->mach.msgh_body.msgh_descriptor_count = 0;
    replyContent.__hdr.objectRefs = IOService__ClaimSystemWakeEvent_Rpl_ObjRefs;

    __builtin_memcpy(reply->content, &replyContent, sizeof(replyContent));
    return (ret);
}

kern_return_t
IOService::UserSetProperties_Invoke(const IORPC _rpc,
        OSMetaClassBase * target,
        UserSetProperties_Handler func)
{
    const IORPC &rpc = _rpc;
    const unsigned char requestTypes[] = {MACH_MSG_PORT_DESCRIPTOR, MACH_MSG_OOL_DESCRIPTOR};
    XnuWireView view = {};
    if (!target || !func || !rpc.message || (reinterpret_cast<uintptr_t>(rpc.message) % 4) ||
        !rpc.reply || (reinterpret_cast<uintptr_t>(rpc.reply) % 4) ||
        rpc.replySize < sizeof(IOService_UserSetProperties_Rpl_With_Content) ||
        !xnu_wire_read(rpc.message, rpc.sendSize, false, requestTypes, 2, view) ||
        view.wireSize < sizeof(IOService_UserSetProperties_Msg_With_Content) ||
        view.contentOffset != __builtin_offsetof(IOService_UserSetProperties_Msg_With_Content, content) ||
        view.header.objectRefs != IOService_UserSetProperties_Msg_ObjRefs ||
        view.header.msgid != IOService_UserSetProperties_ID || (view.header.flags & kIORPCMessageOneway))
        return kIOReturnIPCError;
    const auto *message = reinterpret_cast<const IOService_UserSetProperties_Msg_With_Content *>(rpc.message);
    IOService_UserSetProperties_Msg_Content requestContent;
    __builtin_memcpy(&requestContent, message->content, sizeof(requestContent));
    auto *reply = reinterpret_cast<IOService_UserSetProperties_Rpl_With_Content *>(rpc.reply);
    IOService_UserSetProperties_Rpl_Content replyContent = {};
    kern_return_t ret;

    if (((OSObject *) MESSAGE_CONTENT(properties)) != NULL && OSDynamicCast(OSContainer, (OSObject *) MESSAGE_CONTENT(properties)) == NULL) { return kIOReturnBadArgument; } 

    ret = (*func)(target,
        MESSAGE_CONTENT(properties));

    if (kIOReturnSuccess != ret) return (ret);

    replyContent.__hdr.msgid = IOService_UserSetProperties_ID;
    replyContent.__hdr.flags = kIORPCMessageOneway;
    reply->mach.msgh.msgh_id   = kIORPCVersion190615Reply;
    reply->mach.msgh.msgh_size = sizeof(*reply);
    reply->mach.msgh_body.msgh_descriptor_count = 0;
    replyContent.__hdr.objectRefs = IOService_UserSetProperties_Rpl_ObjRefs;

    __builtin_memcpy(reply->content, &replyContent, sizeof(replyContent));
    return (ret);
}

kern_return_t
IOService::RemoveProperty_Invoke(const IORPC _rpc,
        OSMetaClassBase * target,
        RemoveProperty_Handler func)
{
    const IORPC &rpc = _rpc;
    const unsigned char requestTypes[] = {MACH_MSG_PORT_DESCRIPTOR, MACH_MSG_OOL_DESCRIPTOR};
    XnuWireView view = {};
    if (!target || !func || !rpc.message || (reinterpret_cast<uintptr_t>(rpc.message) % 4) ||
        !rpc.reply || (reinterpret_cast<uintptr_t>(rpc.reply) % 4) ||
        rpc.replySize < sizeof(IOService_RemoveProperty_Rpl_With_Content) ||
        !xnu_wire_read(rpc.message, rpc.sendSize, false, requestTypes, 2, view) ||
        view.wireSize < sizeof(IOService_RemoveProperty_Msg_With_Content) ||
        view.contentOffset != __builtin_offsetof(IOService_RemoveProperty_Msg_With_Content, content) ||
        view.header.objectRefs != IOService_RemoveProperty_Msg_ObjRefs ||
        view.header.msgid != IOService_RemoveProperty_ID || (view.header.flags & kIORPCMessageOneway))
        return kIOReturnIPCError;
    const auto *message = reinterpret_cast<const IOService_RemoveProperty_Msg_With_Content *>(rpc.message);
    IOService_RemoveProperty_Msg_Content requestContent;
    __builtin_memcpy(&requestContent, message->content, sizeof(requestContent));
    auto *reply = reinterpret_cast<IOService_RemoveProperty_Rpl_With_Content *>(rpc.reply);
    IOService_RemoveProperty_Rpl_Content replyContent = {};
    kern_return_t ret;

    if (((OSObject *) MESSAGE_CONTENT(propertyName)) != NULL && OSDynamicCast(OSString, (OSObject *) MESSAGE_CONTENT(propertyName)) == NULL) { return kIOReturnBadArgument; } 

    ret = (*func)(target,
        MESSAGE_CONTENT(propertyName));

    if (kIOReturnSuccess != ret) return (ret);

    replyContent.__hdr.msgid = IOService_RemoveProperty_ID;
    replyContent.__hdr.flags = kIORPCMessageOneway;
    reply->mach.msgh.msgh_id   = kIORPCVersion190615Reply;
    reply->mach.msgh.msgh_size = sizeof(*reply);
    reply->mach.msgh_body.msgh_descriptor_count = 0;
    replyContent.__hdr.objectRefs = IOService_RemoveProperty_Rpl_ObjRefs;

    __builtin_memcpy(reply->content, &replyContent, sizeof(replyContent));
    return (ret);
}

kern_return_t
IOService::CopySystemStateNotificationService_Invoke(const IORPC _rpc,
        OSMetaClassBase * target,
        CopySystemStateNotificationService_Handler func)
{
    const IORPC &rpc = _rpc;
    const unsigned char requestTypes[] = {MACH_MSG_PORT_DESCRIPTOR};
    XnuWireView view = {};
    if (!target || !func || !rpc.message || (reinterpret_cast<uintptr_t>(rpc.message) % 4) ||
        !rpc.reply || (reinterpret_cast<uintptr_t>(rpc.reply) % 4) ||
        rpc.replySize < sizeof(IOService_CopySystemStateNotificationService_Rpl_With_Content) ||
        !xnu_wire_read(rpc.message, rpc.sendSize, false, requestTypes, 1, view) ||
        view.wireSize < sizeof(IOService_CopySystemStateNotificationService_Msg_With_Content) ||
        view.contentOffset != __builtin_offsetof(IOService_CopySystemStateNotificationService_Msg_With_Content, content) ||
        view.header.objectRefs != IOService_CopySystemStateNotificationService_Msg_ObjRefs ||
        view.header.msgid != IOService_CopySystemStateNotificationService_ID || (view.header.flags & kIORPCMessageOneway))
        return kIOReturnIPCError;
    auto *reply = reinterpret_cast<IOService_CopySystemStateNotificationService_Rpl_With_Content *>(rpc.reply);
    IOService_CopySystemStateNotificationService_Rpl_Content replyContent = {};
    kern_return_t ret;


    IOService *resultObject = nullptr;
    ret = (*func)(target,
        &resultObject);

    if (kIOReturnSuccess != ret) return (ret);

    replyContent.service = (OSObjectRef) resultObject;
    replyContent.__hdr.msgid = IOService_CopySystemStateNotificationService_ID;
    replyContent.__hdr.flags = kIORPCMessageOneway;
    reply->mach.msgh.msgh_id   = kIORPCVersion190615Reply;
    reply->mach.msgh.msgh_size = sizeof(*reply);
    reply->mach.msgh_body.msgh_descriptor_count = 1;
    replyContent.__hdr.objectRefs = IOService_CopySystemStateNotificationService_Rpl_ObjRefs;
    reply->service__descriptor = {};
    reply->service__descriptor.type = MACH_MSG_PORT_DESCRIPTOR;

    __builtin_memcpy(reply->content, &replyContent, sizeof(replyContent));
    return (ret);
}

kern_return_t
IOService::StateNotificationItemCreate_Invoke(const IORPC _rpc,
        OSMetaClassBase * target,
        StateNotificationItemCreate_Handler func)
{
    const IORPC &rpc = _rpc;
    const unsigned char requestTypes[] = {MACH_MSG_PORT_DESCRIPTOR, MACH_MSG_OOL_DESCRIPTOR, MACH_MSG_OOL_DESCRIPTOR};
    XnuWireView view = {};
    if (!target || !func || !rpc.message || (reinterpret_cast<uintptr_t>(rpc.message) % 4) ||
        !rpc.reply || (reinterpret_cast<uintptr_t>(rpc.reply) % 4) ||
        rpc.replySize < sizeof(IOService_StateNotificationItemCreate_Rpl_With_Content) ||
        !xnu_wire_read(rpc.message, rpc.sendSize, false, requestTypes, 3, view) ||
        view.wireSize < sizeof(IOService_StateNotificationItemCreate_Msg_With_Content) ||
        view.contentOffset != __builtin_offsetof(IOService_StateNotificationItemCreate_Msg_With_Content, content) ||
        view.header.objectRefs != IOService_StateNotificationItemCreate_Msg_ObjRefs ||
        view.header.msgid != IOService_StateNotificationItemCreate_ID || (view.header.flags & kIORPCMessageOneway))
        return kIOReturnIPCError;
    const auto *message = reinterpret_cast<const IOService_StateNotificationItemCreate_Msg_With_Content *>(rpc.message);
    IOService_StateNotificationItemCreate_Msg_Content requestContent;
    __builtin_memcpy(&requestContent, message->content, sizeof(requestContent));
    auto *reply = reinterpret_cast<IOService_StateNotificationItemCreate_Rpl_With_Content *>(rpc.reply);
    IOService_StateNotificationItemCreate_Rpl_Content replyContent = {};
    kern_return_t ret;

    if (((OSObject *) MESSAGE_CONTENT(itemName)) != NULL && OSDynamicCast(OSString, (OSObject *) MESSAGE_CONTENT(itemName)) == NULL) { return kIOReturnBadArgument; } 
    if (((OSObject *) MESSAGE_CONTENT(schema)) != NULL && OSDynamicCast(OSDictionary, (OSObject *) MESSAGE_CONTENT(schema)) == NULL) { return kIOReturnBadArgument; } 

    ret = (*func)(target,
        MESSAGE_CONTENT(itemName),
        MESSAGE_CONTENT(schema));

    if (kIOReturnSuccess != ret) return (ret);

    replyContent.__hdr.msgid = IOService_StateNotificationItemCreate_ID;
    replyContent.__hdr.flags = kIORPCMessageOneway;
    reply->mach.msgh.msgh_id   = kIORPCVersion190615Reply;
    reply->mach.msgh.msgh_size = sizeof(*reply);
    reply->mach.msgh_body.msgh_descriptor_count = 0;
    replyContent.__hdr.objectRefs = IOService_StateNotificationItemCreate_Rpl_ObjRefs;

    __builtin_memcpy(reply->content, &replyContent, sizeof(replyContent));
    return (ret);
}

kern_return_t
IOService::StateNotificationItemSet_Invoke(const IORPC _rpc,
        OSMetaClassBase * target,
        StateNotificationItemSet_Handler func)
{
    const IORPC &rpc = _rpc;
    const unsigned char requestTypes[] = {MACH_MSG_PORT_DESCRIPTOR, MACH_MSG_OOL_DESCRIPTOR, MACH_MSG_OOL_DESCRIPTOR};
    XnuWireView view = {};
    if (!target || !func || !rpc.message || (reinterpret_cast<uintptr_t>(rpc.message) % 4) ||
        !rpc.reply || (reinterpret_cast<uintptr_t>(rpc.reply) % 4) ||
        rpc.replySize < sizeof(IOService_StateNotificationItemSet_Rpl_With_Content) ||
        !xnu_wire_read(rpc.message, rpc.sendSize, false, requestTypes, 3, view) ||
        view.wireSize < sizeof(IOService_StateNotificationItemSet_Msg_With_Content) ||
        view.contentOffset != __builtin_offsetof(IOService_StateNotificationItemSet_Msg_With_Content, content) ||
        view.header.objectRefs != IOService_StateNotificationItemSet_Msg_ObjRefs ||
        view.header.msgid != IOService_StateNotificationItemSet_ID || (view.header.flags & kIORPCMessageOneway))
        return kIOReturnIPCError;
    const auto *message = reinterpret_cast<const IOService_StateNotificationItemSet_Msg_With_Content *>(rpc.message);
    IOService_StateNotificationItemSet_Msg_Content requestContent;
    __builtin_memcpy(&requestContent, message->content, sizeof(requestContent));
    auto *reply = reinterpret_cast<IOService_StateNotificationItemSet_Rpl_With_Content *>(rpc.reply);
    IOService_StateNotificationItemSet_Rpl_Content replyContent = {};
    kern_return_t ret;

    if (((OSObject *) MESSAGE_CONTENT(itemName)) != NULL && OSDynamicCast(OSString, (OSObject *) MESSAGE_CONTENT(itemName)) == NULL) { return kIOReturnBadArgument; } 
    if (((OSObject *) MESSAGE_CONTENT(value)) != NULL && OSDynamicCast(OSDictionary, (OSObject *) MESSAGE_CONTENT(value)) == NULL) { return kIOReturnBadArgument; } 

    ret = (*func)(target,
        MESSAGE_CONTENT(itemName),
        MESSAGE_CONTENT(value));

    if (kIOReturnSuccess != ret) return (ret);

    replyContent.__hdr.msgid = IOService_StateNotificationItemSet_ID;
    replyContent.__hdr.flags = kIORPCMessageOneway;
    reply->mach.msgh.msgh_id   = kIORPCVersion190615Reply;
    reply->mach.msgh.msgh_size = sizeof(*reply);
    reply->mach.msgh_body.msgh_descriptor_count = 0;
    replyContent.__hdr.objectRefs = IOService_StateNotificationItemSet_Rpl_ObjRefs;

    __builtin_memcpy(reply->content, &replyContent, sizeof(replyContent));
    return (ret);
}

kern_return_t
IOService::StateNotificationItemCopy_Invoke(const IORPC _rpc,
        OSMetaClassBase * target,
        StateNotificationItemCopy_Handler func)
{
    const IORPC &rpc = _rpc;
    const unsigned char requestTypes[] = {MACH_MSG_PORT_DESCRIPTOR, MACH_MSG_OOL_DESCRIPTOR};
    XnuWireView view = {};
    if (!target || !func || !rpc.message || (reinterpret_cast<uintptr_t>(rpc.message) % 4) ||
        !rpc.reply || (reinterpret_cast<uintptr_t>(rpc.reply) % 4) ||
        rpc.replySize < sizeof(IOService_StateNotificationItemCopy_Rpl_With_Content) ||
        !xnu_wire_read(rpc.message, rpc.sendSize, false, requestTypes, 2, view) ||
        view.wireSize < sizeof(IOService_StateNotificationItemCopy_Msg_With_Content) ||
        view.contentOffset != __builtin_offsetof(IOService_StateNotificationItemCopy_Msg_With_Content, content) ||
        view.header.objectRefs != IOService_StateNotificationItemCopy_Msg_ObjRefs ||
        view.header.msgid != IOService_StateNotificationItemCopy_ID || (view.header.flags & kIORPCMessageOneway))
        return kIOReturnIPCError;
    const auto *message = reinterpret_cast<const IOService_StateNotificationItemCopy_Msg_With_Content *>(rpc.message);
    IOService_StateNotificationItemCopy_Msg_Content requestContent;
    __builtin_memcpy(&requestContent, message->content, sizeof(requestContent));
    auto *reply = reinterpret_cast<IOService_StateNotificationItemCopy_Rpl_With_Content *>(rpc.reply);
    IOService_StateNotificationItemCopy_Rpl_Content replyContent = {};
    kern_return_t ret;

    if (((OSObject *) MESSAGE_CONTENT(itemName)) != NULL && OSDynamicCast(OSString, (OSObject *) MESSAGE_CONTENT(itemName)) == NULL) { return kIOReturnBadArgument; } 

    ret = (*func)(target,
        MESSAGE_CONTENT(itemName),
        &replyContent.value);

    if (kIOReturnSuccess != ret) return (ret);

    replyContent.__hdr.msgid = IOService_StateNotificationItemCopy_ID;
    replyContent.__hdr.flags = kIORPCMessageOneway;
    reply->mach.msgh.msgh_id   = kIORPCVersion190615Reply;
    reply->mach.msgh.msgh_size = sizeof(*reply);
    reply->mach.msgh_body.msgh_descriptor_count = 1;
    replyContent.__hdr.objectRefs = IOService_StateNotificationItemCopy_Rpl_ObjRefs;
    reply->value__descriptor = {};
    reply->value__descriptor.type = MACH_MSG_OOL_DESCRIPTOR;
    reply->value__descriptor.copy = MACH_MSG_VIRTUAL_COPY;
    reply->value__descriptor.address = (void *) __builtin_offsetof(IOService_StateNotificationItemCopy_Rpl_Content, value);
    reply->value__descriptor.size = 0;

    __builtin_memcpy(reply->content, &replyContent, sizeof(replyContent));
    return (ret);
}

kern_return_t
IOService::Stop_async_Invoke(const IORPC _rpc,
        OSMetaClassBase * target,
        Stop_async_Handler func)
{
    const IORPC &rpc = _rpc;
    const unsigned char requestTypes[] = {MACH_MSG_PORT_DESCRIPTOR, MACH_MSG_PORT_DESCRIPTOR};
    XnuWireView view = {};
    if (!target || !func || !rpc.message || (reinterpret_cast<uintptr_t>(rpc.message) % 4) ||
        !xnu_wire_read(rpc.message, rpc.sendSize, false, requestTypes, 2, view) ||
        view.wireSize < sizeof(IOService_Stop_async_Msg_With_Content) ||
        view.contentOffset != __builtin_offsetof(IOService_Stop_async_Msg_With_Content, content) ||
        view.header.objectRefs != IOService_Stop_async_Msg_ObjRefs ||
        view.header.msgid != IOService_Stop_async_ID || !(view.header.flags & kIORPCMessageOneway))
        return kIOReturnIPCError;
    const auto *message = reinterpret_cast<const IOService_Stop_async_Msg_With_Content *>(rpc.message);
    IOService_Stop_async_Msg_Content requestContent;
    __builtin_memcpy(&requestContent, message->content, sizeof(requestContent));
    IOService * provider;
    provider = OSDynamicCast(IOService, (OSObject *) MESSAGE_CONTENT(provider));
    if (!provider && MESSAGE_CONTENT(provider)) return (kIOReturnBadArgument);

    (*func)(target,
        provider);


    return (kIOReturnSuccess);
}

kern_return_t
IOService::_NewUserClient_Invoke(const IORPC _rpc,
        OSMetaClassBase * target,
        _NewUserClient_Handler func)
{
    const IORPC &rpc = _rpc;
    const unsigned char requestTypes[] = {MACH_MSG_PORT_DESCRIPTOR, MACH_MSG_OOL_DESCRIPTOR};
    XnuWireView view = {};
    if (!target || !func || !rpc.message || (reinterpret_cast<uintptr_t>(rpc.message) % 4) ||
        !rpc.reply || (reinterpret_cast<uintptr_t>(rpc.reply) % 4) ||
        rpc.replySize < sizeof(IOService__NewUserClient_Rpl_With_Content) ||
        !xnu_wire_read(rpc.message, rpc.sendSize, false, requestTypes, 2, view) ||
        view.wireSize < sizeof(IOService__NewUserClient_Msg_With_Content) ||
        view.contentOffset != __builtin_offsetof(IOService__NewUserClient_Msg_With_Content, content) ||
        view.header.objectRefs != IOService__NewUserClient_Msg_ObjRefs ||
        view.header.msgid != IOService__NewUserClient_ID || (view.header.flags & kIORPCMessageOneway))
        return kIOReturnIPCError;
    const auto *message = reinterpret_cast<const IOService__NewUserClient_Msg_With_Content *>(rpc.message);
    IOService__NewUserClient_Msg_Content requestContent;
    __builtin_memcpy(&requestContent, message->content, sizeof(requestContent));
    auto *reply = reinterpret_cast<IOService__NewUserClient_Rpl_With_Content *>(rpc.reply);
    IOService__NewUserClient_Rpl_Content replyContent = {};
    kern_return_t ret;

    if (((OSObject *) MESSAGE_CONTENT(entitlements)) != NULL && OSDynamicCast(OSDictionary, (OSObject *) MESSAGE_CONTENT(entitlements)) == NULL) { return kIOReturnBadArgument; } 

    IOUserClient *resultObject = nullptr;
    ret = (*func)(target,
        MESSAGE_CONTENT(type),
        MESSAGE_CONTENT(entitlements),
        &resultObject);

    if (kIOReturnSuccess != ret) return (ret);

    replyContent.userClient = (OSObjectRef) resultObject;
    replyContent.__hdr.msgid = IOService__NewUserClient_ID;
    replyContent.__hdr.flags = kIORPCMessageOneway;
    reply->mach.msgh.msgh_id   = kIORPCVersion190615Reply;
    reply->mach.msgh.msgh_size = sizeof(*reply);
    reply->mach.msgh_body.msgh_descriptor_count = 1;
    replyContent.__hdr.objectRefs = IOService__NewUserClient_Rpl_ObjRefs;
    reply->userClient__descriptor = {};
    reply->userClient__descriptor.type = MACH_MSG_PORT_DESCRIPTOR;

    __builtin_memcpy(reply->content, &replyContent, sizeof(replyContent));
    return (ret);
}



