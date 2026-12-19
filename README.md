<p align="center">
  <img src="docs/assets/Linux-XNU-AMD64.png" alt="XNU LINUX AMD64 mascot: Tux in Charles Darwin's hat" width="128">
  <br>
  <sub><i>Mascot: Tux in Charles Darwin's hat, a nod to the Darwin kernel at XNU's core.</i></sub>
</p>
<h1 align="center">XNU LINUX AMD64</h1>

<p align="center"><b>Cuz Hackintosh is dead.</b></p>

*** Mascot: Tux in Charles Darwin's hat, a nod to the Darwin kernel at XNU's core.***

<p align="center">
  <img alt="status: early research" src="https://img.shields.io/badge/status-early%20research-orange">
  <img alt="arch: x86_64" src="https://img.shields.io/badge/arch-x86__64-blue">
  <img alt="licenses: GPL-2.0 / APSL-2.0" src="https://img.shields.io/badge/license-GPL--2.0%20%2F%20APSL--2.0-lightgrey">
</p>

An experimental port of Apple's open-source **XNU** kernel to run *alongside* Linux on x86_64 PCs, as a loadable kernel module. Linux keeps the hardware. XNU provides the Mach/BSD layer that Darwin programs expect.

This is an x86_64 port of [AFK-surf/xnulinux](https://github.com/AFK-surf/xnulinux), which targets arm64 only, and it builds on the groundwork in [mikorist/xnulinux-x86_64](https://github.com/mikorist/xnulinux-x86_64).

> **Early-stage research.** This is not a macOS replacement, and there is no desktop yet. See [Status](#status) for what actually works today.

## How it works

```
 Darwin processes (launchd, shell, ...)        Linux processes (systemd, sshd, ...)
 ───────────────────────────────────────       ────────────────────────────────────
          XNU  (xnu.ko, APSL-2.0)
              │  host calls
          FKI  (fki.ko, GPL-2.0)  ◄── memory, timers, files, network, GPU
              │
                      Linux kernel (unmodified)
              │
                        x86_64 hardware
```

| Component | Role |
|---|---|
| **Linux host** | Owns the CPUs, RAM, storage, networking and GPU drivers. |
| **`fki.ko`** (Foreign Kernel Interface) | GPL-2.0 module that lends Linux resources to the hosted kernel. |
| **`xnu.ko`** | Loads and runs XNU, so Darwin processes run on the same CPUs as Linux processes. |
| **MTVK** (Metal-to-Vulkan) | Planned/in-progress translation of Metal API calls and shaders to Vulkan, so GUI apps can render on Linux GPUs. |

## Status

| Milestone | State |
|---|---|
| Reproducible source restore and build check | ✅ Working |
| XNU boots to a Darwin shell | ✅ Working in `[bare metal / QEMU-KVM: fill in]` |
| Early `launchd` | ✅ Boots `[Apple's launchd from your own macOS copy / a stand-in: fill in]` |
| MTVK (Metal → Vulkan) | `[fill in: planned / in progress / working]` |
| Graphical macOS desktop | ❌ Not yet |

**Tested on:** Intel Core i7-8665U (Whiskey Lake), `[distro + kernel version]`.
**AMD CPUs:** untested. The name refers to the AMD64 architecture, not AMD processors.
**XNU baseline:** Monterey-era source (`targets/monterey/`), `[exact xnu-XXXX version]`.

## Quick start

Requirements: Git, Python 3.11+, Bash, GCC, binutils, Perl, Make, and OpenSSL and zlib headers.

```sh
git clone https://github.com/TheBetaFish/xnu-linux-amd64
cd xnu-linux-amd64/targets/monterey/astra

python3 -IB check-clone.py                       # verify the clone
python3 -IB restore.py --out "$HOME/astra-src"   # restore the source tree
python3 -IB build.py --tree "$HOME/astra-src" --check   # build check
```

`[One line on what "astra" is and what check-clone.py / restore.py actually verify or fetch.]`

> Test in a VM first. Loading an experimental kernel module can crash or hang your machine.

## Legal and Apple software

- **No Apple binaries included.** This repo does not distribute macOS images, `BaseSystem.dmg`, `dyld`, kexts, or proprietary Apple frameworks.
- **Bring your own files.** Any proprietary macOS components needed for local testing must come from your own copy of macOS. Apple's license restricts running macOS to Apple-branded hardware, so using it on a PC is at your own risk and responsibility. This is a research project.
- **Open-source licensing.** Linux/FKI components are **GPL-2.0**. XNU-derived components remain under **APSL-2.0**. Because `xnu.ko` is not GPL, loading it taints the Linux kernel, the same as ZFS does.
- macOS, Metal and XNU are trademarks of Apple Inc. This project is not affiliated with or endorsed by Apple.

## Credits

- [AFK-surf/xnulinux](https://github.com/AFK-surf/xnulinux) by Heyang Zhou and contributors: the original design (XNU as a module inside Linux).
- [mikorist/xnulinux-x86_64](https://github.com/mikorist/xnulinux-x86_64): prior x86_64 research.
- Apple's open-source [XNU](https://github.com/apple-oss-distributions/xnu), [LLVM](https://llvm.org), [Mesa](https://mesa3d.org) and [Vulkan](https://www.vulkan.org).
- Mascot modified from Tux, originally created by [Larry Ewing](https://isc.tamu.edu/~lewing/linux/) (lewing@isc.tamu.edu) using The GIMP.
