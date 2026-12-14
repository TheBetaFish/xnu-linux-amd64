# Research journal

The research journal records the original test environment and measured boundary of each result. For the current candidate, use [R112 first functional Fusion Darwin terminal](2026-12/dp361-interim/reports/2026-12-14-fusion-first-darwin-terminal-r112.md) and [Current Status](../README.md#current-status). The [December 10 build](2026-12/dp361-interim/reports/2026-12-10-first-complete-shared-monterey-build.md) has its own standalone observation.

## DP361 interim update (December 5, 2026)

The December 5 baseline linked 1,114 objects on two development hosts. Broadwell-v2 and EPYC-Milan-v1, each under single-vCPU TCG, reached a project-owned PID 1. The [DP361 report index](2026-12/dp361-interim/README.md) links the original console captures and the later dated reports. The eight-stage desktop index belonged to that baseline.

For a quick overview, see the [current status](../README.md#current-status). If this is your first visit, the [getting-started guide](../docs/getting-started.md) is a shorter route into the project. This journal is the engineering record, including things that did not work. The monograph tells the story behind the experiments; the reports and manifests let you check the claims. A failure worth understanding belongs here just as much as a successful run.

For chronological individual experiments, see the [research monograph](monograph/README.md). The monograph contains 47 individual historical accounts through R0047 (CP68); the indexed journal contains 1,334 records through DP356 (CP1355), not 1,334 completed chapters. The next public chapter is R0048 (CP69). The [latest chronology](2026-12/updates-1336-1355/README.md) is independent of the individual monograph. Earlier thematic results are documented through CP612, followed by [chronological CP613-620 outcomes](2026-11/checkpoint-613-620.md) and [CP621](2026-11/checkpoint-621.md), [CP622](2026-11/checkpoint-622.md), [CP623](2026-11/checkpoint-623.md), [CP624](2026-11/checkpoint-624.md), [CP625](2026-11/checkpoint-625.md), [CP626](2026-11/checkpoint-626.md), [CP627](2026-11/checkpoint-627.md), [CP628](2026-11/checkpoint-628.md), [CP629](2026-11/checkpoint-629.md), [CP630](2026-11/checkpoint-630.md), [CP631](2026-11/checkpoint-631.md), [CP632](2026-11/checkpoint-632.md), [CP633](2026-11/checkpoint-633.md), [CP634](2026-11/checkpoint-634.md), [CP635](2026-11/checkpoint-635.md), [CP636](2026-11/checkpoint-636.md), [CP637](2026-11/checkpoint-637.md), [CP638](2026-11/checkpoint-638.md), [CP639](2026-11/checkpoint-639.md), [CP640](2026-11/checkpoint-640.md), [CP641](2026-11/checkpoint-641.md), [CP642](2026-11/checkpoint-642.md), [CP643-755 chronological outcomes](2026-11/updates-643-755/README.md), [CP756-775 chronological outcomes](2026-11/updates-756-775/README.md), [CP776-795 chronological outcomes](2026-11/updates-776-795/README.md), [CP796-815 chronological outcomes](2026-11/updates-796-815/README.md), [CP816-835 chronological outcomes](2026-11/updates-816-835/README.md), [CP836-855 chronological outcomes](2026-11/updates-836-855/README.md), [CP856-875 chronological outcomes](2026-11/updates-856-875/README.md), [CP876-895 chronological outcomes](2026-11/updates-876-895/README.md), [CP896-915 chronological outcomes](2026-11/updates-896-915/README.md), [CP916-935 chronological outcomes](2026-11/updates-916-935/README.md), [CP936-955 chronological outcomes](2026-11/updates-936-955/README.md), and [CP956-975 chronological outcomes](2026-11/updates-956-975/README.md).

Experimental milestones, not product releases. Current development runs in parallel on Intel and AMD Ryzen. Historical reports retain the original CPU, accelerator and test scope. Runtime results listed here concern standalone research unless explicitly stated otherwise.

The [platform scope and evidence overview](../docs/platform-scope.md) connects the individual research tracks to the complete PC-oriented XNU/Darwin platform goal. It does not replace historical reports or broaden their qualification.

## Cycle reports

The original reports identify the candidate, test environment and result in journal order. The [latency charts and measurements](2026-11/updates-996-1015/benchmarks/README.md) accompany the first cycle in the table.

| Records | Subject |
| --- | --- |
| <a id="research-update-cp996-to-dp016"></a>CP996 to DP016 | [HFS ancestry, FKI deadlines and latency measurements](2026-11/updates-996-1015/README.md) |
| <a id="research-update-dp017-to-dp036"></a>DP017 to DP036 | [Milan clock calibration and Intel timer return](2026-11/updates-1016-1035/README.md) |
| <a id="research-update-dp037-to-dp056"></a>DP037 to DP056 | [Hosted entry, time diagnostics and memory-loan lifetime](2026-11/updates-1036-1055/README.md) |
| <a id="research-update-dp057-to-dp076"></a>DP057 to DP076 | [Monterey MIG declarations and userspace provider objects](2026-11/updates-1056-1075/README.md) |
| <a id="research-update-dp077-to-dp096"></a>DP077 to DP096 | [SDK provider linking and standalone bootstrap](2026-11/updates-1076-1095/README.md) |
| <a id="research-update-dp097-to-dp116"></a>DP097 to DP116 | [GRUB, owned PID 1 and TSC samples](2026-11/updates-1096-1115/README.md) |
| <a id="research-update-dp117-to-dp136"></a>DP117 to DP136 | [Clock epoch and private accounting](2026-12/updates-1116-1135/README.md) |
| <a id="research-update-dp137-to-dp156"></a>DP137 to DP156 | [Clock calibration and the first private store](2026-12/updates-1136-1155/README.md) |
| <a id="research-update-dp157-to-dp176"></a>DP157 to DP176 | [CPU discovery, native clock and NX](2026-12/updates-1156-1175/README.md) |
| <a id="research-update-dp177-to-dp196"></a>DP177 to DP196 | [Native pmap, VM and kernel bootstrap](2026-12/updates-1176-1195/README.md) |
| <a id="research-update-dp197-to-dp216"></a>DP197 to DP216 | [VM startup](2026-12/updates-1196-1215/README.md) |
| <a id="research-update-dp217-to-dp236"></a>DP217 to DP236 | [VM bootstrap and allocator accounting](2026-12/updates-1216-1235/README.md) |
| <a id="research-update-dp237-to-dp256"></a>DP237 to DP256 | [Allocator initialization and a failed assertion](2026-12/updates-1236-1255/README.md) |
| <a id="research-update-dp257-to-dp276"></a>DP257 to DP276 | [Mach IPC and mapping reserve initialization](2026-12/updates-1256-1275/README.md) |
| <a id="research-update-dp277-to-dp296"></a>DP277 to DP296 | [LAPIC expiration before interrupt delivery](2026-12/updates-1276-1295/README.md) |
| <a id="research-update-dp297-to-dp316"></a>DP297 to DP316 | [LAPIC delivery and overlapping CPU record construction](2026-12/updates-1296-1315/README.md) |
| <a id="research-update-dp317-to-dp336"></a>DP317 to DP336 | [CPU/VMM metadata and reader lifetime](2026-12/updates-1316-1335/README.md) |
| <a id="research-update-dp337-to-dp356"></a>DP337 to DP356 | [FPU ownership and CPU admission](2026-12/updates-1336-1355/README.md) |

## [November 2026](2026-11/README.md)

| Topic | Report |
| --- | --- |
| Toolchain | [Build and strict executable link](2026-11/toolchain/build-and-link.md) |
| Boot | [Firmware and clock qualification](2026-11/boot/firmware-and-clock.md) |
| Memory | [Mach VM bootstrap](2026-11/memory/mach-vm.md) |
| Memory | [Typed allocator qualification](2026-11/memory/typed-allocation.md) |
| Scheduler | [Scheduler and Mach IPC bootstrap](2026-11/scheduler/bootstrap.md) |
| IOKit | [Platform and BSD initialization](2026-11/iokit/platform-and-bsd.md) |
| Crypto | [Provider qualification](2026-11/crypto/provider-qualification.md) |
| Crypto | [Diagnostic registration checkpoint](2026-11/crypto/registration-checkpoint.md) |
| Filesystem | [First root mount](2026-11/filesystem/first-root-mount.md) |
| Filesystem | [First named file read](2026-11/filesystem/first-file-read.md) |
| Toolchain | [Kernel-mode MIG generation](2026-11/toolchain/mig-kernel-mode.md) |
| IOKit | [IIG compatibility](2026-11/iokit/iig-compatibility.md) |
| Userspace | [Native PID 1 and terminal-only replay](2026-11/boot/pid1-terminal-replay.md) |
| Host integration | [Intel FKI ordinary Linux-context tests](2026-11/hosted/fki-host-services.md) |
| Host integration | [Intel CPU transition mechanisms and negative controls](2026-11/hosted/intel-transition-mechanisms.md) |
| Host integration | [Selected linked XNU code and hostcalls](2026-11/hosted/linked-xnu-and-hostcalls.md) |
| Host integration | [Representative Linux 6.x compatibility matrix](2026-11/hosted/linux-kernel-compatibility.md) |
| Host integration | [First physical Intel ring-0 execution](2026-11/hosted/physical-ring0.md) |
| Host integration | [Split FKI memory service and open-source boundary](2026-11/hosted/split-memory-service.md) |
| Host integration | [Native VM page descriptors and hosted page ownership](2026-11/hosted/vm-page-ownership.md) |
| Host integration | [Multi-session FKI ownership and corrected warning gate](2026-11/hosted/fki-smp-and-warning-regression.md) |
| Host integration | [Linux-backed aliases and concurrent mapping lifetime](2026-11/hosted/mapping-lifetime.md) |
| Host integration | [Source-backed VM objects and resident hashing](2026-11/hosted/vm-object-resident.md) |
| Host integration | [Restricted final reference and process address-space isolation](2026-11/hosted/vm-final-reference-and-address-spaces.md) |
| Host integration | [Actual FKI process mappings and reference tickets](2026-11/hosted/owned-process-memory.md) |
| Host integration | [Inactive root ownership and cancellation](2026-11/hosted/inactive-root-lifecycle.md) |
| Host integration | [Indexed VM and integrated boot metadata](2026-11/hosted/indexed-map-and-boot-metadata.md) |
| Host integration | [Hosted clock, entropy and PRNG lifecycle](2026-11/hosted/hosted-clock-entropy-runtime.md) |
| Host integration | [Hosted startup, scheduler and private IPC](2026-11/hosted/hosted-startup-scheduler-ipc.md) |
| Host integration | [Hosted task ownership and ledger research](2026-11/hosted/hosted-task-ledger.md) |
| Host integration | [Hosted task, thread and IPC resource lifecycle research](2026-11/hosted/hosted-task-thread-ipc.md) |
| Host integration | [Hosted provenance and reproduction research](2026-11/hosted/hosted-provenance-reproduction.md) |
| Project history | [Intel repository separation](2026-11/history/intel-repository-separation.md) |
| Project history | [Public progress update: native Darwin PID 1](2026-11/history/public-progress-update-01.md) |
| Host integration | [Cross-host OSFMK reproduction and AMD KVM qualification](2026-11/hosted/osfmk-cross-host-reproduction.md) |
| Machine layer | [Full executable reproduction and early AMD machine-layer research](2026-11/hosted/amd-machine-layer.md) |
| Machine layer | [Topology, Darwin ABI, extended-state metadata and build reproducibility](2026-11/hosted/topology-state-and-reproducibility.md) |
| Machine layer | [Vendor-aware machine-layer contracts and early runtime validation](2026-11/hosted/amd-machine-layer-followup.md) |
| Hardware qualification | [Native AMD KVM component replay and SRSO qualification](2026-11/hosted/native-amd-kvm.md) |
| Machine layer | [AMD standalone startup (CP498-555)](2026-11/hosted/amd-startup-498-555.md) |
| Machine layer | [Machine lifecycle and image reproduction (CP556-598)](2026-11/hosted/amd-machine-lifecycle-556-598.md) |
| Machine layer | [Commpage and provenance (CP599-612)](2026-11/hosted/commpage-reproduction-599-612.md) |
| Project history | [Engineering history and evidence audit through CP612](2026-11/history/engineering-history-through-612.md) |
| Development tooling | [AI tooling interruption and support escalation](2026-11/history/ai-assisted-tooling-incident-2026-11-26.md) |
| Cross-cutting | [Failed approaches and lessons](2026-11/lessons-learned.md) |

See also the [selected evidence manifest](2026-11/evidence-manifest.md).

Reports are selected thematic summaries. Complete reproduction bundles and individual checkpoint coverage remain under preparation.

The [public metadata validator regression](../tests/hosted/monterey/mach-header-validator/README.md) is independently runnable. Reports remain scoped to their original evidence; individual chapters and historical results have not all been independently replayed.

These records support the [XNU for the PC philosophy](../docs/project-philosophy.md). Historical Intel-specific results retain their original scope.

[CP976-995 research update](2026-11/updates-976-995/README.md).

---

<p align="center">
  <sub>Support the maintainer via the existing <a href="https://diyaudio.rs/">diyAudio.rs</a> donation button. Thank you!</sub>
</p>

<p align="center">
  <a href="https://www.paypal.com/cgi-bin/webscr?cmd=_s-xclick&amp;hosted_button_id=AEXH39XRNHZQ2&amp;currency_code=EUR"><img src="https://img.shields.io/badge/PayPal-donate-0070BA?logo=paypal&amp;logoColor=white" alt="Donate via PayPal"></a>
</p>
