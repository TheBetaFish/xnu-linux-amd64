/*
 * Copyright (c) 2026 Beringia contributors. All rights reserved.
 *
 * @APPLE_OSREFERENCE_LICENSE_HEADER_START@
 *
 * This file contains Original Code and/or Modifications of Original Code
 * as defined in and that are subject to the Apple Public Source License
 * Version 2.0 (the 'License'). You may not use this file except in
 * compliance with the License. The rights granted to you under the License
 * may not be used to create, or enable the creation or redistribution of,
 * unlawful or unlicensed copies of an Apple operating system, or to
 * circumvent, violate, or enable the circumvention or violation of, any
 * terms of an Apple operating system software license agreement.
 *
 * Please obtain a copy of the License at
 * http://www.opensource.apple.com/apsl/ and read it before using this file.
 *
 * The Original Code and all software distributed under the License are
 * distributed on an 'AS IS' basis, WITHOUT WARRANTY OF ANY KIND, EITHER
 * EXPRESS OR IMPLIED, AND APPLE HEREBY DISCLAIMS ALL SUCH WARRANTIES,
 * INCLUDING WITHOUT LIMITATION, ANY WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE, QUIET ENJOYMENT OR NON-INFRINGEMENT.
 * Please see the License for the specific language governing rights and
 * limitations under the License.
 *
 * @APPLE_OSREFERENCE_LICENSE_HEADER_END@
 */
/*
 * BERINGIA: the platform expert for a hosted x86_64 XNU.
 *
 * The hosted machine has no ACPI, PCI, HPET, IOAPIC or SMC (those belong to the Linux host), so AppleACPIPlatform and
 * friends cannot drive it. BeringiaPlatform is the minimal IODTPlatformExpert that matches the boot device tree the
 * loader provides (see loader/boot.c) and lets IOKit proceed: the base class sets gIOPlatform, processes the DT and
 * creates its nubs. Device support (CPUs, disk, console, ...) is added by the paravirtual kexts, not here.
 *
 * Matched through the built-in personality in iokit/KernelConfigTables.cpp with a higher probe score than
 * IOPanicPlatform, so IOKit picks it instead of panicking with "Unable to find driver for this platform".
 */
#include <IOKit/IOPlatformExpert.h>
#include <IOKit/IODeviceTreeSupport.h>
#include <IOKit/IONVRAM.h>
#include <IOKit/IOCPU.h>
#include <machine/machine_routines.h>
extern "C" void sysctl_unblock_osenvironment(void);
extern "C" {
#include <beringia_hosted.h>
}

/* XNULINUX 2026-12-12. One owned CPU without legacy host callbacks.
 * Keep the original IOCPU registration and platform matching mechanism.
 * The UTC source is the generation-bound host calendar, never a guest
 * buffer or a native RTC. No NVRAM or hardware identity is provided. */
#include <linux64/linux64.h>
extern "C" {
extern __attribute__((visibility("hidden"))) bool xnufusion_owned_bsp;
extern __attribute__((visibility("hidden"))) uint64_t xnufusion_bsp_idle_generation(void);
extern unsigned int max_cpus_from_firmware;
extern unsigned int max_ncpus;
}

/* XNULINUX: the owned-BSP no-NVRAM contract, recorded once in start()
 * before IORTC is published; read by IOKitInitializeTime(). */
static bool beringia_nvram_absent;
extern "C" __attribute__((visibility("hidden"))) bool xnufusion_platform_nvram_absent(void);

/* Private, closed R112 pair. The recipe checks build_dt(), xnu_boot.o
 * and the built-in catalogue before enabling this mode. A different loader
 * cannot opt in by simply omitting a node. Refuse contradictory DT data. */
extern "C" __attribute__((visibility("hidden"))) bool xnufusion_no_dt_nvram(void);
extern "C" __attribute__((visibility("hidden"))) bool
xnufusion_bsp_tree_without_nvram(IODTPlatformExpert *, IORegistryEntry *);

static bool
bsp_platform_available(void)
{
	return xnufusion_owned_bsp && !beringia_hosted() && !linux64_hook &&
	       max_cpus_from_firmware == 1 && max_ncpus == 1 && xnufusion_bsp_idle_generation();
}

static uint64_t
bsp_calendar_ns(void)
{
	uint64_t op = 0x584e555554433031ULL; /* XNUUTC01 */
	const uint64_t expected = xnufusion_bsp_idle_generation();
	uint64_t generation = expected, utc;

	if (!expected || !bsp_platform_available()) {
		__builtin_trap();
	}
	if (ml_get_interrupts_enabled()) {
		__asm__ volatile("int $0x80"
		    : "+a"(op), "+d"(generation), "=c"(utc)
		    : "D"((uint64_t)0), "S"((uint64_t)0) : "memory", "cc");
	} else {
		__asm__ volatile("sti\n\tint $0x80\n\tcli"
		    : "+a"(op), "+d"(generation), "=c"(utc)
		    : "D"((uint64_t)0), "S"((uint64_t)0) : "memory", "cc");
	}
	if (op || generation != expected || !utc || utc > 0x7fffffffffffffffULL ||
	    (uint64_t)(clock_sec_t)(utc / 1000000000ULL) != utc / 1000000000ULL) {
		__builtin_trap();
	}
	return utc;
}

/*
 * The hosted CPUs. On a Mac, AppleACPICPU (an IOCPU) registers each ACPI processor with the kernel
 * (ml_processor_register), and that IOCPU is the cpu_id every per-CPU platform hook gets: cpu_machine_init's
 * PE_cpu_machine_init panics without one. The hosted platform has no ACPI, so the platform expert makes one BeringiaCPU
 * per host CPU. Starting a CPU is the machine layer's job (cpu_start -> intel_startCPU -> i386_start_cpu, which asks the
 * host: BERINGIA_CALL_CPU_START) and so are IPIs (lapic_send_ipi -> BERINGIA_CALL_IPI): this class only exists and
 * keeps its state. Its shape follows xnulinux's XnuCPU (arm64).
 */
class BeringiaCPU : public IOCPU
{
	OSDeclareDefaultStructors(BeringiaCPU);
	const OSSymbol *fName;

public:
	bool
	initWithBoot(bool boot)
	{
		if (!IOCPU::init()) {
			return false;
		}
		fName = OSSymbol::withCStringNoCopy(boot ? "Beringia boot CPU" : "Beringia CPU");
		return fName != NULL;
	}
	void
	setRegistered(UInt32 number, processor_t processor)
	{
		setCPUNumber(number);
		machProcessor = processor;
	}
	virtual void free(void) APPLE_KEXT_OVERRIDE
	{
		OSSafeReleaseNULL(fName);
		IOCPU::free();
	}
	virtual void initCPU(bool boot) APPLE_KEXT_OVERRIDE
	{
		(void)boot;
		setCPUState(kIOCPUStateRunning);
	}
	virtual void quiesceCPU(void) APPLE_KEXT_OVERRIDE
	{
	}
	virtual kern_return_t startCPU(vm_offset_t start_paddr, vm_offset_t arg_paddr) APPLE_KEXT_OVERRIDE
	{
		(void)start_paddr;
		(void)arg_paddr;
		if (xnufusion_owned_bsp) {
			return KERN_NOT_SUPPORTED;
		}
		return KERN_SUCCESS;    /* not called on x86: cpu_start starts the CPU through the host */
	}
	virtual void haltCPU(void) APPLE_KEXT_OVERRIDE
	{
		setCPUState(kIOCPUStateStopped);
	}
	virtual const OSSymbol * getCPUName(void) APPLE_KEXT_OVERRIDE
	{
		return fName;
	}
};

OSDefineMetaClassAndStructors(BeringiaCPU, IOCPU);

/*
 * Bring-up (boot argument beringia_busy_report=1): name what keeps the IOKit registry busy. A user-space
 * IOKitWaitQuiet() (WindowServer's, for one) waits forever and says nothing; waitQuiet() (8020; 12377: waitQuietWithOptions) with a timeout of
 * at least 41 s prints the busy leaves ("busy timeout[n], (60s): 'name' (state,state), ...") each time it expires.
 */
__dead2
static void
beringia_busy_watch(void *, wait_result_t)
{
	IOSleep(60 * 1000);
	for (;;) {
		if (IOService::getServiceRoot()->waitQuiet(60ULL * NSEC_PER_SEC) == kIOReturnSuccess) {
			IOLog("BERINGIA: IOKit registry quiet\n");
			IOSleep(60 * 1000);
		}
	}
}

class BeringiaPlatform : public IODTPlatformExpert
{
	OSDeclareDefaultStructors(BeringiaPlatform);

public:
	/*
	 * IODTPlatformExpert is abstract only through these two. They are name lists, not optional pointers: returning
	 * NULL would make IODTFindMatchingEntries match every entry (and deleteList would delete the whole DT,
	 * /options included, which processTopLevel then needs). An empty string matches nothing: keep the whole DT.
	 */
	virtual const char * deleteList( void ) APPLE_KEXT_OVERRIDE { return ""; }
	virtual const char * excludeList( void ) APPLE_KEXT_OVERRIDE { return ""; }

	/*
	 * processTopLevel has already put the NVRAM service (here the IODTNVRAM stub) in /options' place in the
	 * device-tree plane, so createNubs meets it among the root's children. It is not a platform device, and a nub made
	 * from it copies its properties from the stub's dictionaryWithProperties(), which is NULL: an IOPlatformDevice
	 * with no property table, which faulted in getProperty, dictionaryWithProperties and serializeProperties in turn.
	 * (The generic excludeList skips "options" by name, but the stub no longer has a name property to match.)
	 */
	virtual IOService * createNub( IORegistryEntry * from ) APPLE_KEXT_OVERRIDE
	{
		if (OSDynamicCast(IODTNVRAM, from)) {
			return NULL;
		}
		return IODTPlatformExpert::createNub(from);
	}

	/*
	 * XNULINUX: matched by class and hosted state, not by a model name (no invented "Beringia1,1" identity): a kernel
	 * on hardware (no host entry) never takes this platform, and DP361's XNULegacyPlatform declines a hosted one.
	 * IODTPlatformExpert::probe would require an IONameMatch the personality no longer has (compareNames(NULL) is
	 * false), so its base's probe is taken.
	 */
	virtual IOService * probe(IOService *provider, SInt32 *score) APPLE_KEXT_OVERRIDE
	{
		if (xnufusion_owned_bsp ? !bsp_platform_available() : !beringia_hosted()) {
			return NULL;
		}
		return IOPlatformExpert::probe(provider, score);
	}

	/*
	 * Make a BeringiaCPU per host CPU (each under a "cpuN" nub of the platform) and bring them up in the order a Mac
	 * does: AppleACPICPU registers every CPU (start == FALSE), the CPU interrupt controller then announces the count
	 * (ml_set_max_cpus), and the CPUs are started in number order (start == TRUE; the topology is sorted once, at the
	 * first start). The order matters: announcing the count lets vm_commpage_init run, and the commpage records the
	 * CPU counts registration built up (machine_info.logical_cpu_max): announced first, it said 1, libmalloc made one
	 * magazine, and every process faulted on CPU 1's. Starting CPU 0 initializes the running boot CPU
	 * (cpu_machine_init); starting another one asks the host to run it and waits until it runs (intel_startCPU). A
	 * failure panics rather than boot with fewer CPUs than the host gave.
	 */
	void
	registerCPUs(unsigned int ncpus)
	{
		BeringiaCPU *cpu[BERINGIA_MAX_CPUS] = {};
		processor_t processor;
		unsigned int i;
		kern_return_t kr;
		char name[16];

		for (i = 0; i < ncpus; i++) {
			IOService *nub = OSTypeAlloc(IOService);

			cpu[i] = OSTypeAlloc(BeringiaCPU);
			snprintf(name, sizeof(name), "cpu%u", i);
			if (nub == NULL || !nub->init() || cpu[i] == NULL || !cpu[i]->initWithBoot(i == 0)) {
				panic("BERINGIA: cannot create CPU %u", i);
			}
			nub->setName(name);
			if (!nub->attach(this) || !cpu[i]->attach(nub) || !cpu[i]->start(nub)) {
				panic("BERINGIA: cannot attach CPU %u", i);
			}
			nub->release();         /* the registry holds it now */
			kr = ml_processor_register((cpu_id_t)cpu[i], i, &processor, i == 0, FALSE);
			if (kr != KERN_SUCCESS) {
				panic("BERINGIA: registering CPU %u: %d", i, kr);
			}
			cpu[i]->setRegistered(i, processor);
			cpu[i]->registerService();
		}
		ml_set_max_cpus(ncpus);
		for (i = 0; i < ncpus; i++) {
			kr = ml_processor_register((cpu_id_t)cpu[i], i, &processor, i == 0, TRUE);
			/* cpu_topology_start_cpu discards processor_start's return.
			 * Boot CPU initialization is synchronous and initCPU sets
			 * kIOCPUStateRunning before the call returns. */
			if (xnufusion_owned_bsp && (kr != KERN_SUCCESS || !processor ||
			    cpu[i]->getCPUState() != kIOCPUStateRunning)) {
				panic("BERINGIA: boot processor start failed (%d)", kr);
			}
			IOLog("BERINGIA: CPU %u %s (%d)\n", i, kr == KERN_SUCCESS ? "started" : "did not start", kr);
			cpu[i]->release();      /* the registry holds it now */
		}
	}

	/*
	 * The number of CPUs normally reaches the kernel from the CPU interrupt controller the ACPI platform sets up
	 * (IOCPUInterruptController::initCPUInterruptController -> ml_set_max_cpus). The hosted platform has none, so the
	 * platform expert registers the CPUs and announces their count itself (registerCPUs; without the count,
	 * vm_commpage_init, through ml_wait_max_cpus, blocks the bootstrap thread forever).
	 */
	virtual bool start(IOService *provider) APPLE_KEXT_OVERRIDE
	{
		unsigned int ncpus;
		if (xnufusion_owned_bsp) {
			if (!bsp_platform_available()) {
				return false;
			}
			ncpus = max_cpus_from_firmware;
		} else {
			ncpus = beringia_shared.ncpus ? beringia_shared.ncpus : 1;
		}

		if (!IODTPlatformExpert::start(provider)) {
			return false;
		}
		if (ncpus > BERINGIA_MAX_CPUS) {
			ncpus = BERINGIA_MAX_CPUS;
		}
		registerCPUs(ncpus);
		if (xnufusion_owned_bsp) {
			/* Publish only the clock we can read and leave the UUID unset.
			 * Record the verified loader and platform contract before
			 * IORTC; without it IOKitInitializeTime keeps its bounded wait. */
			beringia_nvram_absent = xnufusion_no_dt_nvram() &&
			    xnufusion_bsp_tree_without_nvram(this, provider);
			(void)bsp_calendar_ns();
			publishResource("IORTC", this);
			sysctl_unblock_osenvironment();
			return true;
		}
		/*
		 * IOKitInitializeTime waits (30 s each) for an RTC and for NVRAM. The time of day is the host's
		 * (getUTCTimeOfDay below), so the platform is the RTC. There is no NVRAM (IODTNVRAM is a stub): announce
		 * it as ready, as IOPlatformExpert::registerNVRAMController does once a real controller has registered.
		 */
		publishResource("IORTC", this);
		publishResource("IONVRAM");
		/* On x86, registerNVRAMController also publishes IOPlatformUUID. Do the same for the stub NVRAM path;
		 * gethostuuid() waits for this resource. The loader supplies /efi/platform/system-id, the property
		 * generatePlatformUUID() reads on x86 (/options belongs to the NVRAM stub, which hides its DT properties). */
		publishPlatformUUIDAndSerial();
		/* registerNVRAMController also unblocks hw.osenvironment (on Intel, in DEVELOPMENT builds): launchd's
		 * first sysctl of it waits for that. With no NVRAM controller, the platform must do it itself. */
		sysctl_unblock_osenvironment();
		{
			uint32_t report = 0;
			thread_t thread;

			if (PE_parse_boot_argn("beringia_busy_report", &report, sizeof(report)) && report &&
			    kernel_thread_start(&beringia_busy_watch, NULL, &thread) == KERN_SUCCESS) {
				thread_deallocate(thread);
			}
		}
		return true;
	}

	/* The time of day comes from the host; setting it is the host's business (WSL keeps it in sync). */
	virtual void getUTCTimeOfDay(clock_sec_t *secs, clock_nsec_t *nsecs) APPLE_KEXT_OVERRIDE
	{
		uint64_t s, ns;

		if (xnufusion_owned_bsp) {
			const uint64_t utc = bsp_calendar_ns();
			*secs = (clock_sec_t)(utc / 1000000000ULL);
			*nsecs = (clock_nsec_t)(utc % 1000000000ULL);
			return;
		}
		beringia_wallclock(&s, &ns);
		*secs = (clock_sec_t)s;
		*nsecs = (clock_nsec_t)ns;
	}
	virtual void setUTCTimeOfDay(clock_sec_t secs, clock_nsec_t nsecs) APPLE_KEXT_OVERRIDE
	{
		(void)secs;
		(void)nsecs;
	}
	virtual long getGMTTimeOfDay(void) APPLE_KEXT_OVERRIDE
	{
		clock_sec_t s;
		clock_nsec_t ns;

		getUTCTimeOfDay(&s, &ns);
		return (long)s;
	}
	virtual void setGMTTimeOfDay(long secs) APPLE_KEXT_OVERRIDE
	{
		(void)secs;
	}

	/*
	 * Host-to-kext events (beringia_device_event_register, ABI 5) for hosted kexts, which cannot import the kernel's
	 * non-KPI symbols: getPlatform()->callPlatformFunction("beringia_device_event_register", false, (void *)bit,
	 * handler, refcon, NULL). kIOReturnUnsupported from an older kernel means no events: the kext polls.
	 */
	virtual IOReturn callPlatformFunction(const OSSymbol *functionName, bool waitForFunction, void *param1,
	    void *param2, void *param3, void *param4) APPLE_KEXT_OVERRIDE
	{
		if (functionName && functionName->isEqualTo("beringia_device_event_register")) {
			if (xnufusion_owned_bsp) {
				return kIOReturnUnsupported;
			}
			int kr = beringia_device_event_register((unsigned int)(uintptr_t)param1,
			    (beringia_device_event_handler_t)param2, param3);

			return kr == KERN_SUCCESS ? kIOReturnSuccess :
			       kr == KERN_NO_SPACE ? kIOReturnExclusiveAccess : kIOReturnBadArgument;
		}
		return IODTPlatformExpert::callPlatformFunction(functionName, waitForFunction, param1, param2, param3,
		           param4);
	}

	/* There is no NVRAM on the hosted platform, and saving the panic log to it would wedge the machine; the host
	 * already captures the whole console (including the backtrace) synchronously to a file on the Windows side. */
	virtual IOByteCount savePanicInfo(UInt8 *buffer, IOByteCount length) APPLE_KEXT_OVERRIDE
	{
		(void)buffer;
		return xnufusion_owned_bsp ? 0 : length;
	}
};

OSDefineMetaClassAndStructors(BeringiaPlatform, IODTPlatformExpert);

/* Called also by the early DT assertion, before RTC publication. */
extern "C" __attribute__((visibility("hidden"))) bool
xnufusion_bsp_tree_without_nvram(IODTPlatformExpert *platform, IORegistryEntry *provider)
{
#if defined(XNUFUSION_R112_NO_NVRAM)
	if (!provider || !gIODTPlane || !bsp_platform_available() ||
	    platform != IOService::getPlatform() || !OSDynamicCast(BeringiaPlatform, platform) ||
	    provider != platform->getProvider()) {
		return false;
	}
	IORegistryEntry *root = IORegistryEntry::fromPath("/", gIODTPlane);
	IORegistryEntry *chosen = IORegistryEntry::fromPath("/chosen", gIODTPlane);
	IORegistryEntry *options = IORegistryEntry::fromPath("/options", gIODTPlane);
	bool ok = root == provider && chosen && chosen->getParentEntry(gIODTPlane) == root &&
	    !options && !chosen->getProperty("xnufusion,nvram") && !chosen->getProperty("nvram-proxy-data");
	OSSafeReleaseNULL(options);
	OSSafeReleaseNULL(chosen);
	OSSafeReleaseNULL(root);
	return ok;
#else
	(void)platform;
	(void)provider;
	return false;
#endif
}

/* IOKitInitializeTime() (IOStartIOKit.cpp), after a successful IORTC match.
 * Skip the IONVRAM wait only when, at this moment, the active platform is the
 * owned-BSP Beringia platform recorded above, the same healthy device tree
 * still agrees with our verified no-NVRAM contract, it
 * is the published IORTC and IONVRAM has not been published. Any other state,
 * including an unknown one or a slow service, answers false. */
extern "C" __attribute__((visibility("hidden"))) bool
xnufusion_platform_nvram_absent(void)
{
	BeringiaPlatform *platform = OSDynamicCast(BeringiaPlatform, IOService::getPlatform());
	IOService *resources = IOService::getResourceService();
	OSObject *rtc, *nvram;
	bool absent;

	if (!xnufusion_owned_bsp || !beringia_nvram_absent || !platform || !resources ||
	    !xnufusion_no_dt_nvram() || !xnufusion_bsp_tree_without_nvram(platform, platform->getProvider())) {
		return false;
	}
	rtc = resources->copyProperty("IORTC");
	nvram = resources->copyProperty("IONVRAM");
	absent = rtc == platform && nvram == NULL;
	OSSafeReleaseNULL(rtc);
	OSSafeReleaseNULL(nvram);
	return absent;
}
