/* SPDX-License-Identifier: APSL-2.0
 * XNULINUX, OpenAI Codex. Compile into the shared Monterey kernel
 * only. XnuDisplayNub has no user client or host address-space mapping.
 */
#include <IOKit/IOService.h>
#include <IOKit/IOLocks.h>
#include <IOKit/IOLib.h>
#include <libkern/c++/OSSymbol.h>
#include "gate.h"

extern "C" {
long linux64_hostcall(const void *,unsigned long,void *,unsigned long);
__attribute__((visibility("hidden"))) void xnu_display_snapshot(unsigned long long *,unsigned long *);
__attribute__((visibility("hidden"))) void xnu_display_publish(void);
}
static XnuEpoch snapshot()
{
    XnuEpoch e={};
    xnu_display_snapshot(&e.generation,&e.hook);
    return e;
}
class __attribute__((visibility("hidden"))) XnuDisplayNub final:public IOService {
    OSDeclareDefaultStructors(XnuDisplayNub)
    IOLock *mutex=nullptr;
    XnuGate state={};
public:
    using IOService::callPlatformFunction;
    bool start(IOService *provider) override
    {
        mutex=IOLockAlloc();
        if (!mutex || !state.init(snapshot()) || !IOService::start(provider)) return false;
        if (!setProperty("XNUDisplayProtocol","XNUFB001")) {
            IOService::stop(provider);return false;
        }
        registerService();
        return true;
    }
    IOReturn callPlatformFunction(const OSSymbol *name,bool wait,void *p1,void *p2,
                                  void *p3,void *p4) override
    {
        if (!name || !name->isEqualTo(XNU_DISPLAY_METHOD))
            return IOService::callPlatformFunction(name,wait,p1,p2,p3,p4);
        if (!mutex || wait || !p1 || !p2 || p3 || p4) return kIOReturnBadArgument;
        auto *client=static_cast<IOService *>(p1);
        if (!client->metaCast("XnuSoftwareFramebuffer") || client->getProvider()!=this)
            return kIOReturnNotPermitted;
        auto *t=static_cast<XnuTransaction *>(p2);
        if (isInactive() || client->isInactive()) {
            xfb_req q={};
            if (!t->request || t->length!=sizeof(q)) return kIOReturnOffline;
            __builtin_memcpy(&q,t->request,sizeof q);
            if (q.op!=XFB_CLOSE) return kIOReturnOffline;
        }
        const auto key=client->getRegistryEntryID();
        IOLockLock(mutex);
        const auto status=state.transact(key,*t,snapshot,linux64_hostcall);
        IOLockUnlock(mutex);
        switch (status) {
        case XnuGate::ok:return kIOReturnSuccess;
        case XnuGate::offline:return kIOReturnOffline;
        case XnuGate::invalid:return kIOReturnBadArgument;
        case XnuGate::busy:return kIOReturnBusy;
        case XnuGate::transport:return kIOReturnIOError;
        }
        return kIOReturnError;
    }
    void stop(IOService *provider) override
    {
        IOLockLock(mutex);
        state.stop();
        IOLockUnlock(mutex);
        IOService::stop(provider);
    }
    void free() override
    {
        if (mutex) {IOLockFree(mutex);mutex=nullptr;}
        IOService::free();
    }
};
OSDefineMetaClassAndStructors(XnuDisplayNub,IOService)

extern "C" void xnu_display_publish(void)
{
    IOService *bus=IOService::getResourceService();
    if (!bus || !snapshot().valid()) return;
    XnuDisplayNub *nub=OSTypeAlloc(XnuDisplayNub);
    if (!nub) return;
    if (nub->init(nullptr) && nub->attach(bus)) {
        if (!nub->start(bus)) nub->detach(bus);
    }
    nub->release();
}
