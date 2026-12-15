#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-only
"""Compile the actual wait decision and platform queries with small host doubles."""
import subprocess, tempfile
from pathlib import Path
x = Path(__file__).resolve().parents[1] / 'xnu'
def body(name, start, end):
    text = (x/name).read_text()
    i = text.index(start)
    return text[i:text.index(end,i)] + '\n'

cpp = r"""
#include <cassert>
#include <cstdio>
#include <cstring>
#define OSSafeReleaseNULL(x) do { if (x) (x)->release(); (x)=nullptr; } while (0)
#define OSDynamicCast(c,o) dynamic_cast<c*>(o)
#define IOLog(...) ((void)0)
struct mach_timespec_t { int tv_sec, tv_nsec; };
int scenario, refs, nrtc, nnv, cal;
int max_ncpus=1, max_cpus_from_firmware=1;
bool xnufusion_owned_bsp, beringia_nvram_absent, linux64_hook, gIOOptionsEntry, gIODTPlane;
bool beringia_hosted(){return scenario==1;}
int xnufusion_bsp_idle_generation(){return scenario!=2;}
void clock_initialize_calendar(){++cal;}
struct OSObject {
 virtual ~OSObject()=default;
 void release(){assert(--refs>=0);}
};
template <typename T> T* hold(T* p){if(p) ++refs;return p;}
struct IORegistryEntry: OSObject {
 static IORegistryEntry* fromPath(const char*,int);
 IORegistryEntry* getParentEntry(int);
 bool getProperty(const char* key){return (scenario==3 && !strcmp(key,"xnufusion,nvram")) ||
     (scenario==4 && !strcmp(key,"nvram-proxy-data"));}
} root, chosen, extra;
IORegistryEntry *IORegistryEntry::fromPath(const char* k,int) {
 if(!strcmp(k,"/")) return scenario==5?nullptr:hold(&root);
 if(!strcmp(k,"/chosen")) return scenario==6?nullptr:hold(&chosen);
 assert(!strcmp(k,"/options")); return scenario==7?hold(&extra):nullptr;
}
IORegistryEntry *IORegistryEntry::getParentEntry(int){return scenario==8?&extra:&root;}
struct OSDictionary{bool nv;};
struct IOService: IORegistryEntry {
 static IOService *getPlatform();
 static IOService *getResourceService();
 OSObject *copyProperty(const char* k);
 static OSDictionary *resourceMatching(const char *k){
   bool nv=!strcmp(k,"IONVRAM"); assert(nv || !strcmp(k,"IORTC"));
   if((!nv && scenario==9)||(nv && scenario==10))return nullptr;
   return new OSDictionary{nv};
 }
 static IOService *waitForService(OSDictionary* d,mach_timespec_t *t){
   assert(d && t->tv_sec==30 && t->tv_nsec==0);
   bool nv=d->nv;delete d;
   if(nv)++nnv;else ++nrtc;
   return !nv && scenario==11?nullptr:getResourceService();
 }
} resources;
struct IODTPlatformExpert:IOService{
 IORegistryEntry *getProvider(){return scenario==12?&extra:&root;}
} other;
struct BeringiaPlatform:IODTPlatformExpert{} bsp;
IOService *IOService::getPlatform(){if(scenario==13)return &other;return &bsp;}
IOService *IOService::getResourceService(){return scenario==14?nullptr:&resources;}
OSObject *IOService::copyProperty(const char* k){
 if(!strcmp(k,"IORTC")){ if(scenario==15)return hold(&other);return hold(&bsp); }
 assert(!strcmp(k,"IONVRAM"));return scenario==16?hold(&extra):nullptr;
}
"""
cpp += body('BeringiaPlatform.cpp','static bool\nbsp_platform_available', 'static uint64_t\nbsp_calendar')
cpp += body('IOPlatformExpert.cpp','static bool xnufusion_dt_empty;', '#endif')
cpp += body('BeringiaPlatform.cpp','extern "C" __attribute__((visibility("hidden"))) bool\nxnufusion_bsp_tree_without_nvram(IODTPlatformExpert *platform', '/* IOKitInitializeTime() (IOStart')
cpp += body('BeringiaPlatform.cpp','extern "C" __attribute__((visibility("hidden"))) bool\nxnufusion_platform_nvram_absent(void)\n{','\n}') + '}\n'
cpp += body('IOStartIOKit.cpp','static bool\nIOKitWaitForResource','void\niokit_post_constructor_init')
cpp += r"""
int main(){
 for(scenario=0;scenario<25;++scenario) {
    nrtc=nnv=cal=0;
    xnufusion_controller_seen=scenario==17;gIOOptionsEntry=scenario==18;
    xnufusion_dt_empty=scenario!=19;beringia_nvram_absent=scenario!=20;
    gIODTPlane=scenario!=21;xnufusion_owned_bsp=scenario!=22;
    linux64_hook=scenario==23;max_ncpus=scenario==24?2:1;
    if(scenario==10) xnufusion_controller_seen=true;
    IOKitInitializeTime();
    bool skip=false;
#ifdef XNUFUSION_R112_NO_NVRAM
    skip=scenario==0;
#endif
    assert(nrtc==(scenario!=9) && nnv==(!skip && scenario!=10));
    assert(refs==0 && cal==1);
 }
}
"""
with tempfile.TemporaryDirectory() as d:
    for flag in ([],['-DXNUFUSION_R112_NO_NVRAM=1']):
        exe=Path(d)/'test'
        subprocess.run(['c++','-std=c++17','-x','c++',*flag,'-','-o',exe],input=cpp,text=True,check=True)
        subprocess.run([exe],check=True)
print('PASS 2 x 25 scenarios, simulated registry, controller, RTC and calendar')
