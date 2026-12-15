# DP361: The road to a desktop

[December 15 source snapshot and original Monterey launchd](reports/2026-12-15-astra-source-and-recovery.md) records the latest Recovery boot evidence and open FKI failure. The historical results below are retained.


December 5, 2026. Interim report following DP356 (CP1355), covering CP1356-1359 and open DP361. No new release or technical review closure.

DP361 is our kernel baseline for the hosted desktop; QEMU provides isolated kernel and userspace diagnostics. The integrated 1,114-object build produces the same kernel on two independent development hosts. Standard GNU GRUB reaches the project-owned PID 1 on Intel Broadwell-v2 and AMD EPYC-Milan-v1 under single-vCPU QEMU TCG. The original console captures show XNUL_PID1_624_PASS, HFS root mount and SMEP/SMAP enabled. We now test original Darwin userspace components incrementally on this kernel, changing it only when a demonstrated functional need warrants a reproducible test. This is not bare-metal or desktop qualification.

The dated measurements on this page use the December 5 kernel. For the accepted execution-root baseline, see the [current qualification matrix](../../../docs/qualification-matrix.md#current-status). The [December 11 shared Monterey component report](reports/2026-12-11-shared-monterey-component-verification.md) records the earlier loader and userspace work.

The [Darwin terminal and two-window desktop report](reports/2026-12-12-darwin-terminal-and-two-window-desktop.md) records actual standalone execution, the owner screenshot, R93 ENTRY refusals and the R95 owner build. The [previous BSP boundary report](reports/2026-12-12-monterey-bsp-execution-boundary.md) retains its original scope.

## One kernel, two machines

| Host | QEMU guest | PID 1 visible by |
| --- | --- | --- |
| Intel development host | Broadwell-v2, pc, TCG UP | 109 s |
| Ryzen development host | EPYC-Milan-v1, pc-i440fx-7.1, TCG UP | 145 s |

Both runs have one vCPU and 512 MiB RAM. Both register captures show CPL=3. The serial log lacks the marker; the original VGA screenshots show it. Capture times are observation bounds, not performance measurements. The static project-owned fixture is installed as /sbin/launchd; it is not Apple's launchd.

![Intel Broadwell PID 1](intel-pid1.png)

The two console captures are visually similar and do not identify the CPU vendor. We show one representative original capture above, from the Intel run. The recorded QEMU configurations distinguish the two tests: `-machine pc,accel=tcg -cpu Broadwell-v2` on diya and `-machine pc-i440fx-7.1,accel=tcg -cpu EPYC-Milan-v1` on Ryzen. Both used `-smp 1 -m 512`. The [original AMD capture](amd-pid1.png) remains available for verification. [Screenshot hashes](SHA256SUMS).

Kernel SHA-256 on both hosts: `574ec2e4bd50dff273b408a2646c7efc2b47b813e441eda64a6ac323dc8071de`. Separate ISO identities: Intel `0cea76786800338dbf2509aa44d2b650645ae86e2a7dd8862ea71e038b9d490d`; AMD `69171eb7d3d90457575508a59f4ce0e42dc8d4562100418500bd91b3ad3d5905`. Retained root/modules and installed tools; clean public source reconstruction remains HOLD.

## Since DP356

- DP357 / CP1356: bounded width-only PM/TSC retry on diya with unchanged validator; Ryzen read timeouts inconclusive.
- DP358 / CP1357: canonical CPU/VMM publication and 75 ms RTC calibration; scoped Milan/Broadwell PID 1 on Intel host and Milan TCG on Ryzen Hyper-V. Ordinary AMD rejection control retained.
- DP359 / CP1358: canonical FPU metadata and original CPUID refresh; both model PID 1 controls on Intel host.
- DP360 / CP1359: original early FPU getters and refresh, XSAVE 576 to 832; both model GRUB PID 1 controls on Intel host, legacy and ordinary rejection controls retained.
- DP361 (open): integrated dual-host build and console observations above. Original OSAtomic/PFZ, stdio/exit, unfair locks, cancellation, mutex, condition variables, semaphore wrappers, generated syscalls, Mach init and MIG reply code compile and link in a partial runtime. 47 unresolved imports remain. Task MIG source compiles, not yet linked. Allocator and pthread lifecycle/JIT contracts remain open. No execution claim for the new runtime objects.

## Earlier checkpoint evidence

Primary receipt SHA-256 values from the journal:

- DP357: `c77487eb5b21ef8428d5979387d7c6df308981abd963e3127b3c940c1d55747a`
- DP358: `bdf943a451cc74e1af0b012913464b8294192e9b7c3434553c24cb38ca88ec55`
- DP359: `e1bb7dc1c1182279ab4e5759cef0e7b86123c96c86481c80d7f6267cbefc60f0`
- DP360: `879d35e929361fe27cccf65075ae1cc7dbb9f4cb8381116b2885e470fd37a29b`

## Road to a desktop: milestone index

**25% (2 of 8 scoped milestones complete).** Each completed milestone contributes one eighth. This is a roadmap index, not an estimate of time, work remaining, or overall operating-system completion. No credit for compile/link alone at execution milestones. All existing qualification gates remain separate.

| Milestone | State |
| --- | --- |
| Integrated kernel build | Complete |
| Intel and AMD PID 1 under QEMU | Complete |
| Mach userspace and IPC | In Progress |
| Pthread and synchronization | In Progress |
| LibSystem and dyld | In Progress |
| Original launchd | Pending |
| Darwin applications | Pending |
| Functional Linux-hosted PC desktop | Pending |

## From here to the desktop

The current product priority is native hosted XNU entry and FKI memory/CPU integration on Intel and AMD, following AFK-surf. Preserve the existing VM-only test path to exercise original Mach traps, commpage, time, synchronization and IPC independently where eligible. Integrate version-matched LibSystem and dyld, original launchd, applications, display and input in the hosted environment. Hosted and XNU Fusion are developed in parallel from one Monterey implementation. Hosted uses an existing Linux installation; Fusion adds standard GNU GRUB, dedicated Liquorix and Recovery/installation provisioning. The intended shared module layout is fki.ko and xnu.ko. Hosted component validation comes first where practical, but Fusion development does not wait for a finished Hosted system. Linux retains the drivers and hardware; this minimizes unnecessary kernel changes and keeps component license boundaries explicit. Report each meaningful result with the exact kernel identity, executable/test scope, host and result, evidence and remaining blockers. Dates distinguish progress reports within DP361; a new kernel number is not required. All existing HOLDs remain, including ordinary AMD admission, SMP, physical/hosted qualification and source/license clearance. No installable release.

## Dated reports within DP361

This page is the baseline and index, not a replacement for the older DP chronology. The first report records the integrated kernel and dual-host PID 1 observations above. Subsequent reports live beside this page under `reports/YYYY-MM-DD-topic.md`, with a distinct topic for each meaningful result. Each records the baseline kernel hash, the executed test or build/link scope, host/model, result, evidence, limits, and next step. Link each new report here. The public manifest points to the latest report and the same milestone index. The index is updated only when a functional milestone is demonstrated. Publish every ten significant verified DP361 development results; historical twenty-checkpoint technical reviews remain separate. No new DP number is needed just to publish a userspace result.

[Previous reviewed chronology](../updates-1336-1355/README.md).

- [December 5, 2026: XNU Fusion and FKI v5, results 1-10](reports/2026-12-05-xnu-fusion-fki-v5.md).

- [December 5, 2026: XNU Fusion memory, ownership and CPU context, results 11-20](reports/2026-12-05-xnu-fusion-memory-context.md).

- [December 5, 2026: XNU Fusion address ownership and entry, results 21-30](reports/2026-12-05-xnu-fusion-address-entry.md).

- [December 5, 2026: XNU Fusion, Linux owns the machine, results 31-40](reports/2026-12-05-xnu-fusion-linux-owns-machine.md).

- [December 5, 2026: XNU Fusion, Stop before you free, results 41-50](reports/2026-12-05-xnu-fusion-stop-before-free.md).

- [December 5, 2026: XNU Fusion, Code and ownership, results 51-60](reports/2026-12-05-xnu-fusion-code-and-ownership.md).

- [December 6, 2026: XNU Fusion, Toward bootstrap, results 61-64 and open 65](reports/2026-12-06-xnu-fusion-toward-bootstrap.md).

- [December 6, 2026: XNU Fusion, Building the kernel, results 61-70](reports/2026-12-06-xnu-fusion-building-the-kernel.md).

- [December 6, 2026: XNU Fusion, The bootstrap boundary, results 71-80](reports/2026-12-06-xnu-fusion-the-bootstrap-boundary.md).

- [December 8, 2026: XNU Fusion, The first bootstrap return, extraordinary results 81-87](reports/2026-12-08-xnu-fusion-the-first-bootstrap-return.md).

- [December 9, 2026: XNULINUX, Shared Monterey Module Integration, extraordinary results 88-90](reports/2026-12-09-shared-monterey-module-integration.md).

- [December 10, 2026: First complete shared Monterey candidate build and standalone regression](reports/2026-12-10-first-complete-shared-monterey-build.md). Unnumbered build evidence; no hosted activation.

- [December 11, 2026: Shared Monterey component verification](reports/2026-12-11-shared-monterey-component-verification.md). Open firmware, checked loan plans and an HFS+ volume containing a source-built Darwin program.

- [December 11, 2026: A Linux-owned first execution root](reports/2026-12-11-linux-owned-execution-root.md). Synthetic TCG execution with active PTI; direct Monterey entry remains held.

- [December 11, 2026: Monterey BSP, clock and VM integration](reports/2026-12-11-monterey-bsp-clock-and-vm-integration.md). Unnumbered source, link and modeled component evidence; DIRECT held.

- [December 12, 2026: Monterey, the last eleven imports, R91-R92](reports/2026-12-12-monterey-bsp-execution-boundary.md). Actual image builds, negative MODPOST and linked return verification; no runtime milestone.

- [December 12: Darwin terminal and two-window desktop, R93-R95](reports/2026-12-12-darwin-terminal-and-two-window-desktop.md).

  Standalone GRUB/XNU, not dual-kernel boot.

- [December 13: Fusion reaches late Monterey startup, R105-R110](reports/2026-12-13-fusion-late-monterey-startup.md).

- [December 14: Fusion mounts Darwin root and reaches the first init program](reports/2026-12-14-fusion-darwin-root-and-init-loader.md). Unnumbered functional continuation after R111; no completed Fusion userspace.

- [December 14: R112, first functional Fusion Darwin terminal](reports/2026-12-14-fusion-first-darwin-terminal-r112.md).

- [December 14: R112 optimized Fusion terminal, 12.787 seconds](reports/2026-12-14-fusion-optimized-terminal-r112.md).
