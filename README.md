# XNULINUX x86_64

<p align="center">
  <img src="docs/assets/xnulinux-logo.svg" alt="XNULINUX mascot" width="128">
</p>

**XNU for the PC. One platform, multiple XNU versions, Intel and AMD.**

**Your PC. Your kernel. Your freedom.**

*GNU's Not Unix. XNU's Not Unix. XNU is not Linux. Hence XNULINUX.*

A PC is a perfectly good computer. Why make it pretend to be a Mac? XNULINUX x86_64 is an independent project derived from [AFK-surf/xnulinux](https://github.com/AFK-surf/xnulinux). We adapt XNU and Darwin to ordinary Intel and AMD PCs. Linux owns the physical devices and provides drivers. The Foreign Kernel Interface (FKI) connects it to a separate XNU kernel, where Mach and BSD belong.

**[Start building](#astra-from-a-clone-to-the-recovery-iso) · [Current status](#current-status) · [Architecture](docs/architecture.md) · [Hardware](docs/hardware-compatibility.md) · [Public tests](tests/README.md) · [Distribution policy](LICENSES/README.md) · [Project portal](https://xnulinux.mikorist.com/)**

<a id="current-development-status"></a>

## Astra: from a clone to the Recovery ISO

**Start here if you want to continue the development, not just read the reports.** You do not need the original maintainer's disk to inspect the sources and run the public component checks. You do need additional locally reconstructed inputs before you can reproduce the last ISO.

On Linux, use Git, Python 3.11+, Bash, GNU patch, GCC, binutils, Perl, make, GCC sanitizer runtimes, OpenSSL and zlib development headers. Clone into a new directory.

```sh
git clone https://github.com/mikorist/xnulinux-x86_64.git
cd xnulinux-x86_64/targets/monterey/astra
python3 -IB check-clone.py
python3 -IB restore.py --out "$HOME/astra-src"
python3 -IB build.py --tree "$HOME/astra-src" --check
```

Choose an unused path for `astra-src`. These commands restore the source and check the recorded build plan. They do not produce a bootable ISO.

| Step | Source and instructions | Result or required input |
| --- | --- | --- |
| 1. Kernel | [History and profiles](targets/monterey/astra/HISTORY.md), [compiler inputs](targets/monterey/astra/tools), [build](targets/monterey/astra/build.py), [link](targets/monterey/astra/link.py) | Restore and reproduce the common Monterey 8020.140.41 XNU, including all 1,118 R112 inputs. |
| 2. Linux | [Exact Liquorix packages](targets/monterey/astra/bootstrap/liquorix/packages.json), [FKI stages](targets/monterey/astra/bootstrap/fki-history/README.md), [Linux overlay](targets/monterey/astra/linux-overlay) | Start from the recorded MX AHS kernel and headers. Reconstruct the matched built-in FKI; do not replace it with an arbitrary Linux kernel. |
| 3. Pair | [Loader](targets/monterey/astra/loader), [binding](targets/monterey/astra/binding), [module recipe](targets/monterey/astra/fusion/recipes/astra-xnu-module.sh) | One verified XNU, loader, built-in FKI and module set. |
| 4. Parent media | [Runtime bootstrap](targets/monterey/astra/bootstrap/README.md), [terminal recipe](targets/monterey/astra/bootstrap/media/terminal/boot/pack.py), [host reader and display](targets/monterey/astra/host) | Reconstruct the verified terminal runtime and parent ISO from local inputs. |
| 5. Astra ISO | [Media packer](targets/monterey/astra/fusion/recipes/make-astra-media.py), [MAPS changes](targets/monterey/astra/diagnostics/maps), [last owner recipe](targets/monterey/astra/bootstrap/owner-templates/maps-review/owner-monterey.sh.in) | Assemble and verify the matched development media, `xnu-fusion-astra1-monterey-x86_64.iso`. The historical owner recipe still needs its prior build and media inputs. |
| 6. Continue | [Latest boot and next task](targets/monterey/astra/NEXT.md), [experiment record](targets/monterey/astra/EXPERIMENTS.md) | Original launchd observed; EINVAL in XNUURET1, not a completed graphical Recovery. |

[**Full clone-to-ISO reconstruction guide**](docs/astra-reproduction.md) gives exact commands, the input checklist and the original order of the owner recipes. [Stage guide](targets/monterey/astra/STAGES.md) · [Every recipe and source by role](targets/monterey/astra/FILES.md) · [Offline restore and build history](targets/monterey/astra/HISTORY.md).

**What is still missing?** No complete independent fresh-clone rebuild has passed. Two IIG headers block three slots, toolchain reconstruction is incomplete, and the historical incremental recipes still require verified earlier outputs. Private media and proprietary Apple software are excluded. Do not remove the identity or protection checks to fill those gaps. There is no one-command installer or finished Recovery desktop in this repository.

## Current Status

**December 15, 2026 | Astra 1: original Monterey launchd.** The common R112 XNU mounts the verified owner 21G83 BaseSystem through md0 with copy-on-write, starts Apple's original launchd and reports System Integrity Protection engaged. The best run reached the data-protection announcement; the latest diagnostic run stopped at XNUURET1 dispatch with -EINVAL. This is a development milestone, not a graphical Recovery or installation pass. [Current report](research/2026-12/dp361-interim/reports/2026-12-15-astra-source-and-recovery.md) · [Next engineering task](targets/monterey/astra/NEXT.md) · [Full source history guide](targets/monterey/astra/HISTORY.md).

**Previous milestone, December 14, 2026 | R112 optimized.** The optimized R112 development image reaches a complete Darwin prompt 12.448396 seconds after GRUB selection, executes a real command and displays the next prompt at 12.787253 seconds in one private Intel QEMU/KVM run. Both former thirty-second IOKit waits are absent. Linux remains running beneath XNU through FKI; actual project-owned PID 1, Mach IPC, PTY and HFS+ file access remain functional. These are host receive times from GRUB selection in KVM, not physical power-on or macOS desktop times. The earlier 69.284564-second banner used a different start and end boundary. No exact speedup ratio or physical performance claim.

![Darwin terminal and file browser, actual standalone guest output](docs/evidence/screenshots/dp361-darwin-desktop-file-read.png)

The image above remains the R94 standalone control, not today's Fusion output.

| Environment | Evidence |
| --- | --- |
| Original Monterey Recovery, Intel KVM | HFS root, original Apple launchd and SIP; best run data-protection notice, latest URET refusal. No graphical Recovery. |
| Fusion private GRUB/KVM | R112 optimized: real first command and returned prompt in 12.787253 s; PID 1, Mach IPC, PTY, HFS+ and shell exit 0. Controlled drain unqualified. |
| Standalone Darwin | Intel/AMD TCG: real PTY shell and two-window development desktop, 14 verified frames. |
| Hosted and physical PC | Separate runtime qualification remains open. |

**Next:** Resolve the first failed FKI user-return or map transition without weakening admission. Finish original Monterey Recovery, then qualify graphical operation, storage, networking, installation and hardware acceleration. Keep the optimized terminal baseline. KC and production DIRECT remain HOLD. [Engineering report](research/2026-12/dp361-interim/reports/2026-12-14-fusion-optimized-terminal-r112.md) · [Standalone desktop report](research/2026-12/dp361-interim/reports/2026-12-12-darwin-terminal-and-two-window-desktop.md) · [Qualification matrix](docs/qualification-matrix.md#current-status) · [Machine-readable status](PROJECT-STATE.json).

<a id="intended-architecture"></a>
<a id="project-philosophy"></a>

<a id="beyond-a-conventional-port"></a>

## Two development paths

**Adapt XNU to the PC, not the PC to the Mac.**

**XNU Fusion** targets a physical PC booted through GNU GRUB into stock Liquorix. Linux owns the hardware, memory loans and drivers. The intended path continues through FKI and the XNU loader to Monterey and its Darwin userspace. Hosted and Fusion share implementation work; qualify each deployment independently.

**XNULINUX Hosted** starts from an existing Linux installation. It shares the XNU kernel and host-service interfaces with Fusion. Each target still needs its own evidence for startup, resource ownership and shutdown.

![Target startup paths for Hosted and physical Fusion](docs/assets/shared-deployment-paths.svg)

**Standalone** is the independent XNU kernel test path. It can exercise root mount, process creation and traps in QEMU without requiring the Linux execution handoff. The archived PID 1 screenshots identify the particular kernel and CPU model.

[Shared components and upstream provenance](docs/architecture.md#shared-components-and-upstream-provenance) · [Standalone captures](research/2026-12/dp361-interim/README.md#one-kernel-two-machines) · [Hardware evidence](docs/hardware-compatibility.md).

<a id="source-availability-and-research-documentation"></a>

## What We Distribute

Public material includes reviewed project source, patches, build tools, component tests and documentation. Eligible components include source-built XNU and Darwin software, FKI, the loader and Linux integration. Each distributed file needs a verified origin, applicable terms and the required notices or corresponding source. A lab build or firmware image does not automatically qualify for release. [Full distribution policy](LICENSES/README.md#what-we-distribute).

## What We Never Distribute

XNULINUX excludes proprietary Apple software from Git history, releases, CI artifacts, Hosted packages, firmware archives, Fusion media and the website, including all nested archives and disk images. This covers Apple Recovery and `BaseSystem.dmg`, IPSWs, installers, proprietary launchd and dyld, libraries and frameworks, dyld shared caches, kexts, kernelcache, proprietary kernel collections, AMFI and Sandbox binaries, trust caches, cryptex contents, and macOS System and Data volumes. [Canonical exclusions](LICENSES/README.md#what-we-never-distribute).

## User-Supplied Apple Software

XNULINUX does not include macOS. Any proprietary Apple components are independently supplied by the user under the applicable license. Section 2J of the standard Monterey license restricts installation, use and execution of the Apple Software on non-Apple-branded computers, including enabling others to do so. XNULINUX grants no Apple license. Open Darwin development can proceed entirely separately. [User-supplied input policy](LICENSES/README.md#user-supplied-apple-software) · [Apple Monterey license](https://www.apple.com/legal/sla/docs/macOSMonterey.pdf).

<a id="documentation-and-research-archive"></a>

## Start here

Run the [public component tests](docs/getting-started.md#what-you-can-run-today) on Linux with a compiler and Python. They run as an ordinary user and need no Apple image. The [build reference](docs/build.md) distinguishes these commands from research builds whose full inputs are not in this checkout.

- [Getting started](docs/getting-started.md) · [FAQ](docs/faq.md) · [Documentation](docs/README.md)
- [Developer source map](docs/source-map.md) · [Engineering evidence](docs/evidence/README.md) · [Contributing](CONTRIBUTING.md) · [Security](SECURITY.md)
- [AI Kernel Engineering Handbook](WORKING_FOLDER/README.md) · [AI methodology and maintainer responsibilities](AI-METHODOLOGY.md)
- [Research journal](research/README.md) · [Monograph](research/monograph/README.md) · [Changelog](CHANGELOG.md) · [Discussions](https://github.com/mikorist/xnulinux-x86_64/discussions)

**One human. Three AI services. A distributed engineering lab.** The maintainer assigns implementation and review, checks the evidence and decides what ships. The handbook follows that work from an isolated experiment to a reproducible result.

## Press

Liam Proven covered the original ARM64 project for *The Register* on December 3, 2026, with a mention of the independent x86_64 project. [Article](https://www.theregister.com/applications/2026/12/03/xnu-linux-macos-running-under-arm64-linux/5313707) · [Press and media](https://xnulinux.mikorist.com/press/).

<a id="dp361-the-road-to-a-desktop"></a>

<a id="evidence-and-demonstrations"></a>
<a id="incremental-public-development"></a>

## Research update

The [R112 optimized terminal report](research/2026-12/dp361-interim/reports/2026-12-14-fusion-optimized-terminal-r112.md) records the measured functional continuation. The [first terminal report](research/2026-12/dp361-interim/reports/2026-12-14-fusion-first-darwin-terminal-r112.md) retains the earlier result. The [earlier December 14 root and init loader report](research/2026-12/dp361-interim/reports/2026-12-14-fusion-darwin-root-and-init-loader.md) preserves the preceding failed boundary. The [December 13 report](research/2026-12/dp361-interim/reports/2026-12-13-fusion-late-monterey-startup.md) preserves the earlier startup observations.

The [December 12 desktop report](research/2026-12/dp361-interim/reports/2026-12-12-darwin-terminal-and-two-window-desktop.md) records actual standalone Darwin terminal and desktop execution plus the R93 and R95 provider builds. The [earlier BSP execution report](research/2026-12/dp361-interim/reports/2026-12-12-monterey-bsp-execution-boundary.md) preserves the earlier boundary.

<a id="earlier-research-dp017-to-dp356"></a>

<details>
<summary><strong>Earlier research and engineering history (CP / DP)</strong></summary>

These are historical snapshots, not the current development target. Original test scopes and failures remain in the reports. [Complete research journal](research/README.md) · [Earlier DP361 reports](research/2026-12/dp361-interim/README.md#dated-reports-within-dp361) · [Engineering history](ENGINEERING-HISTORY.md).

### Earlier DP361 reports

- [December 9, 2026: Shared Monterey Module Integration, results 88-90](research/2026-12/dp361-interim/reports/2026-12-09-shared-monterey-module-integration.md).

- [December 8, 2026: XNU Fusion, The first bootstrap return, results 81-87](research/2026-12/dp361-interim/reports/2026-12-08-xnu-fusion-the-first-bootstrap-return.md)

- [December 6, 2026: XNU Fusion, The bootstrap boundary, results 71-80](research/2026-12/dp361-interim/reports/2026-12-06-xnu-fusion-the-bootstrap-boundary.md)
- [December 6, 2026: XNU Fusion, Building the kernel, results 61-70](research/2026-12/dp361-interim/reports/2026-12-06-xnu-fusion-building-the-kernel.md)
- [December 6, 2026: XNU Fusion, Toward bootstrap, results 61-64 and open 65](research/2026-12/dp361-interim/reports/2026-12-06-xnu-fusion-toward-bootstrap.md)
- [December 5, 2026: XNU Fusion, Code and ownership, results 51-60](research/2026-12/dp361-interim/reports/2026-12-05-xnu-fusion-code-and-ownership.md)
- [December 5, 2026: XNU Fusion, Stop before you free, results 41-50](research/2026-12/dp361-interim/reports/2026-12-05-xnu-fusion-stop-before-free.md)
- [December 5, 2026: XNU Fusion, Linux owns the machine, results 31-40](research/2026-12/dp361-interim/reports/2026-12-05-xnu-fusion-linux-owns-machine.md)
- [December 5, 2026: XNU Fusion address ownership and entry, results 21-30](research/2026-12/dp361-interim/reports/2026-12-05-xnu-fusion-address-entry.md)
- [December 5, 2026: XNU Fusion memory, ownership and CPU context, results 11-20](research/2026-12/dp361-interim/reports/2026-12-05-xnu-fusion-memory-context.md)
- [December 5, 2026: XNU Fusion and FKI v5, results 1-10](research/2026-12/dp361-interim/reports/2026-12-05-xnu-fusion-fki-v5.md)

### Earlier DP chronology (DP017 to DP356)

<a id="research-update-dp317-to-dp336"></a>
<a id="research-update-dp197-to-dp216"></a>
<a id="research-update-dp177-to-dp196"></a>
<a id="research-update-dp157-to-dp176"></a>
<a id="research-update-dp137-to-dp156"></a>
<a id="research-update-dp117-to-dp136"></a>
<a id="research-update-dp097-to-dp116"></a>
<a id="research-update-dp077-to-dp096"></a>
<a id="research-update-dp057-to-dp076"></a>
<a id="research-update-dp037-to-dp056"></a>
<a id="research-update-dp017-to-dp036"></a>

- [DP337 to DP356](research/2026-12/updates-1336-1355/README.md)
- [DP317 to DP336](research/2026-12/updates-1316-1335/README.md)
- [DP297 to DP316](research/2026-12/updates-1296-1315/README.md)
- [DP277 to DP296](research/2026-12/updates-1276-1295/README.md)
- [DP257 to DP276](research/2026-12/updates-1256-1275/README.md)
- [DP237 to DP256](research/2026-12/updates-1236-1255/README.md)
- [DP217 to DP236](research/2026-12/updates-1216-1235/README.md)
- [DP197 to DP216](research/2026-12/updates-1196-1215/README.md)
- [DP177 to DP196](research/2026-12/updates-1176-1195/README.md)
- [DP157 to DP176](research/2026-12/updates-1156-1175/README.md)
- [DP137 to DP156](research/2026-12/updates-1136-1155/README.md)
- [DP117 to DP136](research/2026-12/updates-1116-1135/README.md)
- [DP097 to DP116](research/2026-11/updates-1096-1115/README.md)
- [DP077 to DP096](research/2026-11/updates-1076-1095/README.md)
- [DP057 to DP076](research/2026-11/updates-1056-1075/README.md)
- [DP037 to DP056](research/2026-11/updates-1036-1055/README.md)
- [DP017 to DP036](research/2026-11/updates-1016-1035/README.md)

### Selected archived findings

#### Research update: DP337 to DP356

DP337-DP356: actual Intel FPU refresh and immutable AMD FPU generations established scoped ownership behavior. DP343 separates vendor microcode routing. DP349 removes fixed ACPI fixture addresses; DP350 adds a scoped native RDSEED fallback and DP351 observes timer return across explicit Ryzen i440fx 10.x models, with absent RDSEED failing closed. DP353 constructs canonical CPU/VMM backing before interrupts; DP354 retains Intel and AMD controls and DP355 independently observes canonical construction and timer return on Ryzen. Public pointers stay null and original AMD admission remains closed. DP356 screens 86 installed explicit host/model combinations: 78 complete at least once across 95 attempts, with ten width-only TSC rejections isolated. Older CPU and clock preview failures remain separate. At that reporting boundary, DP311 was the active scoped candidate; DP353 was an experimental reference, not a promoted kernel. No physical, SMP, hosted, public AMD refresh or applied mitigation qualification; all five P0 HOLDs remain open. [Chronology](research/2026-12/updates-1336-1355/README.md). [Previous cycle: DP317-DP336](research/2026-12/updates-1316-1335/README.md).

#### Research update: DP297 to DP316

DP297-DP316: native Milan TCG UP reached SYSCTL, project PRNG/crypto/pthread, IOKit and EARLY_BOOT. DP310 observed one complete natural LAPIC timer cycle, EOI and resumed bootstrap with interrupts enabled on one development host; DP311 adopted that exact image with scoped controls. Same-image Intel commpage returned; AMD reached the original public CPU admission rejection. DP315 observed two threads interleaving construction of the same unpublished CPU record. DP316 validated a separate private post-FPU record before original interrupt enable. At that reporting boundary, DP311 was the active scoped candidate. Public AMD CPU/VMM admission, historical clock epoch, repeated and both-host timer qualification, physical/hosted execution and all five P0 HOLDs remain open. [Chronology](research/2026-12/updates-1296-1315/README.md). [Previous cycle: DP277-DP296](research/2026-12/updates-1276-1295/README.md).

#### Research update: DP277 to DP296

DP277-DP296: the native Milan TCG UP path returned from lowmem and machine initialization, measured the LAPIC clock, completed original clock initialization, then reached the first bootstrap thread and THREAD_CALL. KDP exposed a public CPU admission dependency. A naturally expired LAPIC timer was pending with IF clear; no handler delivery occurred. DP296 integrates clean construction of unpublished CPU metadata with exact-image native, legacy and Intel controls. Public CPU refresh, ordinary AMD admission and timer delivery remain open, as do all five P0 HOLDs. [Chronology](research/2026-12/updates-1276-1295/README.md). [Previous cycle: DP257-DP276](research/2026-12/updates-1256-1275/README.md).

#### Research update: DP257 to DP276

DP257-DP276: original OSLOG, MACH_IPC and mapping reserve initialization returned on Milan TCG UP. Native diagnostic CPU display, LAPIC, topology, VMM, FPU/XSAVE, clock configuration, MTRR and PAT boundaries were observed, with actual legacy-context rejections retained. DP276 records native and legacy PAT readback and original return, reaching lowmem entry; exact-image Intel owned PID 1 controls passed and ordinary AMD still rejects. All five P0 HOLDs remain open. [Chronology](research/2026-12/updates-1256-1275/README.md). [Previous cycle: DP237-DP256](research/2026-12/updates-1236-1255/README.md).

#### Research update: DP237 to DP256

DP237-DP256: the unchanged DP225 diagnostic kernel completed original ZALLOC, VM bootstrap, PERCPU, LOCKS and CODESIGNING initialization on Milan TCG UP. A legal VM map entry free and magazine reuse exposed a wrong observer invariant, not a demonstrated kernel defect. DP256 verifies credential ownership, allocated bitmap state and sampled RO/NX page permissions, reaching OSLOG dispatch. All five P0 HOLDs remain open. [Chronology](research/2026-12/updates-1236-1255/README.md). [Previous cycle: DP217-DP236](research/2026-12/updates-1216-1235/README.md).

#### Research update: DP217 to DP236

DP217-DP236: original Milan TCG UP VM iterator exhaustion and pmap_startup/VM bootstrap returns, a rejected zone entropy contract followed by a reviewed correction and exact-image Intel PID 1 controls, then original zone, VM object/map, KMEM and pmap_init returns. DP236 reconciles 1,536 pages as 1,068 PV pages, five page-table pages and 463 local free pages. All five P0 HOLDs remain open. [Chronology](research/2026-12/updates-1216-1235/README.md). [Previous cycle: DP197-DP216](research/2026-12/updates-1196-1215/README.md).

### Earlier milestones and development tracks

| Research milestone | Evidence |
| --- | --- |
| Monterey standalone Intel-model PID 1 | CP627: ordinary boot without debugger on both hosts, 92.08 s and 91.35 s |
| Experimental pthread replacement | CP982: ordinary Intel-model TCG UP (separate integer-header candidate) owned PID 1 PASS on both hosts; provider and license review HOLD |
| Reproducible retained executable | CP985: 1,099 regenerated and 15 retained of 1,114 inputs; exact CP602 retained-link image |
| AMD model startup | DP361: scoped Milan TCG UP owned PID 1 on Ryzen; ordinary AMD and physical qualification HOLD |
| Hosted Mach-O component | DP037-DP056: fixed entry, typed live FKI diagnostics, exec and worker controls; not native Darwin startup |
| Native Ryzen Linux KVM components | CP460: strict 94/94 on each of two guest kernels; not full hosted XNU |
| Monterey version descriptor | CP629: offline identity PASS on both hosts, nine negative controls rejected on each |
| Tahoe source preparation | CP652: 13 dependency release associations verified; build HOLD |
| Research tools distribution | CP742-770: scoped source packages, shared-input object and sanitizer checks PASS; full binary/release HOLD |
| Post-kernel platform | CP661-689: graphics inventory and synthetic fixtures; full frameworks/display HOLD |
| Versioned open SDK | CP754: 249 staged headers; declarations only |
| Monterey SDK/runtime providers | DP079: identical dual-host 62-input relocatable link, 177 external definitions, 46 unresolved imports; execution HOLD |
| Direct GNU GRUB standalone research | DP108/DP115: standard GRUB owned signed PID 1 on Broadwell TCG UP; DP113 Milan TSC-only measurement, original rejection retained |
| Clean-source build and complete hosted runtime | HOLD |

**A: Historical reproduction.** 1,099/1,114 regenerated inputs; 15 retained. This is CP602 byte identity, not product completion.

**B: Functional Monterey.** DP361 is our kernel baseline for the hosted desktop; QEMU provides isolated kernel and userspace diagnostics. The integrated 1,114-object build produces the same kernel on two independent development hosts. Standard GNU GRUB reaches the project-owned PID 1 on Intel Broadwell-v2 and AMD EPYC-Milan-v1 under single-vCPU QEMU TCG. The original console captures show XNUL_PID1_624_PASS, HFS root mount and SMEP/SMAP enabled. We now test original Darwin userspace components incrementally on this kernel, changing it only when a demonstrated functional need warrants a reproducible test. This is not bare-metal or desktop qualification.

**C: Earlier Linux-hosted Monterey work.** The original architecture objective was bounded hosted kernel execution and dependable lifecycle/recovery, then a controlled project-owned Darwin program in that hosted context. DP027-DP056 establish isolated Linux guest FKI resource lifetime, private IPC/thread/stack ownership, fixed Mach-O entry with actual snapshots and bounded typed elapsed callbacks, including Broadwell and Milan guest controls. Native Darwin startup and native syscall dispatch remain HOLD. The AFK-surf Linux/FKI model is the selected implementation reference; complete x86_64 hosted execution remains unqualified. A need not finish before eligible B/C work.

![Intel PID 1](research/2026-12/dp361-interim/intel-pid1.png)

The console looks the same on both CPU models. [Intel and AMD boot configurations and original captures](research/2026-12/dp361-interim/README.md#one-kernel-two-machines).

![DP008 deadline delivery percentiles](research/2026-11/updates-996-1015/benchmarks/dp008-deadline-percentiles.svg)

[FKI latency, histograms and correlated extremes](research/2026-11/updates-996-1015/benchmarks/README.md). Isolated TCG measurements, not physical performance.

### Historical engineering status (CP and DP review record)

<a id="detailed-engineering-status"></a>

**December 5, 2026 archive snapshot: DP361 (open), regular technical review through CP497.**

The [project state manifest](PROJECT-STATE.json) is the compact status snapshot for this publication. 42 complete 20-checkpoint evidence windows, with 18 subsequent checkpoints; 858 primary evidence hashes verified. Technical closure remains CP497. Historical chapters and full individual evidence clearance are tracked separately.

CP936-955: accepted regenerated inputs increased from 1,071 to 1,091 of 1,114 (97.94%); 23 remain retained. Of the 1,091 regenerated inputs, 1,087 have independent source-stage evidence. All 17 raw IIG implementation inputs match; ten final IIG objects were independently reproduced. Complete retained-input links match CP602 on both hosts. No new boot or runtime qualification. AMD clock return and timer delivery, clean-source build, native hosted execution, source licensing and release remain HOLD. [CP936-955 research update](research/2026-11/updates-936-955/README.md).

CP956-975: historical reproduction increased from 1,091 to 1,097 of 1,114 inputs (98.47%); 1,093 have independent source-stage evidence and 17 remain retained. Both retained-input links match CP602. A separate experimental pthread registration replacement passed dual-host compile/link, 144 synthetic cases and CP974 ordinary Broadwell-v2 TCG UP owned PID 1 console completion (92.09 and 91.61 seconds). CP975 inventories 255 compile inputs; license wording is not grant clearance. Actual provider/lifecycle and psynch regressions, native AMD admission, hosted execution, clean-source qualification and distribution remain HOLD. [CP956-975 research update](research/2026-11/updates-956-975/README.md).

CP976-995: historical reproduction increased to 1,099/1,114 inputs (98.65%); 1,095 independently reconstructed source-stage inputs, 15 retained. CP985 reproduced both provider objects and the exact CP602 link on both hosts. CP982 reached owned diagnostic PID 1 in ordinary Broadwell-v2 TCG UP on both hosts with the separate standard integer header candidate (92.35 and 91.61 seconds). CP986 ordered-dependency HOLD and CP987 failed trace assertions remain recorded; CP988/989 explain the trace omission and verify scoped layouts. CP995 confirms pinned LLVM header and license-text provenance, not distribution clearance. Actual provider/lifecycle and psynch, AMD admission, native hosted, clean-source and distribution gates remain HOLD. [CP976-995 research update](research/2026-11/updates-976-995/README.md).

CP996 to DP016: independently verified HFS ancestry and license notice inventory; Linux-owned FKI deadline tests and ABBA tail measurements; corrected i386 timer caller, separate strict link and DP013 ordinary Intel-model PID 1 regression. Milan admission rejection remains expected. DP016 fresh VMM diagnostic objects linked offline; native AMD clock return, timer delivery, hosted scheduler and physical qualification remain HOLD. No new historical object admission or distribution clearance. [Chronology](research/2026-11/updates-996-1015/README.md). [Latency charts and data](research/2026-11/updates-996-1015/benchmarks/README.md).

For current work, see the status above and the [roadmap](docs/roadmap.md) for the remaining qualification and source/license gates.

[Detailed engineering evidence and checkpoint history](ENGINEERING-HISTORY.md) preserves the earlier research milestones and verification limits.

<a id="standalone-intel-xnu"></a>
<a id="linux-hosted-intel-research"></a>
<a id="cross-host-reproduction-and-amd-component-testing"></a>

[Standalone Intel XNU](ENGINEERING-HISTORY.md#standalone-intel-xnu) · [Linux-hosted Intel research](ENGINEERING-HISTORY.md#linux-hosted-intel-research) · [Cross-host reproduction and AMD component testing](ENGINEERING-HISTORY.md#cross-host-reproduction-and-amd-component-testing)

### Historical publication increments

Reviewed research outcomes are published chronologically, including PASS, FAIL and HOLD. Each reporting increment updates this README and the affected status documents. The 20-checkpoint technical integration review remains separate; unqualified code is not promoted merely because its results are published. The first public increment includes the [research journal](research/README.md), [qualification matrix](docs/qualification-matrix.md) and [standalone Intel Mach-O metadata validator test](tests/hosted/monterey/mach-header-validator/README.md). The next increment adds a [standalone replay evidence verifier](tests/hosted/monterey/replay-verifier/README.md) and the research update through checkpoint 337. The third increment publishes the task and ledger report through checkpoint 357. The fourth documents task/thread and IPC resource qualification through checkpoint 377. The fifth reports provenance and reference reproduction through checkpoint 397. Parallel development continues with a single integration history. Passing research tests are not automatically production-ready; unresolved source, license or build dependencies are held for review.

**Reading the results:** PASS means the stated test passed, not that the entire platform works. HOLD means qualification is incomplete. Planned means an intended feature, not a supported one.

**A word about boot times.** The times in our boot test reports are host-side observation times under QEMU TCG software emulation, not native XNU boot times. A screenshot taken 100 seconds into a test tells us when we checked, not when the kernel finished booting.

We're testing whether the thing works, not how fast it boots. So don't mistake a 90-second test run for an operating system that takes a minute and a half to start. Native boot performance will be measured separately on real hardware.

The PID 1 marker is an owned test program, not desktop readiness. Guest kernel timestamps are a separate clock domain, not independent physical wall-clock measurements.

</details>

<a id="xnu-versions"></a>

## One platform, extensible version targets

Monterey 12.5 uses XNU 8020.140.41. Tahoe is in source preparation; Golden Gate is research only. Each target needs its own pinned sources, version-matched runtime and independent Intel and AMD qualification. [Version targets](docs/version-targets.md) · [Preserved ARM64 reference](https://github.com/mikorist/xnulinux-x86_64/tree/arm64-reference).

<a id="roadmap"></a>

## What we want to build

A headless Darwin system that can run real command-line programs and services comes first. A desktop and application windows alongside Linux programs also require working graphics, input, libraries and process lifecycle. See the [platform plan](docs/post-kernel-platform.md) and [roadmap](docs/roadmap.md).

## Hardware and Linux compatibility

The [hardware matrix](docs/hardware-compatibility.md) records the five actual Linux boots, their firmware modes, Linux drivers and observed protections. A GPU in a Linux log does not establish accelerated graphics in Darwin. No minimum supported PC has been qualified.

## Open source, licensing and attribution

The Linux code, XNU source, build tools and other components retain their individual grants and notices. The paired Linux modules' import and metadata checks establish which exports the build accepts. Distribution of the combination still requires separate review. [LICENSE](LICENSE) · [Licenses and notices](LICENSES/README.md) · [Compliance reporting](LICENSE-COMPLIANCE.md).

This project preserves the history and attribution of [AFK-surf/xnulinux](https://github.com/AFK-surf/xnulinux). [Beringia](https://github.com/cxgreat2014/Beringia) supplies the x86 execution and machine-layer reference. Original upstream work has its own authors and its own operating conditions.

Thanks to Heyang Zhou and the original xnulinux contributors, Apple Open Source, [macOS-DroidVM](https://github.com/Droid-VM/macOS-DroidVM), [UniXNU](https://github.com/UniXNU), and the contributors to LLVM, cctools, metal2vulkan, Mesa, virglrenderer and krunkit for their respective upstream work. Original copyright and license notices remain in the source tree and Git history.

Copyright © 2026 Heyang Zhou and contributors (original xnulinux).

macOS, Metal and XNU are trademarks of Apple Inc. This project is not affiliated with or endorsed by Apple.

> If you’re in a hurry, remember: The compiler may ignore copyright. We don't.

**🐃 GNU's Not Unix. XNU's Not Unix. Paranoia is a feature.**

<p align="center">
  <sub>Donations made to support XNULINUX go back into the project. Use the existing <a href="https://diyaudio.rs/">diyAudio.rs</a> donation button. Thank you!</sub>
</p>
<p align="center">
  <a href="https://www.paypal.com/cgi-bin/webscr?cmd=_s-xclick&amp;hosted_button_id=AEXH39XRNHZQ2&amp;currency_code=EUR"><img src="https://img.shields.io/badge/PayPal-donate-0070BA?logo=paypal&amp;logoColor=white" alt="Donate via PayPal"></a>
</p>

---

<sub>Personal thanks from the maintainer: to Linus Torvalds, for Linux and the engineering culture that grew around it, and to RehabMan, for years of practical knowledge shared with the Hackintosh community. After two decades of working with Hackintoshes, I owe both of you a great deal. Neither is involved in or endorses this project. The original upstream contributors and their work retain full attribution above.</sub>
