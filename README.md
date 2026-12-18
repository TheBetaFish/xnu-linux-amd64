# XNU LINUX AMD64

<p align="center">
  <img src="docs/assets/Linux-XNU-AMD64.png" alt="XNU LINUX AMD64 mascot" width="128">
</p>

**Trying to get a macOS desktop running on Linux without emulation or virtual machines.**

## What is this?

An experimental Linux setup that loads Apple's open-source XNU kernel directly alongside Linux on standard Intel and AMD PCs. Linux handles the physical hardware and drivers, while XNU provides the Mach/BSD layer for Darwin programs—with **MTVK** bridging Metal graphics calls to Vulkan so GUI apps can render natively.

* **Linux host:** Manages CPUs, RAM, storage, networking, and physical GPU drivers.
* **Foreign Kernel Interface (`fki.ko`):** Connects Linux hardware resources to the hosted kernel.
* **XNU kernel (`xnu.ko`):** Runs Darwin processes natively on the same machine without a hypervisor.
* **MTVK (Metal-to-Vulkan):** Translates Apple Metal shaders and API calls into Vulkan for Linux GPUs.

## Quick Start & Build Checks

Make sure you have Git, Python 3.11+, Bash, GCC, binutils, Perl, Make, OpenSSL, and zlib headers installed.

```sh
git clone https://github.com/TheBetaFish/xnu-linux-amd64
cd TheBetaFish/xnu-linux-amd64/targets/monterey/astra
python3 -IB check-clone.py
python3 -IB restore.py --out "\$HOME/astra-src"
python3 -IB build.py --tree "\$HOME/astra-src" --check
```

*(Note: This project is still early-stage research—it boots a Darwin shell and early `launchd`, not a finished macOS desktop yet.)*

## Legal & Apple Software Policy

* **No Apple binaries included:** This repository does not distribute macOS images, `BaseSystem.dmg`, `dyld`, kexts, or proprietary Apple frameworks.
* **Bring your own files:** Any proprietary macOS components used for local testing must come from your own licensed copy of macOS under Apple's license terms.
* **Open-source licensing:** Linux/FKI components are licensed under **GPL-2.0**, and XNU-derived components remain under **APSL-2.0**.

## Credits

* Derived from [AFK-surf/xnulinux](https://github.com) (Heyang Zhou and contributors) and [mikorist/xnulinux-x86_64](https://github.com).
* Built on Apple Open Source XNU, LLVM, Mesa, and Vulkan.
* Mascot modified from Tux, originally created by [Larry Ewing](https://tamu.edu) (`lewing@isc.tamu.edu`) using The GIMP.
