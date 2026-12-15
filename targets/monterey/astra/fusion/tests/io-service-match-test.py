#!/usr/bin/env python3
"""Run the candidate's actual doServiceMatch body against deterministic host doubles.
No kernel headers or boot required. Scheduling points model interleavings, not real locks.
"""
import os
from pathlib import Path
import subprocess
import tempfile

SOURCE = Path(__file__).resolve().parents[1] / "xnu/IOService.cpp"

PRE = r"""
#include <cassert>
#include <cstdio>
using IOOptionBits = unsigned;
using SInt32 = int;
enum { kIOServiceFirstPublishState=1, kIOServiceRegisteredState=2,
       kIOServiceInactiveState=4, kIOServiceMatchedState=8, kIOServiceFirstMatchState=16,
       kIOServiceUserInvisibleMatchState=32, kIOServiceNeedConfigState=1,
       kIOServiceConfigRunning=2, kIOServiceConfigState=4, kIOServiceModuleStallState=8,
       kIOServiceUserUnhidden=16, kIOServiceNotifyEnable=1, kIOReturnSuccess=0 };
enum { gIOPublishNotification, gIOFirstPublishNotification, gIOMatchedNotification,
       gIOFirstMatchNotification, gIOMediaKey, gPhysicalInterconnectKey, gIOServicePlane,
       gVirtualInterfaceKey, gIOResourceMatchedKey, gIOBSDKey };
bool gIOServiceHideIOMedia=false, xnufusion_owned_bsp=true;
int gIOServiceRootMediaParent=0;
#define IOLog std::printf
#define OSSafeReleaseNULL(x) do { if(x) (x)->release(); (x)=nullptr; } while(0)
#define LOCKREADNOTIFY() do { assert(locked && !reading); reading=true; } while(0)
#define UNLOCKNOTIFY() do { assert(locked && reading); reading=false; } while(0)
struct Scenario {
    bool key=true, published=false, candidate=false, duplicate=false, disabled=false;
    bool nullFirst=false, nullAlways=false, failCopy=false, failInsert=false;
    bool failIter=false, failGet=false, failSet=false, reregister=false;
    bool late=false, generationChange=false, duringFind=false;
    int calls=0, copies=0, attempts=0, writes=0, matches=0, wakes=0, probes=0;
    bool recorded=false;
} t;
int live=0;
struct OSObject {
    OSObject(){ ++live; }
    virtual ~OSObject(){ --live; }
    void release(){ delete this; }
    bool isEqualTo(int){ return false; }
};
struct OSArray: OSObject {
    bool key;
    int kind;
    OSArray(bool k, int n=-1):key(k),kind(n){}
    unsigned getCount(){ return key?1:0; }
    unsigned getNextIndexOfObject(int n,int){ assert(n==gIOBSDKey); return key?0u:~0u; }
};
struct _IOServiceNotifier { int matching=1, state=1; } listener;
struct OSOrderedSet: OSObject {
    bool has=false;
    unsigned getCount(){ return unsigned(has); }
    bool setObject(_IOServiceNotifier *){ if(t.failInsert || has) return false; return has=true; }
    bool containsObject(_IOServiceNotifier *){ return has; }
} publishedSet;
struct OSIterator: OSObject {
    bool used=false;
    static OSIterator *withCollection(OSOrderedSet *s){
        assert(s==&publishedSet); return t.failIter?nullptr:new OSIterator;
    }
    _IOServiceNotifier *getNextObject(){
        if(used) return nullptr;
        used=true;
        listener.state=!t.disabled;
        return &listener;
    }
};
using OSCollectionIterator = OSIterator;
struct Notifications {
    OSOrderedSet *getObject(int){ return t.published?&publishedSet:nullptr; }
} notifications, *gNotifications=&notifications;
struct IOService;
struct Catalogue {
    OSOrderedSet *findDrivers(IOService *,int *);
    int getGenerationCount(){ return (t.generationChange && t.calls==1)?2:t.calls; }
} catalogue, *gIOCatalogue=&catalogue;
struct IOService {
    int __state[2]={0,kIOServiceNeedConfigState};
    int busy=1;
    bool locked=false, reading=false;
    void lockForArbitration(){ assert(!locked); locked=true; }
    void unlockForArbitration(){ assert(locked && !reading); locked=false; }
    void _adjustBusy(int d){ assert(locked && d==-1 && busy==1); busy+=d; }
    void scheduleTerminatePhase2(){ assert(locked); }
    IOService *getMetaClass(){ return this; }
    void addInstance(IOService *){}
    bool metaCast(int){ return false; }
    bool hasParent(int){ return false; }
    OSObject *copyProperty(int,int){ return nullptr; }
    OSArray *copyNotifiers(int k,int flag,unsigned){
        assert(locked);
        __state[0]|=flag;
        return new OSArray(false,k);
    }
    void invokeNotifiers(OSArray **p){
        assert(!locked);
        if(!*p) return;
        if((*p)->kind==gIOMatchedNotification){
            ++t.matches;
            if(t.recorded) ++t.wakes;
        }
        OSSafeReleaseNULL(*p);
    }
    OSArray *copyPropertyKeys(){ ++t.copies; return t.failCopy?nullptr:new OSArray(t.key); }
    bool matchPassive(int,int){ assert(locked && reading); return t.key; }
    void registerDuringPass(){
        assert(!locked && (__state[1]&kIOServiceConfigRunning));
        __state[1]|=kIOServiceNeedConfigState;
    }
    int getResources(){
        assert(!locked);
        if(t.calls==1){
            if(t.late) t.key=true;
            if(t.reregister) registerDuringPass();
        }
        return t.failGet ? -1:0;
    }
    void probeCandidates(OSOrderedSet *s){
        assert(!locked && s->getCount());
        ++t.probes; s->release();
    }
    bool setProperty(int k,OSArray *a){
        assert(locked && k==gIOResourceMatchedKey);
        ++t.attempts;
        if(t.failSet) return false;
        ++t.writes;
        t.recorded=a->key;
        return true;
    }
    void doServiceMatch(IOOptionBits);
} *gIOResources=nullptr, *gIOUserResources=nullptr;
OSOrderedSet *Catalogue::findDrivers(IOService *s,int *gen){
    ++t.calls;
    assert(t.calls<=3 && !s->locked);
    if(t.duringFind && t.calls==1) s->registerDuringPass();
    if(t.nullAlways || (t.nullFirst && t.calls==1)) return nullptr;
    *gen=t.calls;
    auto *result=new OSOrderedSet;
    result->has=t.candidate || t.duplicate;
    return result;
}
"""
POST = r"""
int main(){
    int count=0;
    auto run=[&](const char *name,int matches,int writes,int wakes,int probes=0,
                 int calls=1,int flags=0,int role=0){
        std::printf("case %s\n",name);
        IOService service;
        gIOResources=role==2?nullptr:&service;
        gIOUserResources=role==2?&service:nullptr;
        xnufusion_owned_bsp=role!=1;
        if(flags==1) service.__state[0]|=kIOServiceInactiveState;
        if(flags==2) service.__state[1]|=kIOServiceModuleStallState;
        service.doServiceMatch(0);
        assert(!service.locked && !service.reading && service.busy==0);
        assert(!(service.__state[1]&(kIOServiceNeedConfigState|kIOServiceConfigRunning|kIOServiceConfigState)));
        assert(t.calls==calls && t.matches==matches && t.writes==writes);
        assert(t.wakes==wakes && t.probes==probes);
        assert(t.attempts==writes+int(t.failSet));
        assert(bool(service.__state[0]&kIOServiceMatchedState)==bool(matches));
        assert(live==1); // global publishedSet only
        ++count;
        t=Scenario{};
    };
    run("empty catalogue",1,1,1);
    t.key=false; run("no IOBSD",1,1,0);
    t.published=true; run("publish notifier",1,1,1,1);
    t.published=t.disabled=true; run("disabled notifier",1,1,1);
    t.published=t.duplicate=true; run("duplicate notifier",1,1,1,1);
    t.candidate=true; run("driver",1,1,1,1);
    t.published=t.failIter=true; run("iterator failure",0,0,0);
    t.published=t.failInsert=true; run("insertion failure",0,0,0);
    t.failCopy=true; run("copy failure empty",0,0,0);
    t.failCopy=t.candidate=true; run("copy failure driver",0,0,0,1);
    t.failGet=true; run("getResources failure empty",0,0,0);
    t.failGet=t.candidate=true; run("getResources failure driver",0,0,0);
    t.failSet=true; run("property write failure",0,0,0);
    t.nullAlways=true; run("NULL without new work",0,0,0);
    t.nullFirst=t.duringFind=true; run("registration during NULL",1,1,1,0,2);
    t.duringFind=true; run("registration during lookup",1,1,1,0,2);
    t.generationChange=true; run("generation changed",1,1,1,0,2);
    t.key=false; t.published=t.late=true; run("late key pending registration",1,1,0);
    t.key=false; t.published=t.late=t.generationChange=true; run("late key catalogue retry",1,1,0,0,2);
    t.key=false; t.published=t.late=t.reregister=true; run("late key re-registered",1,1,1,1,2);
    run("inactive",0,0,0,0,1,1);
    run("module stall",0,0,0,0,1,2);
    run("other BSP",1,0,0,0,1,0,1);
    run("user resources",1,0,0,0,1,0,2);
    std::printf("PASS %d host scenarios, simulated notifications and waiter\n", count);
}
"""

def main():
    source = SOURCE.read_text()
    start = source.index("void\nIOService::doServiceMatch( IOOptionBits options )\n{")
    end = source.index("\nUInt32\nIOService::_adjustBusy", start)
    with tempfile.TemporaryDirectory(prefix="ioservice-") as tmp:
        cpp, exe = Path(tmp)/"match.cpp", Path(tmp)/"match"
        cpp.write_text(PRE + source[start:end] + POST)
        subprocess.run([os.environ.get("CXX", "c++"), "-std=c++17",
                        "-DXNUFUSION_DEVELOPMENT", str(cpp), "-o", str(exe)],
                       check=True, cwd=tmp, timeout=45)
        subprocess.run([str(exe)], check=True, cwd=tmp, timeout=10)

if __name__ == "__main__":
    main()
