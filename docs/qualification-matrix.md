# Qualification matrix

## Current Status

December 15, Astra 1: original Monterey BaseSystem mounted through md0 and Apple launchd executed with SIP engaged. Best owner KVM run proceeded through mount-phase-1 and announced data-protection before XNUMAPS1 ESTALE. Latest run with the MAPS diagnostic image stopped in XNUURET1 EINVAL after SIP. No graphical Recovery, installation or controlled drain was qualified. Physical Astra Linux diagnostics are a separate scope. [Current engineering report](../research/2026-12/dp361-interim/reports/2026-12-15-astra-source-and-recovery.md).

| Area | Current scope |
| --- | --- |
| Original Apple launchd | Observed in Intel KVM on verified owner 21G83, not finished boot tasks. |
| SIDT and HFS | Source-level models and paired owner relink, followed by original launchd execution. |
| URET candidate | Exact patch dry-run and Kbuild syntax only, not admitted. |
| XNU, FKI source restoration | Offline and isolated object checks pass within scope; full clean-source build HOLD. |
| KC and DIRECT | HOLD. |
| Recovery GUI, installed desktop, Hosted and physical XNU | HOLD. |

### December 14 optimized terminal (retained scope)

The optimized R112 development image reaches a complete Darwin prompt 12.448396 seconds after GRUB selection, executes a real command and displays the next prompt at 12.787253 seconds in one private Intel QEMU/KVM run. Both former thirty-second IOKit waits are absent. Linux remains running beneath XNU through FKI; actual project-owned PID 1, Mach IPC, PTY and HFS+ file access remain functional. These are host receive times from GRUB selection in KVM, not physical power-on or macOS desktop times. The earlier 69.284564-second banner used a different start and end boundary. No exact speedup ratio or physical performance claim. The original automatic timeline rejected a host PTY CR translation; a separate byte-checked replay of the retained raw serial stream confirms the exact response and prompt. Shell exit 0 and QEMU SIGINT/rc0 were observed; controlled FKI drain remains unverified. Physical Fusion, independent Hosted, original Apple userspace and distribution remain held. [Current report](../research/2026-12/dp361-interim/reports/2026-12-14-fusion-optimized-terminal-r112.md).

The earlier eleven-import build and R99-R110 development path remain historical. The new private owner build verifies its six-import loader contract without changing the distribution or production admission status.

### Previous BSP VM candidate (historical scope)

The latest incremental candidate is `bsp-vm`, a successor to the accepted first-root baseline below. [Current report](../research/2026-12/dp361-interim/reports/2026-12-11-monterey-bsp-clock-and-vm-integration.md).

| Area | Recorded scope | Remaining |
| --- | --- | --- |
| Monterey 8020.140.41 | Two identical links, 1,118 objects, zero undefined symbols | Original BSP, VM and later runtime execution |
| Shared Intel/AMD and clock | Modeled CPU preparation, actual user CPUID/XCR0 and fixture-rate nanotime tests | Active Linux policy, physical clocks, independent vendor qualification |
| Pmap and late constants | Early VM integration and 195 symbols isolated; modeled alias and TLB controls | Actual all-alias hardware TLB invalidation, indirect writes, KLD/LINKEDIT lifetime |
| FKI and resident loader | Target compile, objtool, identical objects; 27 withheld exports | Real provider lifecycle, timer/recall/drain and exact external MODPOST |
| DIRECT | Refused | No new image, loadable module or BSP run |

### Earlier accepted execution-root baseline (historical scope)

The accepted development baseline is `shared-execution-root-20261211`, Linux tree `8858e5aa54cdfafcbf229679d2dddcaa0345b5c9`. The production worker still returns `-EOPNOTSUPP` after preparing the first root.

| Evidence | Verified scope |
| --- | --- |
| Cloud QEMU TCG, build #3 | On CPU1, loan-backed code completed 32 synthetic hostcalls per run with PTI on and off after the original loan PML4 was cleared. CPU0 requested recall. Each teardown counted one online flush acknowledgment. PCID was off. |
| Fault and CR3 controls | A foreign page fault ended the interval with `-EFAULT`. The CR3 control changed bit 3 at the same physical root address and was detected on exit. |
| Build provenance | The original build #3 xroot bzImage survives. Its vmlinux and System.map were overwritten. Build #4 supplies the entry-test bzImage, vmlinux and System.map. Its separate PTI-on entry regression passed. |
| Production configuration | Seven arch/MM and ten FKI objects compiled with W=1. The production downstream loader link remains open. |
| Physical target | Five prior Linux foundation boots. Direct Monterey, PCID, INVPCID, x2APIC, KVM and physical Fusion have no qualification from this candidate. |

**Open production issues**

1. Define when the Linux MMU notifier can acknowledge invalidation of an active view. The test requested revocation directly.
2. Account for every CPU that used the root before memory reuse. The retirement count currently excludes offline CPUs.
3. Undo partial page-table and CPU-block changes after failed publication, or discard the unpublished root before a retry.
4. Revalidate the Linux task MM at re-entry or establish that it remains current across the host service.
5. Agree the direct Monterey entry, register state and selector layout with the Linux worker. Carry Linux root ownership into later XNU pmap transitions.
6. Reach the production mailbox, decimal 830 (`0x33e`), and resume Monterey with the Linux service result. The synthetic operation was `0x830` (2096).
7. Establish correct Monterey page-fault handling and resumption.
8. Demonstrate acknowledged recall with guest IRQs masked. The tested payload entered with IF set.

The Tahoe port author reported hosted KVM boots with PTI inactive and without integration with Linux PCID/ASID management or TLB invalidation. A forced-PTI run was announced. [Pinned port](https://github.com/surprizeattackxx-dotcom/xnulinux/commit/4ba77c84f90dbe7273de22fe2e470df07664a34c) · [Author's confirmation](https://github.com/AFK-surf/xnulinux/issues/10#issuecomment-7622138479).

[Earlier component build](../research/2026-12/dp361-interim/reports/2026-12-11-shared-monterey-component-verification.md) · [Physical CPU and driver observations](hardware-compatibility.md).

## December 10 candidate build scope

| Area | Recorded status | Remaining qualification |
| --- | --- | --- |
| Shared Monterey XNU build | PASS_SCOPED: 183 affected/new units, 1,118 linked inputs, zero undefined symbols | Independent clean-source reconstruction, optional configurations, full symbolset tool qualification |
| Standalone regression of the changed image | PASS_SCOPED: Broadwell-v2 TCG UP, owned Darwin PID 1, observed SMEP/SMAP enabled | No direct live hook readback, no new AMD regression, no physical or hosted boot |
| Actual Hosted module build | PASS_SCOPED: both modules built against Liquorix 7.3.5-2; 156 and 51 imports resolved | Unsigned modules, four retained FKI objtool warnings, provider and protection review, runtime and Fusion qualification |
| Sustained hosted Darwin, original launchd, desktop and distribution | HOLD | Separate runtime, resource ownership, lifecycle, physical and license evidence |

The retained DP361 reference is not replaced by this candidate. No HOLD is closed. [Full build evidence](../research/2026-12/dp361-interim/reports/2026-12-10-first-complete-shared-monterey-build.md).

## DP361 interim update (December 5, 2026)

On December 5, DP361 supplied the standalone baseline used for kernel and userspace diagnostics in QEMU. The integrated 1,114-object build produces the same kernel on two independent development hosts. Standard GNU GRUB reaches the project-owned PID 1 on Intel Broadwell-v2 and AMD EPYC-Milan-v1 under single-vCPU QEMU TCG. The original console captures show XNUL_PID1_624_PASS, HFS root mount and SMEP/SMAP enabled. The work at that date used the retained standalone image for incremental tests. This is not bare-metal or desktop qualification. [Evidence and screenshots](../research/2026-12/dp361-interim/README.md).

Snapshot: open DP361, 2026-12-05; closed checkpoint CP1359. Last closed regular integration review: CP497. Historical component results retain their original scope. Results apply to the stated scope only. Parallel Intel/Ryzen development is active.

<a id="research-update-dp117-to-dp136"></a>

<a id="research-update-dp177-to-dp196"></a>

<a id="research-update-dp197-to-dp216"></a>

### Archived checkpoint reports

- <a id="research-update-dp337-to-dp356"></a>[DP337 to DP356](../research/2026-12/updates-1336-1355/README.md)
- <a id="research-update-dp317-to-dp336"></a>[DP317 to DP336](../research/2026-12/updates-1316-1335/README.md)
- <a id="research-update-dp297-to-dp316"></a>[DP297 to DP316](../research/2026-12/updates-1296-1315/README.md)
- <a id="research-update-dp277-to-dp296"></a>[DP277 to DP296](../research/2026-12/updates-1276-1295/README.md)
- <a id="research-update-dp257-to-dp276"></a>[DP257 to DP276](../research/2026-12/updates-1256-1275/README.md)
- <a id="research-update-dp237-to-dp256"></a>[DP237 to DP256](../research/2026-12/updates-1236-1255/README.md)
- <a id="research-update-dp217-to-dp236"></a>[DP217 to DP236](../research/2026-12/updates-1216-1235/README.md)

## Historical qualification by subsystem

| Area | Recorded status | Remaining qualification |
| --- | --- | --- |
| Canonical backing and timer (DP353-DP356) | Both development hosts, Milan TCG UP; 78/86 explicit host/model combinations completed at least once | Public CPU/VMM publication, stable calibration, physical/SMP/hosted and applied mitigation remain open |
| Private metadata ownership and scoped consumers (DP317-DP336) | DP325 private reference; DP328 one natural timer return on one host; DP335 exact DP334 controls; DP336 experimental | Public admission, synchronized refresh, actual AMD mitigation, both-host timer, physical/hosted and source clearance open |
| Original startup through natural timer return (DP297-DP316) | Scoped single Milan TCG UP timer cycle on one host; DP311 exact-image controls; Intel commpage return; DP316 private record reference only | Both-host timer HOLD, public CPU/VMM admission, epoch, physical/hosted and source clearance remain open |
| Original lowmem through THREAD_CALL and CPU construction (DP277-DP296) | Scoped Milan TCG UP; pending LAPIC IRQ, no delivery; native/legacy and Intel exact-image controls | Public CPU refresh, ordinary AMD admission, actual timer delivery, physical/hosted and source clearance HOLD |
| Original OSLOG through PAT (DP257-DP276) | Scoped Milan TCG UP; native/legacy PAT return; exact-image Intel owned PID 1 controls | Effective memory, actual SMP, AMD timer/admission, physical/hosted and source clearance HOLD |
| Original ZALLOC through CODESIGNING (DP237-DP256) | Scoped Milan TCG UP; [chronology](../research/2026-12/updates-1236-1255/README.md) | OSLOG, ordinary AMD admission, physical/hosted qualification and source clearance HOLD |
| Native VM bootstrap and pmap_init return (DP217-DP236) | Scoped Milan TCG UP; exact DP225 Intel-model controls; [chronology](../research/2026-12/updates-1216-1235/README.md) | Full AMD admission, timer delivery, physical/hosted execution and source clearance HOLD |
| Native VM allocation and frame release (DP197-DP216) | Scoped standalone observations and Intel controls; [chronology](../research/2026-12/updates-1196-1215/README.md) | Full AMD admission, physical/hosted execution and source clearance remain HOLD |
| Strict executable link | Confirmed | Clean public reproduction |
| Legacy clock | Standalone confirmed | Hardware and hosted timers |
| UEFI | Firmware probe only | XNU handoff and execution |
| Mach VM | Standalone bootstrap confirmed | Hosted memory, SMP |
| Scheduler | UP round trip confirmed | SMP and hosted execution |
| Mach IPC | Startup confirmed | User message exchange |
| IOKit | Core initialization confirmed | Complete live transport/drivers |
| PRNG | Diagnostic registration | Entropy and reseed qualification |
| Crypto | Diagnostic 40-slot registration | Full production security/ABI review |
| pthread | Static initialization | User synchronization ABI |
| HFS+ | Restricted read-only fixture mount/read, tested negative paths | General media, writable HFS and journal support |
| PID 1 / ring 3 | CP602: six strict Broadwell TCG UP standalone passes, owned signed Darwin test program | General userspace including launchd, full boot stability, hosted replay |
| FKI ordinary Linux services | Guest runtime and physical bounded CPL0 adapter confirmed | Cross-context integration |
| Original linked XNU PE instructions | Selected Mach-O bytes executed in Linux userspace on physical Intel | Privileged original Mach-O entry |
| Original XNU PE source components | Recompiled ELF subset executed in physical CPL0 | Complete XNU machine layer, pmap and scheduler |
| Intel transition mechanisms | Freestanding protected mapping and cooperative Linux tests | Full Linux-to-XNU world switch and exceptional paths |
| Linux host versions | Historical representative 6.0–6.19 suites; two-kernel private Git replay through 337 and component regression through 357 | Full hosted runtime, additional configurations and physical coverage |
| Split FKI memory service | Isolated guest and physical pair; bounded allocation/copy/cleanup | Fault injection and complete VM integration |
| XNU page ownership and primitives | Restricted original source and hosted zero/copy adapters pass physical CPL0 | Full native pmap and vm_page_copy semantics |
| FKI multi-session and alias lifetime | Physical four-CPU race tests and corrected warning gate | Independent XNU mappings, hardware TLB and fault injection |
| VM objects and resident hash | Restricted original source subsets pass physical CPL0 | General pager, ledger, native locks and concurrent kernel lookup |
| Empty-object final reference | Physical metadata allocation/free and selected original transitions | General deallocation/reaper and concurrent kernel references |
| Native object tickets/process isolation | Native userspace fixture and real FKI-backed process mappings in Linux guests | Production authorization, arbitrary mapping lifetime and independent XNU root |
| Inactive root and map ownership | Opaque hierarchy, source-backed reference and indexed map gates | Active hardware translations and complete native pmap |
| Boot metadata and PE | Actual linked header, original accessors, boot layout/seed on two kernels | Real native firmware/CPU boot handoff |
| Hosted clock/entropy | Negotiated live services, private PRNG and reload lifecycle | Native registration and production qualification |
| Startup and CPU/thread | Exact-layout records, private scalar/counter callbacks, stack geometry, zone record count and BSD argument data; four phase-1 records unbound | Native phase completion, task creation |
| Scheduler and timers | Original queue operations, joined cooperative workers, private runtime and transactional result tests | Native context switching, dispatch, IRQ integration |
| Hosted private IPC (earlier baseline) | Private shared metadata owner, 63-name capacity, unchanged exhaustion output, stale name rejection and drain | Real Mach ports, task adapter and native messaging |
| Hosted private task and ledger | Two-kernel component qualification through 357: reference-owned tasks, exclusive IPC metadata binding, ledger template and schema, constructor rollback | Native task, real IPC ports, active pmap and native scheduler remain open |
| Hosted private task/thread/IPC resources | Checkpoint 377: typed Linux caches, private reference and rollback checks, IPC geometry and metadata lifetime; two-kernel private Git replay | Native zones, task/thread creation, active pmap, real Mach IPC and dispatch remain open |
| Reference build reproduction | Checkpoint 397: 496-input isolated closure, 15 byte-identical Mach-O objects; 258/174-input dual-kernel private replay | Full source/toolchain rebuild, redistribution review and native execution remain open |
| Ryzen development environment | Independent dual-kernel builds, 94 strict marker groups under Broadwell-v2 TCG; actual Ryzen nested KVM component tests | Native AMD qualification and full hosted boot |
| AMD nested KVM component replay | Actual Ryzen nested KVM: 94/94 functional marker groups on both kernels; strict HOLD on SRSO warning | Hyper-V-specific clean strict replay |
| Native AMD Linux KVM component replay | CP460 strict 94/94 on both guests; SRSO Safe RET on host and guests | Guest TSA and CPU feature dependency; complete native AMD XNU runtime |
| Ryzen source toolchain | Independently rebuilt custom Clang 24; byte-identical 1,114-input executable using retained inputs | Clean full-source build and public reproduction |
| Cross-host OSFMK C reproduction | 290 original, four historical compatibility, three new strict reference objects match; byte-identical 297-object relocatable after canonical paths and input timestamps | Integrated MIG ABI, other subsystems and complete kernel link/runtime |
| Cross-compiler IPC/reference objects | Historical stock compiler limits superseded for the 15-unit custom Clang 24 closure; selected IPC layouts remain static evidence | Executable ABI and native runtime |
| Cross-host full executable | 1,089 exact selected inputs, identical strict Mach-O and Broadwell standalone PID 1 on both hosts | Independent regeneration of retained text inputs and public source review |
| AMD-aware early machine layer | Actual Milan TCG pre-admission discovery on both hosts; 1,092-input links, 35 matching sections; Intel full PID 1 regression | AMD admission and downstream machine services |
| AMD downstream machine metadata | CP495-v2: 1,109-input strict links, actual Milan TCG pre-admission on both hosts; full same-candidate Intel PID 1 CP497 | Actual AMD admission, FPU activation, MCA handling, memory-type ownership, timer activation and hosted runtime |
| Cross-host section reproducibility | CP495-v2: matching sections and symbols; CP562 and CP602 later achieve complete executable byte identity on both hosts | Clean public retained-input regeneration |
| AMD APIC/LLC and Darwin ABI | Linux guest membership masks and actual UP XNU previews; generic ARCH1 grading helper passes | Numeric legacy cache ID HOLD, XNU SMP, actual AMD exec |
| AMD startup lifecycle | Milan TCG UP: normal MCA, VM/bootstrap, UP CPU and FPU initialization, memory-type initialization and machine_init return observed | Complete clock lifecycle, CPU admission, AMD PID 1, SMP and hosted ownership |
| Native AMD SMCA inventory | CP525 native Linux: 16 logical CPUs, 448 sysfs attributes, 114 readable and 334 ENODEV | Physical XNU SMCA handling; attribute count is not hardware bank count |
| AMD RTC and timeout boundary | CP593/602 Milan TCG RTC and downstream feature-query boundary; CP611/612 isolated arithmetic tests pass | Full clock return and timer delivery; observation boundary is not proof of failed timeout routine |
| Commpage lifecycle | CP602-604: six strict Broadwell TCG UP passes after scoped initialization correction; original mapping API reports data R/R and text RX/RX | General stability, effective hardware permissions, SMP and AMD full boot |
| CP602 dependency provenance | CP607-610: 402 unique paths, 328 upstream content matches, 44 generated outputs matched, 27 inherited headers matched to predecessor | Original local authorship/licensing and clean full-source regeneration |
| CP616-620 build closure | Three independently compiled objects; exact 1,114-input relink with 1,111 retained inputs; compiler inputs and linker metadata verified; 1,069 exact CP444 object matches | Full clean-source regeneration and source/license clearance |
| Ordinary standalone boot observation | CP627: Broadwell TCG UP owned PID 1 marker PASS on diya (92.08s) and Ryzen (91.35s), identical artifacts, no prior devfs error or panic | Independent CPL measurement, Apple launchd, AMD-model admission, native and hosted boot remain HOLD |
| Direct GNU GRUB standalone (DP115) | PASS_SCOPED: Intel-model TCG UP owned signed PID 1 and CP627 control; DP101 natural interrupt returns | Full EFI runtime, clock epoch, physical and AMD qualification |
| Milan standard GRUB TSC (DP113-DP116) | PASS_SCOPED: 42 accepted samples, original AMD rejection retained; static epoch review | Invariant/stable TSC, native-entry timestamp, LAPIC ownership, timer delivery, ordinary AMD PID 1 |
| Milan private native accounting (DP136) | PASS_SCOPED: actual original timer primitives, 12 events, 24 snapshots, six negative cases and valid control | Actual scheduler ownership and entry accounting, public clock, timer delivery, AMD admission, physical/hosted; exact DP135 Intel controls pending |
| Complete Linux-hosted XNU | Not demonstrated | Actual hosted boot and userspace |
| Headless / desktop / seamless | Goals | End-to-end implementation |

The latest research checkpoint must be consulted before using this snapshot for a public status announcement.

The [project state manifest](../PROJECT-STATE.json) records the distinct current research, regular review, monograph and ordinary-boot boundaries. Its review_backlog fields give the verified evidence coverage for the stated publication boundary. Verified evidence hashes are not equivalent to technical closure.

## Version target boundary

| Target | Current evidence | Open qualification |
| --- | --- | --- |
| Monterey 8020.140.41 | CP627 scoped Intel-model ordinary PID 1 PASS | AMD admission, native/hosted execution, clean-source build |
| Tahoe 12377 (active preparation; implementation gated) | CP631 descriptor; CP652 release mapping for 13 dependencies | Qualified target build, ABI, Intel/AMD runtime, native/hosted execution |
| Golden Gate 27 (research only) | No verified source pin or x86_64 build | Source availability, architecture and userspace feasibility; all qualification HOLD |

CP629: Monterey descriptor identity validation PASS on both hosts; no new build or runtime qualification.

CP630: 19 newly regenerated objects per host, 22 regenerated inputs in each exact 1,114-input relink; retained headers/toolchain and 1,092 other objects. Clean-source build and runtime qualification remain open.

CP632 verifies 13 Tahoe candidate source tag identities, but authoritative release association and tool compatibility remain HOLD; no Tahoe build or runtime.

CP633: clean public source structural validator regression PASS with GCC on both hosts and Clang on Ryzen; Intel Clang runtime dependency HOLD. No distribution qualification.

CP634: physical Intel Clang runtime repair and unmodified validator PASS; isolated MCP dependency HOLD. CP635: public Python verifier synthetic unit tests PASS on both development hosts. Distribution remains HOLD.

CP636: private source archive reproduction and unpacked tests PASS on both development environments; Python verifier copyright attribution and binary distribution HOLD.

CP637: four strict GCC builds pass 916 synthetic checks; each environment reproduces its own executable, cross-environment identity and Stage A release remain HOLD. Seven recorded review windows remain technically open.

CP638: self-contained source staging and historical CP335 Python source identity PASS; attribution and common pinned binary build HOLD.

CP639: six additional libkern source objects regenerated per host, 28 regenerated inputs in each exact relink; CP640: scoped Tahoe source/dependency comparison only. No runtime qualification change.

CP641: ARM post-kernel source inventory PASS; retained GPU/kext identity does not qualify x86 graphics, desktop, headless, or seamless execution. Component and transitive license closure remains open. See [platform reuse](post-kernel-platform.md).

CP641 plan approval is a documentation decision, not an additional technical result. Open runtime, software display, CPU Metal, host GPU backend, hosted GPU, desktop and seamless have independent future qualification. No new PASS is inferred from approval.

CP642: retained framebuffer helper passes six synthetic packed BGRA conversions and six truncated-input controls per host, with identical output hashes. Live display, stride support and GPU execution remain unqualified.

## CP643-755: scoped research results

- CP700: exact retained link on both hosts, 95 regenerated and 1,019 retained inputs; CP699: 91 independently staged units and 896 paths. Full clean-source reproduction and clearance remain HOLD.
- CP652-654: official release maps and selected device-header comparisons; source associations do not qualify a Tahoe build.
- CP644, CP661-689: synthetic framebuffer stride and numerical graphics checks; complete frameworks, licensing, live display and acceleration remain HOLD.
- CP745-747: scoped compiler frontend, ten code generation fixtures and original Blocks replay across both hosts; eight external imports remain in the Blocks group.
- CP739: six generic string objects linked with no unresolved imports, not a dynamic library. CP753: UUID relocatable group has four external imports. CP754: 249-header declaration stage; full SDK, dynamic linking and runtime remain HOLD.
- CP742-744: source-only archives reproduced; component-local verifier notice completed privately, scoped synthetic verifier contract passed. Public notice integration and release remain separate.
- CP755: shared preprocessed input produced byte-identical instrumented ELF objects; 229/229 native checks on each host. Independent preprocessing and final binaries differ; full common environment and Stage A release remain HOLD.

See [CP643-755 research update](../research/2026-11/updates-643-755/README.md). No new boot qualification or closed technical review is implied.

## CP756-775 scoped results

CP756-775: original Monterey declaration probes expose 18 missing generated userspace headers; retained-header Stage A preprocessing and object identities match, and source-built UBSan passes 916 unchanged fixture checks plus 24 arithmetic diagnostics. Native executable identity remains HOLD. CP771-775 independently regenerate 26 more kernel inputs (121 regenerated, 993 retained); the complete 1,114-input CP602 image remains byte-identical on both hosts. No new boot, full clean-source build, runtime, licensing or release qualification. [Research update](../research/2026-11/updates-756-775/README.md).

## CP776-795 scoped results

CP776-795: independent source regeneration and two local batch runs increased accepted regenerated inputs from 121 to 599 of 1,114; 515 remain retained. Both complete retained-input links match CP602. Shared generated-header blockers were resolved for selected groups; unresolved recipes and dependencies remain HOLD. No new boot, full clean-source build, runtime, licensing or release qualification. [Research update](../research/2026-11/updates-776-795/README.md).

## CP796-815 scoped results

CP796-815: accepted regenerated inputs increased from 599 to 692 of 1,114; 422 remain retained. Batch 02 completed all 209 candidates. Original C++ and assembly source staging advanced; derived-header provenance and historical assembler byte identity remain HOLD. Complete retained-input links match CP602 on both hosts. No new boot, full clean-source build, runtime, licensing or release qualification. [Research update](../research/2026-11/updates-796-815/README.md).

## CP816-835 scoped results

CP816-835: accepted regenerated inputs increased from 692 to 764 of 1,114; 350 remain retained. Historical assembler identities and residual Batch 01 recipes are resolved within their tested scope. Twelve historical UIO compatibility objects now match, while 17 distinct derived C++ dependency paths remain HOLD. Complete retained-input links match CP602 on both hosts. No new boot, full clean-source build, runtime, licensing or release qualification. [Research update](../research/2026-11/updates-816-835/README.md).

## CP836-855 scoped results

CP836-855: accepted regenerated inputs increased from 764 to 839 of 1,114; 275 remain retained. Historical IIG declarations and compatibility-header prerequisites are qualified within their tested scope, and all 64 CP811 original C++ candidates now match. Final build metadata and additional BSD objects also match. Complete retained-input links match CP602 on both hosts. No new boot, full clean-source build, runtime, licensing or release qualification. [Research update](../research/2026-11/updates-836-855/README.md).

## CP856-875 scoped results

CP856-875: accepted regenerated inputs increased from 839 to 920 of 1,114; 194 remain retained. Thirty-seven of forty HFS inputs match, and the first two bounded Batch 03 queues accept 23 original-source or existing project-authored objects. All complete retained-input links match CP602 on both hosts. Synthetic clock arithmetic passes; actual AMD clock return and timer delivery remain HOLD. No new boot, full clean-source build, runtime, licensing or release qualification. [Research update](../research/2026-11/updates-856-875/README.md).

## CP876-895 scoped results

CP876-895: accepted regenerated inputs increased from 920 to 1,012 of 1,114 (90.84%); 102 remain retained. All 38 historical MIG C source prerequisites match, with 35 corresponding objects admitted and three declaration compile failures held. Additional IOKit, CPU contract, libdispatch, compiler-rt, Mbed TLS and BearSSL objects match within their recorded scope. Complete retained-input links match CP602 on both hosts. Actual AMD clock return and timer delivery, full clean-source build, hosted runtime, source licensing and release remain HOLD. [Research update](../research/2026-11/updates-876-895/README.md).

## CP896-915 scoped results

CP896-915: accepted regenerated inputs increased from 1,012 to 1,050 of 1,114 (94.25%); 64 remain retained. Of the 1,050 regenerated inputs, 1,046 have independent source-stage evidence. Complete retained-input links match CP602 on both hosts. Scoped hosted userspace component and recovery regressions do not establish native XNU execution. AMD clock return and timer delivery, full clean-source build, hosted runtime, source licensing and release remain HOLD. [Research update](../research/2026-11/updates-896-915/README.md).

## CP916-935 scoped results

CP916-935: accepted regenerated inputs increased from 1,050 to 1,071 of 1,114 (96.14%); 43 remain retained. Of the 1,071 regenerated inputs, 1,067 have independent source-stage evidence. Complete retained-input links match CP602 on both hosts. All 20 checkpoints advance historical reproduction; no new boot or runtime qualification. AMD clock return and timer delivery, full clean-source build, native hosted execution, source licensing and release remain HOLD. [Research update](../research/2026-11/updates-916-935/README.md).

## CP936-955 scoped results

CP936-955: accepted regenerated inputs increased from 1,071 to 1,091 of 1,114 (97.94%); 23 remain retained. Of the 1,091 regenerated inputs, 1,087 have independent source-stage evidence. All 17 raw IIG implementation inputs match; ten final IIG objects were independently reproduced. Complete retained-input links match CP602 on both hosts. No new boot or runtime qualification. AMD clock return and timer delivery, clean-source build, native hosted execution, source licensing and release remain HOLD. [Research update](../research/2026-11/updates-936-955/README.md).

## CP956-975 scoped results

CP956-975: historical reproduction increased from 1,091 to 1,097 of 1,114 inputs (98.47%); 1,093 have independent source-stage evidence and 17 remain retained. Both retained-input links match CP602. A separate experimental pthread registration replacement passed dual-host compile/link, 144 synthetic cases and CP974 ordinary Broadwell-v2 TCG UP owned PID 1 console completion (92.09 and 91.61 seconds). CP975 inventories 255 compile inputs; license wording is not grant clearance. Actual provider/lifecycle and psynch regressions, native AMD admission, hosted execution, clean-source qualification and distribution remain HOLD. [CP956-975 research update](../research/2026-11/updates-956-975/README.md).

CP976-995: historical reproduction increased to 1,099/1,114 inputs (98.65%); 1,095 independently reconstructed source-stage inputs, 15 retained. CP985 reproduced both provider objects and the exact CP602 link on both hosts. CP982 reached owned diagnostic PID 1 in ordinary Broadwell-v2 TCG UP on both hosts with the separate standard integer header candidate (92.35 and 91.61 seconds). CP986 ordered-dependency HOLD and CP987 failed trace assertions remain recorded; CP988/989 explain the trace omission and verify scoped layouts. CP995 confirms pinned LLVM header and license-text provenance, not distribution clearance. Actual provider/lifecycle and psynch, AMD admission, native hosted, clean-source and distribution gates remain HOLD. [CP976-995 research update](../research/2026-11/updates-976-995/README.md).

## Historical functional priorities through DP356

The following records the earlier review. The current AFK-first direction and DP361 evidence are described at the top of this page.

At DP356 the project tracked CP602 build reproduction, standalone Monterey on Intel and AMD CPU models, and bounded FKI services in isolated Linux guests. The [DP356 record](../research/2026-12/updates-1336-1355/README.md) preserves its exact results and outstanding tests. [Current status](../README.md#current-status) covers the shared kernel now in development.

The public FKI reference is synchronized with AFK-surf v5; x86 integration and qualification remain open. The dedicated GRUB package targets built-in GPL FKI in Linux, with XNU as a separate payload. Compare hosted execution models using compatibility, failure containment, maintainability, host ownership and existing evidence before choosing one; the historical shadow-CR3 proposal is a hypothesis. A versioned semantic host-service contract and version/vendor adapters are intended, not an implemented production interface.

Dated reports in the [research journal](../research/README.md):

- <a id="research-update-cp996-to-dp016"></a>[CP996 to DP016](../research/2026-11/updates-996-1015/README.md)
- <a id="research-update-dp017-to-dp036"></a>[DP017 to DP036](../research/2026-11/updates-1016-1035/README.md)
- <a id="research-update-dp037-to-dp056"></a>[DP037 to DP056](../research/2026-11/updates-1036-1055/README.md)
- <a id="research-update-dp057-to-dp076"></a>[DP057 to DP076](../research/2026-11/updates-1056-1075/README.md)
- <a id="research-update-dp077-to-dp096"></a>[DP077 to DP096](../research/2026-11/updates-1076-1095/README.md)
- <a id="research-update-dp097-to-dp116"></a>[DP097 to DP116](../research/2026-11/updates-1096-1115/README.md)
