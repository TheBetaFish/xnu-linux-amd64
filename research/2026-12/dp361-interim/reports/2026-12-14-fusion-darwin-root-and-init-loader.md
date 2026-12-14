# Fusion mounts Darwin root and reaches the first init program

December 14, 2026. DP361 development report. Two owner-built, isolated Intel KVM boots demonstrate a new functional frontier. Not a release.

A terminal in the standalone Darwin guest was an important earlier result. This time the kernel reached a different milestone: Linux started the FKI execution path, Monterey completed its boot-time memory seal, and the Darwin HFS filesystem was mounted. The next build reached the loader for the first Darwin process. The shell has not started through Fusion yet.

**Adapt XNU to the PC, not the PC to the Mac.**

## From late initialization to the root filesystem

The [December 13 report](2026-12-13-fusion-late-monterey-startup.md) records R105-R110, including the intervening R96-R104 integration history. The final numbered observation, R111, correlated the rejected memory publication with a 32-bit commpage data mapping that requested writable and executable supervisor access. The original observer receipt was incomplete; the preserved inputs, serial and trace were reviewed separately. The provider refused the mapping.

The subsequent commpage change separates data and executable text permissions using the existing Monterey VM interfaces. The first real boot of that correction progressed to a BSP timer fault. A targeted timer-publication correction retained the commpage work, changed one XNU object and re-bound the affected loader identities. The next owner build passed the prior timer stop and reached the Darwin root.

| Owner run | Actual outcome | First recorded stop |
| --- | --- | --- |
| M6Gn84zB | Original XNU startup, SEAL, BSD root md0, HFS XNULROOT mounted at 68.185 s | MAPS, EINVAL, sequence 78232 |
| gzKWHya1 | Same XNU image, revised Linux/FKI user-boundary implementation; HFS root at 67.835 s and init loader at 67.973 s | PMAP, EACCES, sequence 78382 |

Both used a private Kaby Lake KVM guest, two Linux vCPUs, one XNU BSP, 1216 MiB of guest RAM and a 256 MiB initial XNU grant. The final wrappers timed out after the guest failures; timeout status is not the cause of either stop. Image, module, ISO readback and final saved run manifests were independently checked.

## The first process is the next concrete boundary

The second boot reached the following milestones, transcribed from the original serial observations:

```text
hfs: mounted XNULROOT on device b(1, 0)
VM Swap Subsystem is ON
load_init_program: attempting to load /sbin/launchd
```

The last line is a loader attempt, not successful execution. This private root contains the project-owned development init program, not Apple's launchd. The next PMAP publication was rejected with EACCES at revision 6856, with the memory seal still active. The exact rejecting predicate is not established. Static inspection of the selected XNU identifies the first argument copyout after the loader message; allocation and task-map republication are the next concrete dependencies to investigate. This is a source-level lead, not a recorded runtime call stack.

The intervening MAPS blocker involved the Linux CPU-policy admission for a user address space. The revised FKI boundary uses the existing Linux mitigation selection and a more restricted user mapping. Component builds and independent review preceded the owner build, including a correction to asynchronous event classification. The observed boot proceeded beyond the previous MAPS stop. This does not yet qualify CPL3 execution, complete isolation or all interrupt and return paths. Haswell without SMAP remains a compatibility dependency; native AMD and the other physical references need their own evidence.

## What this means for the product

| Milestone | Scope |
| --- | --- |
| GRUB, Linux, FKI and original Monterey startup | Observed in isolated Kaby Lake KVM |
| VM initialization, scheduler, boot-time SEAL and Darwin HFS root | Observed in the two latest owner runs |
| Previous MAPS rejection | Not repeated in the later run |
| First init loader attempt | Observed; execution not confirmed |
| First CPL3 instruction, successful PID 1, Mach IPC, PTY and shell through Fusion | Open |
| Hardware-accelerated desktop, physical Fusion, complete Hosted runtime and original macOS userspace | Open |

The [standalone R94 desktop](2026-12-12-darwin-terminal-and-two-window-desktop.md) remains a separately demonstrated regression workload. Its screenshots are not Fusion screenshots. KVM is an isolated development environment; the product direction remains Linux-owned physical hardware with shared XNU/FKI infrastructure.

## Boot time and physical hardware

The earlier run contains two approximately 30-second gaps, together accounting for about 60 of its 68 seconds before the stop. The first is consistent with the RTC/NVRAM service wait in IOKitInitializeTime; the missing service has not been uniquely identified. The second matches the IOBSD resource wait in IOFindBSDRoot and the !BSD timeout message. The later run retains both delays. They are not a benchmark of a complete boot. Removing their arithmetic duration is not a measured speedup.

The maintainer's objective, after the functional terminal and a reproducible baseline, is ordinary operating-system responsiveness on real PCs. An 8-16 second boot is an aspirational target, subject to hardware, firmware and measured start/end conditions. Provide the real platform services rather than pretending that they are ready. Separate development fixtures and unnecessary tracing from the ordinary build; preserve required protections and regression coverage. Scale memory allocation, CPU use and SSD/NVMe I/O through the Linux-owned resource model. Investigate integrated and discrete graphics and genuine Metal acceleration using appropriate existing Linux and AFK mechanisms. Software display alone is not GPU acceleration.

The next sequence remains: resolve the actual PMAP failure; demonstrate development PID 1, IPC, PTY and terminal; consolidate and optimize the working system; investigate a real version-matched Recovery/BaseSystem; then the complete macOS userspace. Each stage requires its own evidence. No proprietary Apple software, private test media or kernel binaries accompany this report. See the [distribution policy](../../../../LICENSES/README.md).

## Evidence and attribution

The maintainer directed the work and ran the Linux image builds and isolated boots. Earlier Astra Ultra work supplied the timer component candidate. Anthropic Claude implemented the subsequent binding and CPL3 candidate and corrections; OpenAI GPT-6.2 independently reviewed the inputs, component reports, prepared integration and reconciled the actual owner evidence. Cloud component builds used a different compiler from the owner build and are not identical-image evidence. No new result ordinal has been assigned after R111.

| Evidence identity | SHA-256 |
| --- | --- |
| R111 reviewed receipt | `7b6b1cb2931cf1e292dffd9de22288fa6e9966896117bc5276707f774fb9fc7f` |
| M6Gn84zB serial | `128a21996e8eea386003737b98e081bfaadda321c888aa7c08d67a05c017e861` |
| gzKWHya1 serial | `3cd90b8600a6ab9073b4e622cab7cc2bc8d6c2348dc4249b6543280d6b3a400c` |
| gzKWHya1 final boot manifest | `b308e9600dc2176204c20f2e8f4c47a4cbc00de2c238feb5d2a620da4b13fa93` |
| Monterey XNU | `8db720188cea64d9e5f701d21525e4676999935f573918f2b25a2a147952baf0` |
| Current Linux image | `018276b1f7142bb55e010819a7a3fdceac7a97a7acb6d301e8a7a96d43db2aea` |
| Provider overlay manifest | `02e38dd23416bce5494724b08f0f4a6145098393931df75cdaaf3eea90d11e0b` |
| Loader module | `fc46c796e134cb9cc085bf3251b99cae837d1d676a17f8405d951fab25ac7d05` |
| Boot ISO | `c0092ba2e27702a9b115c091ffddc7cdc36bd10d55695c20c88e6d2b15f9c78d` |

These identify retained private evidence, not publicly downloadable artifacts. The existing production DIRECT, independent Hosted and physical qualification, clean-source reconstruction and licensing gates remain open.

Previously reviewed references: [AFK-surf/xnulinux](https://github.com/AFK-surf/xnulinux/tree/583b9a1e08b3af0f697031c3c7078c930d71162a), [Beringia](https://github.com/cxgreat2014/Beringia/tree/39980d4b397360cd65b0adeff35b8fd8b68dacc5), [x86_64 reference port](https://github.com/surprizeattackxx-dotcom/xnulinux/tree/4ba77c84f90dbe7273de22fe2e470df07664a34c), and [Apple Monterey XNU](https://github.com/apple-oss-distributions/xnu/tree/27b03b360a988dfd3dfdf34262bb0042026747cc). Original authorship and licenses remain intact.

[Qualification matrix](../../../../docs/qualification-matrix.md) · [Roadmap](../../../../docs/roadmap.md).
