# Changelog

## December 14, 2026: R112 optimized terminal

The optimized R112 development image reaches a complete Darwin prompt 12.448396 seconds after GRUB selection, executes a real command and displays the next prompt at 12.787253 seconds in one private Intel QEMU/KVM run. Both former thirty-second IOKit waits are absent. Linux remains running beneath XNU through FKI; actual project-owned PID 1, Mach IPC, PTY and HFS+ file access remain functional. These are host receive times from GRUB selection in KVM, not physical power-on or macOS desktop times. The earlier 69.284564-second banner used a different start and end boundary. No exact speedup ratio or physical performance claim. The original automatic timeline rejected a host PTY CR translation; a separate byte-checked replay of the retained raw serial stream confirms the exact response and prompt. Shell exit 0 and QEMU SIGINT/rc0 were observed; controlled FKI drain remains unverified. [Report](research/2026-12/dp361-interim/reports/2026-12-14-fusion-optimized-terminal-r112.md).

## December 14, 2026: R112, first functional Fusion Darwin terminal

GNU GRUB starts Linux. Linux and FKI bring up Monterey XNU. Darwin mounts its HFS+ root, runs a project-owned PID 1, completes a Mach IPC round trip and starts a real pseudoterminal. The shell accepts commands, executes child processes, reads files and exits with status zero. This is a private Intel QEMU/KVM development result, not a physical-PC qualification, Apple launchd, a Fusion desktop or an installable release. The shell banner appeared at 69.284564 seconds from Linux start. Two known waits account for 60.053535 seconds; 9.231029 seconds is an arithmetic remainder, not a measured optimized boot. The target is 8 to 15 seconds to a usable Darwin terminal on suitable physical hardware. [Report](research/2026-12/dp361-interim/reports/2026-12-14-fusion-first-darwin-terminal-r112.md).

## December 14, 2026: Fusion mounts Darwin root and reaches the first init program

Two verified owner KVM runs reach SEAL and Darwin HFS root; the later run reaches init loading and stops at a new PMAP EACCES. No Fusion user instruction or release confirmed. [Report](research/2026-12/dp361-interim/reports/2026-12-14-fusion-darwin-root-and-init-loader.md).

## December 13, 2026: Fusion reaches late Monterey startup (R105-R110)

Six private GRUB/KVM observations isolate later startup boundaries; latest PMAP rejection is localized without relaxing protections. No new candidate after R110, Fusion terminal, desktop or release. [Report](research/2026-12/dp361-interim/reports/2026-12-13-fusion-late-monterey-startup.md).

## December 12, 2026: Darwin terminal and two-window desktop (R93-R95)

Actual standalone DP361 PTY shell and software desktop on both Intel/AMD TCG models; all fourteen saved frames verified. R93 active ENTRY refused and exposed shutdown lockdep; R95 image built, not executed. Hosted modules linked; Fusion DIRECT and eleven imports remain held. [Report](research/2026-12/dp361-interim/reports/2026-12-12-darwin-terminal-and-two-window-desktop.md).

## Shared Monterey BSP execution boundary (December 12, 2026)

R91 and R92: two owner-built Linux images, exact external MODPOST and 27 to 11 withheld imports without changing export policy. R92 verifies the linked return thunk and return-site record. No module, DIRECT, hosted Monterey execution or release. [Research report](research/2026-12/dp361-interim/reports/2026-12-12-monterey-bsp-execution-boundary.md).

## Shared Monterey BSP, clock and early VM integration (December 11, 2026)

The real Monterey entry, Intel/AMD machine layer, RAW/TSC clock, early pmap and resident-loader paths now form one incremental candidate. Two identical Mach-O links and repeated component builds; 27 FKI exports remain held. No new Linux image, xnu.ko or hosted BSP execution. [Research report](research/2026-12/dp361-interim/reports/2026-12-11-monterey-bsp-clock-and-vm-integration.md).

## Linux-owned first execution root (December 11, 2026)

Accepted `shared-execution-root-20261211` for development. A TCG guest with active PTI executed synthetic code through the published root and recorded one CPU flush acknowledgment before release. Direct Monterey execution, its production mailbox and physical Fusion remain on hold. [Scope and remaining issues](docs/qualification-matrix.md#current-status).

## Shared Monterey component verification (December 11, 2026)

The shared kernel and matched loader were rebuilt after HFS vnode-lifetime and boot-memory fixes. Open Darwin component media and public-firmware isolation were tested offline. Kernel and module activation on a physical PC remain open. This is a research snapshot. [Component report](research/2026-12/dp361-interim/reports/2026-12-11-shared-monterey-component-verification.md)

## DP361 first complete shared candidate build (December 10, 2026)

December 10, 2026: the shared Monterey candidate completes an incremental XNU build with 1,118 linked objects and no undefined symbols. Both unsigned modules build and pass strict MODPOST against the actual Liquorix 7.3.5-2 target. The changed kernel reaches the owned Darwin PID 1 in standalone Broadwell-v2 TCG. No module was loaded. Hosted execution, physical Intel/AMD operation, original launchd, clean-source reconstruction and distribution remain unqualified. [Research report](research/2026-12/dp361-interim/reports/2026-12-10-first-complete-shared-monterey-build.md).

## DP361 extraordinary results 88-90 (December 9, 2026)

DP361, results 88-90: independent Build15 terminal-state observation, a Linux-only owned-memory test, and a changed Monterey P1 kernel reaching the project-owned Darwin PID 1 in standalone Intel-model TCG. The shared Monterey P3 module sources also build and pass actual MODPOST on Liquorix, without warnings. The modules have not been activated; sustained hosted execution, physical Intel and AMD operation, original launchd and release qualification remain open. [Research report](research/2026-12/dp361-interim/reports/2026-12-09-shared-monterey-module-integration.md).

## DP361 extraordinary results 81-87 (December 8, 2026)

DP361 extraordinary update, results 81-87: exact XNU Fusion Build15 completed a checked hosted early bootstrap and returned to Linux in an isolated Broadwell-v2 TCG guest. Both negative controls refused correctly. Original TUNABLES and LOCKS_EARLY and logical pmap are required by the successful entry contract. No scheduler or Darwin userspace ran; independent Build15 terminal readback, AMD hosted, physical operation and release qualification remain open. [Development report](research/2026-12/dp361-interim/reports/2026-12-08-xnu-fusion-the-first-bootstrap-return.md).

## DP361 results 71-80 (December 6, 2026)

DP361 results 71-80: coherent hosted Monterey relinks with corrected compiler-generated returns, native-only code isolated, hosted logging and DF-preserving memory routines, exact-image NX loader metadata, and scoped foreign ORC and startup target analysis. The actual 2,724-record startup table sorts correctly in isolated userspace. The new kernel has not executed; RX admission, complete call/data ownership, panic recovery and live unwind remain open. Linux image 7 and the production clock HOLD are unchanged. BaseSystem First is the next graphical Darwin target after hosted kernel prerequisites. We intend to boot version-matched Monterey Recovery before the full desktop. The optional XNU Fusion USB profile will use standard GNU GRUB, Liquorix Linux, FKI and our separate XNU, then a user-supplied BaseSystem image. Generic XNULINUX hosted installations retain the existing AFK-surf prepared-system-disk workflow. No proprietary Recovery image is included; user-supplied Apple software remains subject to applicable license restrictions. Recovery boot, installation, USB layout and physical operation are not yet qualified.

## DP361 results 61-70 (December 6, 2026)

DP361 results 61-70: separate Mach-O M1 execution and actual NMI/ORC on both reference TCG models; image 7 logical RAM and sparse VA provider runtime checks; coherent hosted XNU link, byte-exact offline rebase, phase-aware NX preparation and bounded patched Clang regression. The new linked kernel has not executed; foreign ORC, live mapping and final lockdown remain open. Production FKI clock admission still refuses. [Development report](research/2026-12/dp361-interim/reports/2026-12-06-xnu-fusion-building-the-kernel.md).

## DP361 editorial snapshot (December 6, 2026)

Results 61-64 and open result 65: separate Mach-O execution and NMI/ORC, original startup and master CPU source integration. No new checkpoint or qualification closure. [Development snapshot](research/2026-12/dp361-interim/reports/2026-12-06-xnu-fusion-toward-bootstrap.md).

## DP361 interim update (December 5, 2026)

DP361 is our kernel baseline for the hosted desktop; QEMU provides isolated kernel and userspace diagnostics. The integrated 1,114-object build produces the same kernel on two independent development hosts. Standard GNU GRUB reaches the project-owned PID 1 on Intel Broadwell-v2 and AMD EPYC-Milan-v1 under single-vCPU QEMU TCG. The original console captures show XNUL_PID1_624_PASS, HFS root mount and SMEP/SMAP enabled. We now test original Darwin userspace components incrementally on this kernel, changing it only when a demonstrated functional need warrants a reproducible test. This is not bare-metal or desktop qualification. [Evidence and screenshots](research/2026-12/dp361-interim/README.md).

## Unreleased

<a id="research-update-dp177-to-dp196"></a>

<a id="research-update-dp197-to-dp216"></a>

### Research update: DP337 to DP356

DP337-DP356: actual Intel FPU refresh and immutable AMD FPU generations established scoped ownership behavior. DP343 separates vendor microcode routing. DP349 removes fixed ACPI fixture addresses; DP350 adds a scoped native RDSEED fallback and DP351 observes timer return across explicit Ryzen i440fx 10.x models, with absent RDSEED failing closed. DP353 constructs canonical CPU/VMM backing before interrupts; DP354 retains Intel and AMD controls and DP355 independently observes canonical construction and timer return on Ryzen. Public pointers stay null and original AMD admission remains closed. DP356 screens 86 installed explicit host/model combinations: 78 complete at least once across 95 attempts, with ten width-only TSC rejections isolated. Older CPU and clock preview failures remain separate. DP311 remains the active scoped candidate; DP353 is an experimental reference, not a promoted kernel. No physical, SMP, hosted, public AMD refresh or applied mitigation qualification; all five P0 HOLDs remain open. [Chronology](research/2026-12/updates-1336-1355/README.md). [Previous cycle: DP317-DP336](research/2026-12/updates-1316-1335/README.md).

### Research update: DP317 to DP336

DP317-DP336: validated private CPU/VMM metadata, established direct canonical-reader and pointer-lifetime constraints, and separated absent historical loader epoch from live clock conversion. DP325 retained scoped controls and DP328 observed one natural timer cycle on one host. DP330 rejects the unqualified native AMD construction before canonical writes. DP333 implements a one-owner immutable private bundle; DP334 and DP336 separate selected workaround consumers and lazy versus explicit refresh entry. DP335 verified exact DP334 Intel GRUB/CP627 and AMD legacy/ordinary controls. DP336 is experimental; no public AMD record, actual AMD mitigation or post-publication refresh qualification. DP311 remains active; DP325 private reference; all five P0 HOLDs remain open. [Chronology](research/2026-12/updates-1316-1335/README.md). [Previous cycle: DP297-DP316](research/2026-12/updates-1296-1315/README.md).

### Research update: DP297 to DP316

DP297-DP316: native Milan TCG UP reached SYSCTL, project PRNG/crypto/pthread, IOKit and EARLY_BOOT. DP310 observed one complete natural LAPIC timer cycle, EOI and resumed bootstrap with interrupts enabled on one development host; DP311 adopted that exact image with scoped controls. Same-image Intel commpage returned; AMD reached the original public CPU admission rejection. DP315 observed two threads interleaving construction of the same unpublished CPU record. DP316 validated a separate private post-FPU record before original interrupt enable. DP311 remains the active scoped candidate. Public AMD CPU/VMM admission, historical clock epoch, repeated and both-host timer qualification, physical/hosted execution and all five P0 HOLDs remain open. [Chronology](research/2026-12/updates-1296-1315/README.md). [Previous cycle: DP277-DP296](research/2026-12/updates-1276-1295/README.md).

### Research update: DP277 to DP296

DP277-DP296: the native Milan TCG UP path returned from lowmem and machine initialization, measured the LAPIC clock, completed original clock initialization, then reached the first bootstrap thread and THREAD_CALL. KDP exposed a public CPU admission dependency. A naturally expired LAPIC timer was pending with IF clear; no handler delivery occurred. DP296 integrates clean construction of unpublished CPU metadata with exact-image native, legacy and Intel controls. Public CPU refresh, ordinary AMD admission and timer delivery remain open, as do all five P0 HOLDs. [Chronology](research/2026-12/updates-1276-1295/README.md). [Previous cycle: DP257-DP276](research/2026-12/updates-1256-1275/README.md).

### Research update: DP257 to DP276

DP257-DP276: original OSLOG, MACH_IPC and mapping reserve initialization returned on Milan TCG UP. Native diagnostic CPU display, LAPIC, topology, VMM, FPU/XSAVE, clock configuration, MTRR and PAT boundaries were observed, with actual legacy-context rejections retained. DP276 records native and legacy PAT readback and original return, reaching lowmem entry; exact-image Intel owned PID 1 controls passed and ordinary AMD still rejects. All five P0 HOLDs remain open. [Chronology](research/2026-12/updates-1256-1275/README.md). [Previous cycle: DP237-DP256](research/2026-12/updates-1236-1255/README.md).

### Research update: DP237 to DP256

DP237-DP256: the unchanged DP225 diagnostic kernel completed original ZALLOC, VM bootstrap, PERCPU, LOCKS and CODESIGNING initialization on Milan TCG UP. A legal VM map entry free and magazine reuse exposed a wrong observer invariant, not a demonstrated kernel defect. DP256 verifies credential ownership, allocated bitmap state and sampled RO/NX page permissions, reaching OSLOG dispatch. All five P0 HOLDs remain open. [Chronology](research/2026-12/updates-1236-1255/README.md). [Previous cycle: DP217-DP236](research/2026-12/updates-1216-1235/README.md).

### Research update: DP217 to DP236

DP217-DP236: original Milan TCG UP VM iterator exhaustion and pmap_startup/VM bootstrap returns, a rejected zone entropy contract followed by a reviewed correction and exact-image Intel PID 1 controls, then original zone, VM object/map, KMEM and pmap_init returns. DP236 reconciles 1,536 pages as 1,068 PV pages, five page-table pages and 463 local free pages. All five P0 HOLDs remain open. [Chronology](research/2026-12/updates-1216-1235/README.md). [Previous cycle: DP197-DP216](research/2026-12/updates-1196-1215/README.md).

[Previous research update: DP177 to DP196](research/2026-12/updates-1176-1195/README.md).

There is no x86_64 product release represented by this document. The entries below distinguish recorded research milestones from integrated, supported functionality.

### Target planning (2026-11-27)

- Tahoe designated active development (preparation; implementation gate unchanged). Golden Gate 27 added as research only. No new technical checkpoint, qualification or release.

### Research milestones (2026-11-25)

- First strict diagnostic x86_64 Mach-O executable: 993 inputs and zero undefined symbols.
- Actual standalone kernel entry, early startup, virtual memory and Mach IPC initialization observed.
- Standalone uniprocessor scheduler round trip and natural kernel timer interrupt/return observed.
- IOKit initialization and BSD pre-root progression recorded.
- Restricted diagnostic PRNG and complete crypto-table registration exercised; production qualification remains open.
- First read-only HFS+ root mount reproduced with the actual root vnode installed.
- Integer-only HFS sizing regression and named file read verified in standalone QEMU.

- Standalone native PID 1, BSD syscalls and Mach traps reproduced with terminal-only debugger observation.
- Restricted read-only HFS fixture operations and rejection paths verified from userspace and the native handler.
- Independent FKI ordinary Linux-context module lifecycle, local bootstrap packet and concurrent ownership tests passed in isolated Linux guests.

- Freestanding CR3/IST/GS transition and protected-page fault tests; negative controls and cooperative Linux SMP/NMI regression.
- Selected original linked XNU PE instructions executed in Linux userspace, including on physical Intel hardware.
- Bounded Kbuild adapter and original XNU PE source components executed at CPL0 on the physical Intel development host; controlled normal unload verified.
- Five scoped test suites passed on representative Linux 6.0–6.19 kernels; additional current Liquorix guest tests recorded.
- Separate GPL FKI provider and APSL PE client passed the bounded memory service tests in 22 guest boots.

- Physical split FKI/APSL memory service and original XNU page initialization/zero/partial-copy source subsets qualified in bounded contexts.
- Multi-session SMP tests and real Linux mapping lifecycle races passed; checkpoint 205 clean-pass claim withdrawn and superseded by corrected 206 with stronger warning detection.
- Restricted original XNU VM object/reference/resident hash paths and empty-object final-reference release passed scoped physical CPL0 tests.
- Native Linux userspace reference tickets and actual process address-space isolation passed separate tests, not yet integrated into a hosted XNU address space.

### Research milestones (2026-11-26)

- Checkpoints 478-497: commpage ERMS and microcode provenance, APIC/LLC membership, generic Darwin subtype grading, guarded enabled XSAVE observation and synthetic post-activation metadata refresh. Corrected embedded source paths and premature SIMD code generation; independent 1,109-input strict links, all 35 section contents and 47,220 non-STAB tuples match, actual Milan TCG pre-admission and full same-candidate Intel PID 1 PASS. Complete binary identity, AMD admission and hosted runtime remain open. Documentation-only increment.

- Checkpoints 458-477: vendor-aware clock, optional performance services, read-only MCA/PAT/MTRR snapshots, physical-width bounds, XSAVE and TLB projection, invariant TSC correction and MONITOR geometry validation. Independent strict 1,102-input links and Milan TCG pre-admission checks pass; full Intel PID 1 regression through CP475. Native CP460 SRSO PASS remains scoped; guest TSA, Hyper-V SRSO, full AMD admission and hosted boot remain open. Documentation-only increment.

- Real FKI-backed process mappings and typed lifetime tickets, including inherited mappings and external page references.
- Inactive ownership hierarchy, cancellation negative control, stale generation and concurrent leaf retirement.
- Native source-backed indexed VM map ownership and integrated actual Mach-O boot metadata.
- Private calendar/entropy/PRNG negotiation, runtime retirement and two-kernel reload regression.
- Original startup, native-layout CPU/thread/processor records, priority queues, cooperative continuations, running timers and private IPC integrated through checkpoint 317.
- Current Linux regression reduced to two exact kernels; historical matrices preserved.
- Checkpoints 318-337: explicit-input private Git replay, shared worker service lifecycle and result rollback, expanded private startup callbacks, and final two-kernel replay of 191 inputs. Public standalone evidence verifier and scoped report added; full candidate remains held for review.
- Checkpoints 338-357: private task ownership and rollback, retained ledger templates and 60 source-backed keys, two-kernel qualification of 227 inputs, and byte-identical regeneration of 90 outputs using retained reference objects. Full candidate remains held for source and build review.
- Checkpoints 358-377: private task and thread typed resources, admission and rollback, IPC size geometry, selected-field layout and retirement guards; 255-input two-kernel Git replay and 111-output extraction replay. Full source remains held for provenance and licensing review.
- Checkpoints 378-397: source notice restoration and provenance verification, 117-output regeneration, 15 byte-identical native reference objects, 1,089-input relink comparison, dual-kernel canonical and minimal runtime replays, and initial CPU vendor probe. Full source remains on HOLD.
- Checkpoints 398-417: Ryzen build environment and dual-kernel component replay, independent config/MIG/cctools reproduction, 496 exact reference inputs, cross-compiler object and IPC comparisons. Strict AMD runtime, custom Clang 24 and full hosted boot remain open.
- Checkpoints 418-437: independently source-built custom Clang 24, 297 selected OSFMK C objects and byte-identical relocatable link across Intel/Ryzen; actual Ryzen nested KVM 94/94 functional groups on both kernels, strict SRSO HOLD. No full hosted boot or public source release.
- Checkpoints 438-457: byte-identical full 1,089-input executable across Intel/Ryzen; standalone Broadwell PID 1 replay on both hosts; AMD-aware early XNU discovery under Milan TCG, 35 matching final sections of the separate candidate, and full Intel regression. AMD admission and strict SRSO qualification remain HOLD; source export remains held.
- Checkpoint 460 (early documentation update): native Ryzen Linux KVM CP426 component replay strict 94/94 on both selected kernels, SRSO Safe RET. Guest TSA and CPU feature dependency remain open; original aggregate HOLD retained. No full AMD XNU boot or source release.
- Public repository renamed and ARM-only deployment retired; original reference branch preserved.

See the [kernel image history](docs/kernel-history.md), [research journal](research/README.md) and [qualification matrix](docs/qualification-matrix.md).

### Research milestones (2026-11-26 to 2026-11-27, selected documentation through CP612)

- CP498-555: AMD-model MCA, bootstrap, pmap/VM, zone, credential and MAC startup progress; native Ryzen Linux SMCA inventory recorded separately at CP525.
- CP556-598: byte-identical 1,114-input image and canonical loader, strict Intel gate rejecting 19 negative controls; Milan UP/FPU, memory-type and machine lifecycle advances to the RTC observation boundary.
- CP599-612: scoped commpage initialization correction, six strict CP602 Broadwell TCG UP passes, dependency and patch provenance audit, all 44 generated dependencies matched, isolated timeout and fixed-point arithmetic tests pass on both hosts.
- Historical integrity audit and maintainer-reported AI tooling interruption documented. Selected documentation-only updates; regular review remains CP497, full source and AMD admission remain held.

### Research and documentation (2026-11-27, CP613-621)

- CP613-620: retained clock calibration, source/header lineage and independent three-object regeneration; exact 1,114-input relink with retained inputs, compiler identity and final metadata reproduction.
- CP621: four observer-free smoke launches reach loader metadata but no independent completion marker within eight seconds; ordinary boot completion remains HOLD. Six earlier observed Intel passes retain their scope.
- Consolidated current project status and technical review queue, separately from historical monograph coverage. No new source qualification or release.

### Research milestones (CP622-629)

- CP622-625: corrected console capture, documented silent fixture and separate console-reporting owned PID 1 diagnostic; ordinary root mount and devfs error retained.
- CP626-627: ordinary Intel-model owned PID 1 completion without debugger on both development hosts, identical retained artifacts.
- CP628: Monterey/Tahoe source comparison and approved extensible multi-version direction.
- CP629: first Monterey target descriptor validated offline on both hosts, nine negative controls rejected each. No generic build orchestration or Tahoe runtime qualification.

### Research milestones (CP630-641)

- CP630/639: exact retained Monterey link reproduced with 28 regenerated and 1,086 retained inputs by CP639.
- CP631/632/640: Tahoe research descriptor, provisional dependency references and utility source/dependency comparison; no Tahoe build qualification.
- CP633-638: public component test replays, scoped Clang runtime repair, reproducible source staging and same-environment binary reproduction. Attribution, common pinned binary reproduction and release approval remain open.
- CP641: retained ARM platform inventory and approved post-kernel development direction; no source import, runtime or graphics qualification.

### Not established by these milestones

Complete physical Linux-hosted XNU boot and world switch, a complete Darwin application runtime, desktop or seamless integration, general hardware compatibility and an end-user installer.

### Documentation

An English developer reference, research index, architecture decisions and reproducibility methodology are being prepared for review. Historical research records are not release tags or claims of upstream integration.

Future entries should describe actual integrated changes by release or Unreleased section; avoid listing every diagnostic build as a released feature.

- CP642: independent synthetic framebuffer conversion replay on both x86 development environments; no display or GPU qualification.

### Research documentation (CP643-755)

- Published chronological research summaries of all 113 recorded outcomes, including failures and HOLDs, with primary evidence digests.
- CP700 reproduces the exact CP602 executable with 95 regenerated and 1,019 retained inputs. CP745-747 establish scoped dual-host compiler and Blocks compile/link regressions; CP754 reaches 249 staged SDK headers. CP755 reproduces an instrumented object from one shared preprocessed input and passes 229 native checks per host; independent preprocessing and final binaries still differ.
- Complete AMD boot, physical hosted XNU, clean-source build, full SDK/runtime, graphics and release remain HOLD. This increment changes documentation and the public status snapshot only; no source integration, release or regular technical review closure.

[CP643-755 research update](research/2026-11/updates-643-755/README.md).

## Research through CP775

CP756-775: original Monterey declaration probes expose 18 missing generated userspace headers; retained-header Stage A preprocessing and object identities match, and source-built UBSan passes 916 unchanged fixture checks plus 24 arithmetic diagnostics. Native executable identity remains HOLD. CP771-775 independently regenerate 26 more kernel inputs (121 regenerated, 993 retained); the complete 1,114-input CP602 image remains byte-identical on both hosts. No new boot, full clean-source build, runtime, licensing or release qualification. [CP756-775 research update](research/2026-11/updates-756-775/README.md).

## Research through CP795

CP776-795: independent source regeneration and two local batch runs increased accepted regenerated inputs from 121 to 599 of 1,114; 515 remain retained. Both complete retained-input links match CP602. Shared generated-header blockers were resolved for selected groups; unresolved recipes and dependencies remain HOLD. No new boot, full clean-source build, runtime, licensing or release qualification. [CP776-795 research update](research/2026-11/updates-776-795/README.md). Added [dual-host batch build workflow](docs/maintainers/dual-host-batch-build.md); portable code not yet published.

## Research through CP815

CP796-815: accepted regenerated inputs increased from 599 to 692 of 1,114; 422 remain retained. Batch 02 completed all 209 candidates. Original C++ and assembly source staging advanced; derived-header provenance and historical assembler byte identity remain HOLD. Complete retained-input links match CP602 on both hosts. No new boot, full clean-source build, runtime, licensing or release qualification. [CP796-815 research update](research/2026-11/updates-796-815/README.md).

## Research through CP835

CP816-835: accepted regenerated inputs increased from 692 to 764 of 1,114; 350 remain retained. Historical assembler identities and residual Batch 01 recipes are resolved within their tested scope. Twelve historical UIO compatibility objects now match, while 17 distinct derived C++ dependency paths remain HOLD. Complete retained-input links match CP602 on both hosts. No new boot, full clean-source build, runtime, licensing or release qualification. [CP816-835 research update](research/2026-11/updates-816-835/README.md).

## Research through CP855

CP836-855: accepted regenerated inputs increased from 764 to 839 of 1,114; 275 remain retained. Historical IIG declarations and compatibility-header prerequisites are qualified within their tested scope, and all 64 CP811 original C++ candidates now match. Final build metadata and additional BSD objects also match. Complete retained-input links match CP602 on both hosts. No new boot, full clean-source build, runtime, licensing or release qualification. [CP836-855 research update](research/2026-11/updates-836-855/README.md).

## Research through CP875

CP856-875: accepted regenerated inputs increased from 839 to 920 of 1,114; 194 remain retained. Thirty-seven of forty HFS inputs match, and the first two bounded Batch 03 queues accept 23 original-source or existing project-authored objects. All complete retained-input links match CP602 on both hosts. Synthetic clock arithmetic passes; actual AMD clock return and timer delivery remain HOLD. No new boot, full clean-source build, runtime, licensing or release qualification. [CP856-875 research update](research/2026-11/updates-856-875/README.md).

## Research through CP895

CP876-895: accepted regenerated inputs increased from 920 to 1,012 of 1,114 (90.84%); 102 remain retained. All 38 historical MIG C source prerequisites match, with 35 corresponding objects admitted and three declaration compile failures held. Additional IOKit, CPU contract, libdispatch, compiler-rt, Mbed TLS and BearSSL objects match within their recorded scope. Complete retained-input links match CP602 on both hosts. Actual AMD clock return and timer delivery, full clean-source build, hosted runtime, source licensing and release remain HOLD. [CP876-895 research update](research/2026-11/updates-876-895/README.md).

## Research through CP915

CP896-915: accepted regenerated inputs increased from 1,012 to 1,050 of 1,114 (94.25%); 64 remain retained. Of the 1,050 regenerated inputs, 1,046 have independent source-stage evidence. Complete retained-input links match CP602 on both hosts. Scoped hosted userspace component and recovery regressions do not establish native XNU execution. AMD clock return and timer delivery, full clean-source build, hosted runtime, source licensing and release remain HOLD. [CP896-915 research update](research/2026-11/updates-896-915/README.md).

## Research through CP935

CP916-935: accepted regenerated inputs increased from 1,050 to 1,071 of 1,114 (96.14%); 43 remain retained. Of the 1,071 regenerated inputs, 1,067 have independent source-stage evidence. Complete retained-input links match CP602 on both hosts. All 20 checkpoints advance historical reproduction; no new boot or runtime qualification. AMD clock return and timer delivery, full clean-source build, native hosted execution, source licensing and release remain HOLD. [CP916-935 research update](research/2026-11/updates-916-935/README.md).

## Research through CP955

CP936-955: accepted regenerated inputs increased from 1,071 to 1,091 of 1,114 (97.94%); 23 remain retained. Of the 1,091 regenerated inputs, 1,087 have independent source-stage evidence. All 17 raw IIG implementation inputs match; ten final IIG objects were independently reproduced. Complete retained-input links match CP602 on both hosts. No new boot or runtime qualification. AMD clock return and timer delivery, clean-source build, native hosted execution, source licensing and release remain HOLD. [CP936-955 research update](research/2026-11/updates-936-955/README.md).

## Research through DP016

CP976-995: historical reproduction increased to 1,099/1,114 inputs (98.65%); 1,095 independently reconstructed source-stage inputs, 15 retained. CP985 reproduced both provider objects and the exact CP602 link on both hosts. CP982 reached owned diagnostic PID 1 in ordinary Broadwell-v2 TCG UP on both hosts with the separate standard integer header candidate (92.35 and 91.61 seconds). CP986 ordered-dependency HOLD and CP987 failed trace assertions remain recorded; CP988/989 explain the trace omission and verify scoped layouts. CP995 confirms pinned LLVM header and license-text provenance, not distribution clearance. Actual provider/lifecycle and psynch, AMD admission, native hosted, clean-source and distribution gates remain HOLD. [CP976-995 research update](research/2026-11/updates-976-995/README.md).

## Research through CP975

CP956-975: historical reproduction increased from 1,091 to 1,097 of 1,114 inputs (98.47%); 1,093 have independent source-stage evidence and 17 remain retained. Both retained-input links match CP602. A separate experimental pthread registration replacement passed dual-host compile/link, 144 synthetic cases and CP974 ordinary Broadwell-v2 TCG UP owned PID 1 console completion (92.09 and 91.61 seconds). CP975 inventories 255 compile inputs; license wording is not grant clearance. Actual provider/lifecycle and psynch regressions, native AMD admission, hosted execution, clean-source qualification and distribution remain HOLD. [CP956-975 research update](research/2026-11/updates-956-975/README.md).

## Research update: CP996 to DP016

CP996 to DP016: independently verified HFS ancestry and license notice inventory; Linux-owned FKI deadline tests and ABBA tail measurements; corrected i386 timer caller, separate strict link and DP013 ordinary Intel-model PID 1 regression. Milan admission rejection remains expected. DP016 fresh VMM diagnostic objects linked offline; native AMD clock return, timer delivery, hosted scheduler and physical qualification remain HOLD. No new historical object admission or distribution clearance. [Chronology](research/2026-11/updates-996-1015/README.md). [Latency charts and data](research/2026-11/updates-996-1015/benchmarks/README.md).

## Research update: DP017 to DP036

DP017-DP036: dual-host Milan-model diagnostic clock return PASS_SCOPED; Intel LAPIC timer return observed; AMD timer delivery and ordinary admission HOLD. Separate resident HFS registration candidate reached Intel-model owned PID 1 at 92.08 s; teardown remains open. Isolated Linux guest FKI, private IPC, thread/stack and page lifetime tests progressed to fixed RX Mach-O code using original Libplatform routines, historical hostcalls, and current FKI read-only service snapshots. Ten prepublication cancellations and sixteen normal child regressions passed. No native hosted Darwin process, live syscall dispatch, pmap, physical qualification or distribution clearance. [Chronology](research/2026-11/updates-1016-1035/README.md).

## Research update: DP037 to DP056

DP037-DP056: fixed hosted Mach-O entry and current FKI elapsed diagnostics advanced through capacity recovery, loan lifetime, typed replies and bounded parsing. Broadwell and Milan TCG guest diagnostics passed, including actual exec descriptor closure and worker page ownership. Eight guest boots measured retained-descriptor callback overhead; no physical performance claim. Dual-host userspace EINTR deadline reference passed. HFS converter accounting and pthread dependency marker audit remain scoped; the original Monterey Libsyscall clock_priv.h generation matched historical bytes, but consumer qualification remains open. Native Darwin execution, native AMD timer delivery and admission, production recovery, VM/pmap, source-license and distribution gates remain HOLD. [Chronology](research/2026-11/updates-1036-1055/README.md).


## Research update: DP057 to DP076

DP057-DP076 advances version-matched Monterey MIG declarations, actual userspace provider objects and flat relocatable linking (140 external definitions, 35 unresolved imports at DP076). Dual-host object identity does not establish execution or distribution rights. DP062 isolated Intel-model Linux guest lifecycle controls passed; native hosted execution and AMD timer/admission remain open. Seven CoreEntitlements inputs remain under source-specific license HOLD. Historical reproduction counts are unchanged. [Chronology](research/2026-11/updates-1056-1075/README.md).

## Research update: DP077 to DP096

DP077-DP079 advanced original Monterey SDK providers to a 62-input dual-host relocatable link (177 external definitions, 46 unresolved imports); compatible allocator feature dependencies remain HOLD. DP080-DP096 advanced direct GNU GRUB BIOS/EFI64 standalone diagnostics in Broadwell-v2 TCG UP from loader acceptance to kernel entry, measured early TSC initialization, virtual-memory startup, revision-correct ACPI discovery and standard LAPIC initialization. No timer delivery, GRUB PID 1, physical boot, complete AMD or native hosted qualification is established in this reporting window. Historical reproduction and source/license gates are unchanged. [Chronology](research/2026-11/updates-1076-1095/README.md).

## Research update: DP097 to DP116

DP097-DP116: standard GNU GRUB reached actual owned signed Darwin PID 1 on Broadwell-v2 TCG UP (DP108); DP115 reproduced PID 1 write completion at 96.717 s and the original CP627 control at 92.08 s using the DP113 diagnostic kernel. Natural LAPIC interrupt returns were observed in the Intel-model path. Two Milan TCG UP boots yielded 42 accepted ACPI PM-reference TSC samples (medians 2,711,984,541 and 2,711,988,601 Hz; 1.497 ppm between boots), with the original AMD rejection and unpublished clock globals retained. InitialTSC is absent; invariant TSC is not advertised. Native BSP entry timestamp and boot-epoch semantics remain separate research issues. No ordinary AMD boot, physical standalone, native hosted, clean-source or distribution qualification. All five P0 HOLDs remain open. [Chronology](research/2026-11/updates-1096-1115/README.md).

## Research update: DP117 to DP136

DP117-DP136: private BSP timestamp lifetime, same-boot serialized Milan TCG clock discovery and native nanotime rebase were verified in scoped experiments. Original private XNU accounting primitives then executed in the DP135 kernel (DP136): 12 accounting events, 24 accounting snapshots, six negative validator cases and one valid control, with original AMD rejection and sampled public clock state preserved. No ordinary AMD boot, natural AMD accounting or timer delivery, physical or hosted qualification. Exact DP135 Intel GRUB and CP627 regressions remain pending at this boundary. All five P0 HOLDs remain open. [Chronology](research/2026-12/updates-1116-1135/README.md).
