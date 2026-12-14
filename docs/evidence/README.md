# Evidence and demonstrations

Use the report that matches the kernel identity, CPU and test environment you want to check.

## Where to start

| Evidence | Report | What it establishes |
| --- | --- | --- |
| Shared kernel and open Darwin component media | [December 11 shared Monterey component verification](../../research/2026-12/dp361-interim/reports/2026-12-11-shared-monterey-component-verification.md) | Incremental kernel link, module import checks, ordinary-process tests and HFS+ file round-trip |
| Ordinary standalone Monterey PID 1 | [CP627](../../research/2026-11/checkpoint-627.md) | Broadwell TCG UP console completion without debugger on both development hosts |
| Retained executable reproduction | [CP700](../../research/2026-11/updates-643-755/checkpoint-681-700.md) | Matching CP602 executable with 95 regenerated and 1,019 retained inputs |
| Native Ryzen Linux KVM components | [CP460](../../research/2026-11/hosted/native-amd-kvm.md) | Scoped component replay, not full hosted XNU |
| Public userspace tests | [CP633](../../research/2026-11/checkpoint-633.md), [CP634](../../research/2026-11/checkpoint-634.md), [CP635](../../research/2026-11/checkpoint-635.md) | Structural validator and synthetic replay verifier results |
| Source-only tools archives | [CP742-755](../../research/2026-11/updates-643-755/checkpoint-742-755.md) | Scoped source archives and identical shared-input object; release HOLD |
| Platform reuse inventory | [CP641](../../research/2026-11/checkpoint-641.md) | 113 retained GPU/kext file identities; no graphics execution or license clearance |

These are linked reports, not downloadable kernel artifacts. Consult the [current state](../../PROJECT-STATE.json) and [qualification matrix](../qualification-matrix.md) for the latest evidence and limits.

## Screenshots and recordings

- [R94 two-window Darwin desktop](screenshots/dp361-darwin-desktop-file-read.png), lossless guest capture, and [maintainer screenshot](screenshots/dp361-darwin-desktop-owner.png), cropped and palette-normalized. [Full report](../../research/2026-12/dp361-interim/reports/2026-12-12-darwin-terminal-and-two-window-desktop.md). Standalone GRUB/XNU, Intel and AMD TCG, not Fusion or Hosted.
- [DP216 console capture](screenshots/dp216-grub-pid1.png) and [chronological report](../../research/2026-12/updates-1196-1215/README.md).
- [DP196 console capture](screenshots/dp196-grub-pid1.png) and [chronological report](../../research/2026-12/updates-1176-1195/README.md).
- [DP165 console capture](screenshots/dp165-grub-pid1.png) and [chronological report](../../research/2026-12/updates-1156-1175/README.md).
- [DP154 console capture](screenshots/dp154-grub-pid1.png) and [chronological report](../../research/2026-12/updates-1136-1155/README.md).

The following captures are from ordinary Intel-model GNU GRUB research runs, not physical hardware or a released product. Add genuine captures under a version/checkpoint directory when available, with meaningful alt text and a caption stating the exact artifact, test environment, observation, limitations and related report. Publish reviewed captures of redistributable material. Exclude proprietary Apple software, deployment secrets and identifying private data. Large recordings belong in a reviewed release or evidence archive. See the [distribution plan](../maintainers/distribution-plan.md).

[All dated reports](../../research/README.md) · [Public distribution policy](../../LICENSES/README.md)

- [R105-R110 Fusion startup](../../research/2026-12/dp361-interim/reports/2026-12-13-fusion-late-monterey-startup.md): reviewed receipt and serial digests, six private owner-run observations; no new executable or raw private log distribution.

- [December 14 Fusion root and init loader](../../research/2026-12/dp361-interim/reports/2026-12-14-fusion-darwin-root-and-init-loader.md): two finalized owner KVM receipts; SEAL, HFS root and init-loader attempt; PMAP EACCES remains open.

- [R112 first functional Fusion Darwin terminal](../../research/2026-12/dp361-interim/reports/2026-12-14-fusion-first-darwin-terminal-r112.md): verified private Intel KVM receipt, owned PID 1, Mach IPC, PTY, shell commands and session exit 0; outer timeout 124; controlled drain and physical/Hosted runtime unqualified.

- [R112 optimized terminal](../../research/2026-12/dp361-interim/reports/2026-12-14-fusion-optimized-terminal-r112.md): exact command response, retained rejected probe, independent byte-stream replay, actual positive RTC/IOBSD evidence and separate unqualified teardown.
