# Astra 1: from the working terminal to original Monterey launchd

December 15, 2026. Development source snapshot, not a binary release.

The common XNU 8020.140.41 kernel continues the optimized R112 line. Linux owns physical hardware and FKI manages the borrowed CPU and memory, with XNU providing Mach, BSD and Darwin userspace. Recovery is the first phase of the intended full Monterey desktop, not a second kernel or a Linux substitute for macOS. The earlier standalone and Fusion terminal results remain unchanged.

## Changes since the previous public report

| Step | Observed result | Scope |
| --- | --- | --- |
| Physical Astra diagnostics | Owner reported boot of the Linux platform diagnostics on the intended PC. | Not a physical XNU Recovery boot. |
| Optimized Fusion terminal | Intel KVM reached owned Darwin prompt in 12.448396 s and command response plus prompt in 12.787253 s. | Retained December 14 reference. |
| Recovery media and reader | Earlier reader returned -71. The corrected reader prepared verified media, and md0 became available. | Host reader, not graphical Recovery. |
| SIDT emulation | 1,137 decoder model completions and 38 refusals; UMIP preserved. XNU slot 723 replaced. | Initial ISO rejected by built-in FKI identity check (-8). |
| FKI binding | Replayed the changed built-in FKI worker, reused 2,410 of 2,411 recorded Linux inputs, regenerated exact matched identities. | XNU now enters, with SMEP and SMAP reported enabled. |
| HFS metadata | Corrected slot 1065 and installed a matched module, built-in FKI and XNU. Verified 21G83 BaseSystem mounted on md0 with COW; original launchd ran, SIP engaged, mount-phase-1 and data-protection announced. | Best observed Recovery progress. No GUI or successful helper completion. First stop XNUMAPS1 -116 at sequence 120043. |
| MAPS diagnostic | Rebuilt and packed the HFS pair with a failure-only reason marker. Original launchd ran again, SIP engaged. | Latest owner run stops earlier in XNUURET1, -22 at sequence 51590, with no MAPS refusal marker. |
| URET candidate | Added a proposed active-stack proof and reason diagnostics. Two real Kbuild syntax checks and exact patch applicability passed. | Separate unadmitted patch; no relink or runtime result. |

Latest boot reached the Apple bootstrapper with boot arguments `rd=md0 xnucow=1 serial=3`. The shared-region warning occurred again. It did not prevent original launchd from printing its version or SIP state. It remains an unresolved independent issue, especially with the current 512 MiB XNU grant. Earlier mount and data-protection messages do not identify the failing helper or establish the source of the first FKI rejection. The maintenance console after failed Recovery is Linux, not Apple Terminal.

| Artifact | Identity |
| --- | --- |
| HFS XNU | `e6ef620764340d1e6e15bbbdd9e2efd088e99b2fcf73b84030e215be2988125e` |
| Matching xnu.ko | `bc3aeda393d78f4d2caa3b072bca600d0af1bcf9a5101be3f73208cc96a689bf` |
| Earlier HFS Linux build ID | `475acb69745d9d1af3898fa96549e66b236560f8` |
| Latest diagnostic Linux build ID | `d6426aa9082a515db1400a66fe37dbb7bf207c03` |
| Latest diagnostic bzImage | `06480e586fc2ceb83d34e020bafce1d5764b6bf51ac9a5dcd8e5f85b429d929a` |

The latest first failure was at host elapsed time 70.142140 s, stage dispatch, grant 1, epoch 2, seq 51590, XNUURET1 (`0x584e555552455431`), rc=-22. This does not erase the earlier MAPS rejection. Investigate the URET guard and the possible cross-thread window lifetime error without changing service admission or ignoring a refusal.

## Source recovery and how to contribute

The [Astra history](../../../../targets/monterey/astra/HISTORY.md) is the navigation map from the first experimental XNU kernels, GRUB direct standalone terminal, framebuffer demonstration, stock Liquorix download, Linux/FKI terminal and optimized R112 up through the current Recovery work. It includes source layouts, recipes, hashes, tool pins and the actual open implementation, not only reports or a link to a fork. The [stage guide](../../../../targets/monterey/astra/STAGES.md), [source file index](../../../../targets/monterey/astra/FILES.md) and [next task](../../../../targets/monterey/astra/NEXT.md) explain where to start and which inputs are still missing.

Local source recovery retained 25 earlier ordered kernel inventories, five shared link profiles and the Hosted comparison, and 20 FKI stages. It checked 7,567 historical dependency references (3,037 distinct contents), 1,115 eligible XNU dependency scans, 18 matching sample objects and six IPC object comparisons. The initial runtime and owner recipes still depend on prior local build artifacts. The earliest image has 43 of 993 object identities without a proven later match; two unqualified IIG texts block slots 946 through 948. No complete clean-source build or portable boot from a fresh clone is claimed.

The KC review observed zero missing external names in the decoded references but eight segment placement conflicts. The DATA deficit is 872,448 bytes. The staging area consumes 1 MiB and is part of ABI 9. See the [read-only KC investigation archive](../../../../targets/monterey/astra/diagnostics/kc/README.md). Both KC admission and DIRECT remain HOLD. A 21G72 donor is not presumed compatible without verification.

The drivers and reference revisions are recorded in the [driver map](../../../../targets/monterey/astra/drivers/DRIVER-MATRIX.json). Follow the pinned x86_64 port first, AFK second, Beringia where applicable. The achieved 12/12 networking and 7/12 graphics object compilation counts do not qualify device activation or WindowServer.

## What remains

1. Preserve the exact terminal baseline and verify the first failing XNUURET1/MAPS transition. Protect the existing MM, IRQ, user-return, recall, UUID, code-signing and ownership checks.
2. Finish launchd boot tasks, shared-region integration, actual device matching, writable Recovery state and an original WindowServer/Recovery Springboard session. Verify real mouse, keyboard, Terminal, Disk Utility and networking.
3. The seven-entry GRUB menu may advertise only qualified operations as available. Recovery / Live is the USB default. The Darwin framebuffer console and Linux maintenance are separate. SSD/NVMe installation, installation continuation and installed desktop are disabled until validated. After installation the intended normal boot is straight to the desktop, without USB or a test terminal.
4. Finish standalone reproduction and portable binding, source-generated runtime and verified media assembly. Then qualify the installed system, actual physical Intel/AMD operation and hardware acceleration. Keep owner-only inputs private. No Apple binary or private image is part of this snapshot.

Keep the project open to independent contributors. Save each subsequent experiment's source, receipt summary and recipe in a reviewed local commit before the next boot. Preserve upstream authorship and applicable license notices. Source recovery does not itself establish a complete legal redistribution review or a deployable release.
