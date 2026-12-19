<p align="center">
  <img src="docs/assets/Linux-XNU-AMD64.png" alt="XNU Linux AMD64 mascot: Tux in Charles Darwin's hat" width="128">
  <br>
  <sub><i>Mascot: Tux in Charles Darwin's hat, since macOS is built on Darwin.</i></sub>
</p>
<h1 align="center">XNU LINUX AMD64</h1>

<p align="center"><b>Cuz Hackintosh is dead.</b></p>

<p align="center">
  <img alt="status: experimental development" src="https://img.shields.io/badge/status-experimental%20development-orange">
  <img alt="arch: x86_64" src="https://img.shields.io/badge/arch-x86__64-blue">
  <img alt="licenses: GPL-2.0 / APSL-2.0" src="https://img.shields.io/badge/license-GPL--2.0%20%2F%20APSL--2.0-lightgrey">
</p>

An experimental project to run the open-source **XNU** kernel alongside Linux on x86-64 PCs. Linux remains the hardware-owning kernel; the Foreign Kernel Interface (FKI) is intended to provide services to XNU. The project has two planned operating modes:

- **XNU Fusion:** a dedicated Linux environment boots XNU through GRUB.
- **XNULINUX Hosted:** XNU is hosted from an existing Linux installation.

Neither mode is a supported general-purpose macOS replacement. Public release, complete hosted operation, physical Fusion operation, and a graphical macOS desktop are not qualified.

This x86-64 work builds on [AFK-surf/xnulinux](https://github.com/AFK-surf/xnulinux) and prior x86-64 research in [mikorist/xnulinux-x86_64](https://github.com/mikorist/xnulinux-x86_64).

## Architecture

```
 Darwin processes (launchd, shell, ...)
                 |
             XNU (APSL-2.0)
                 |
       Foreign Kernel Interface
             FKI (GPL-2.0)
                 |
       Linux kernel and drivers
                 |
             x86-64 PC
```

| Component | Intended responsibility |
|---|---|
| **Linux host** | Owns physical hardware and its drivers. |
| **`fki.ko`** | Provides the Linux-side services used by the hosted XNU candidate. |
| **`xnu.ko`** | Contains the XNU-side kernel integration. |
| **Metal-to-Vulkan (MTVK)** | A separate graphics-translation research direction; not a qualified or complete project component. |

The active x86-64 FKI implementation is under `targets/monterey/astra/loader/fki-ko/x86_64/`. The repository-root `fki-ko/` tree is an ARM64 upstream reference, not the active x86-64 backend.

## Current status

The status below distinguishes narrow observed results from unfinished product milestones. These are development results, not release qualification.

| Area | Evidence / status |
|---|---|
| Original Monterey launchd | Observed running with SIP engaged in a private Intel KVM run using verified, owner-provided 21G83 BaseSystem media. The run did not complete graphical Recovery; the latest recorded diagnostic stopped at an FKI user-return error. |
| XNU Fusion terminal | Scoped development result: an optimized R112 private GRUB/KVM run reached a Darwin command and returned prompt 12.787253294 seconds after GRUB selection. This is not a physical-PC result. |
| Standalone Darwin terminal | Scoped TCG tests observed HFS+, project-owned PID 1, Mach IPC, PTY, child processes, and file I/O on Intel and AMD TCG configurations. This is not proof of native AMD boot or Fusion-on-hardware. |
| Standalone development desktop | A two-window software-rendered development desktop was observed with serial-rendered pixels and scripted X11 input. It is not Apple WindowServer, macOS Finder, or a Fusion/Hosted desktop. |
| Linux hardware foundation | Linux itself booted on five recorded physical PCs and exercised their Linux drivers. XNU/Darwin userspace and a Fusion desktop were not run on those physical systems. |
| XNULINUX Hosted runtime | HOLD. A module pair/link result is not Hosted runtime qualification. |
| Physical Fusion, controlled stop, grant return | HOLD. |
| Clean-source build and source-license clearance | HOLD. |
| Graphical Monterey Recovery, installation, Metal acceleration | Not qualified. |
| Public release | Not available. |

The current Monterey XNU kernel baseline is **8020.140.41**, from source commit `27b03b360a988dfd3dfdf34262bb0042026747cc`. The latest recorded Fusion terminal timing is measured from GRUB selection inside one private KVM run, not from physical power-on. See the dated evidence reports under `research/2026-12/dp361-interim/reports/` and the machine-readable `PROJECT-STATE.json` for the detailed scope and remaining holds.

**AMD64 means the x86-64 instruction-set architecture; it does not mean that AMD processors are qualified.** Native AMD clock/admission and complete AMD boot remain HOLD.

## Source checks

The Astra scripts perform different, limited checks. They do not collectively prove a clean kernel build or a bootable release.

From a clean checkout:

```sh
git clone https://github.com/TheBetaFish/xnu-linux-amd64
cd xnu-linux-amd64/targets/monterey/astra

# Offline acceptance checks for tracked inputs and host-side fixtures.
python3 -IB check-clone.py

# Reconstruct the pinned source trees and run the recorded inventory/link checks.
python3 -IB restore.py --out "$HOME/astra-src"

# Optional host-only component tests during reconstruction.
python3 -IB restore.py --out "$HOME/astra-src-tests" --test
```

- `check-clone.py` checks pinned inputs and repository fixtures, reconstructs source in a temporary directory, and runs host-side validation scripts. It does **not** boot a guest.
- `restore.py` reconstructs the pinned XNU/HFS source trees from the repository's recorded inputs, verifies source hashes, and invokes the recipe, display, and link checks. It is not a clean full-kernel build.
- `build.py --tree "$HOME/astra-src" --check` validates the recorded translation-unit recipe and dependency inventory against the reconstructed tree. It does not compile, link, bind, create boot media, or verify guest execution.

The exact host dependencies vary by check; the scripts invoke standard tools including Python 3, Git, Bash, `sha256sum`, `patch`, and the source/build utilities used by the selected validation path. Read each script before running it. Use a disposable VM for experimental kernel work. Loading an experimental kernel module can crash or hang the host.

## CI

The current GitHub Actions workflow, **License inventory (review required)**, runs the offline Astra source-acceptance checks and a tracked-file license-marker inventory. The source checks validate pinned inputs and host-side fixtures; they do not build or boot the kernel. The license inventory is triage only: it is not an SBOM, legal review, or license clearance.

[View the workflow](.github/workflows/license-inventory.yml).

## Licensing and Apple software

- **No Apple proprietary binaries are distributed.** This repository does not provide macOS images, `BaseSystem.dmg`, `dyld`, proprietary kexts, or Apple frameworks.
- Any local test media must be lawfully obtained and supplied by the operator. This project does not provide instructions or downloads for proprietary Apple software. Review applicable Apple terms and local law before testing.
- Linux/FKI-derived components are subject to **GPL-2.0**; XNU-derived components remain under **APSL-2.0**. Keep those license boundaries intact. Do not assume that combining or loading the components changes their respective licenses.
- Apple, macOS, Metal, and XNU are trademarks of Apple Inc. This project is not affiliated with or endorsed by Apple.

## Credits

- [AFK-surf/xnulinux](https://github.com/AFK-surf/xnulinux): original Linux-hosted XNU design and upstream work.
- [mikorist/xnulinux-x86_64](https://github.com/mikorist/xnulinux-x86_64): prior x86-64 research.
- Apple's open-source [XNU](https://github.com/apple-oss-distributions/xnu), [LLVM](https://llvm.org), [Mesa](https://mesa3d.org), and [Vulkan](https://www.vulkan.org).
- Mascot modified from Tux, originally created by Larry Ewing using The GIMP.
