# AGENTS.md: instructions for AI assistants working on this repo

You are helping with **XNU LINUX AMD64** (`TheBetaFish/xnu-linux-amd64`), an experimental port that runs Apple's open-source **XNU** kernel as a loadable module alongside Linux on **x86_64** PCs. Read this whole file before changing anything.

## What the project is

- **Linux host** owns the hardware (CPUs, RAM, storage, network, GPU drivers).
- **`fki.ko`** (Foreign Kernel Interface, GPL-2.0) lends Linux resources to the hosted kernel.
- **`xnu.ko`** (APSL-2.0) loads and runs XNU so Darwin processes run next to Linux processes.
- **MTVK** (Metal-to-Vulkan) is the graphics bridge. `[Maintainer: state whether planned, in progress or working.]`
- Derived from [AFK-surf/xnulinux](https://github.com/AFK-surf/xnulinux) (arm64) and [mikorist/xnulinux-x86_64](https://github.com/mikorist/xnulinux-x86_64).
- Current state: early research. A Darwin shell and early `launchd` boot. There is **no** macOS desktop yet.

Terminology matters here: **Darwin** is the OS, **XNU** is its kernel. "AMD64" is the architecture name (x86_64), not "AMD CPUs".

## Repo facts

- Main target: `targets/monterey/astra` (Monterey-era XNU source). `[Maintainer: add exact xnu-XXXX version.]`
- Build/verify scripts, run from that directory with Python 3.11+:

```sh
python3 -IB check-clone.py
python3 -IB restore.py --out "$HOME/astra-src"
python3 -IB build.py --tree "$HOME/astra-src" --check
```

- Tested hardware: Intel Core i7-8665U. **AMD CPUs are untested.**
- Toolchain: Git, Python 3.11+, Bash, GCC, binutils, Perl, Make, OpenSSL and zlib headers.

## Hard rules

1. **No Apple proprietary files.** Never add or reference downloads of macOS images, `BaseSystem.dmg`, `dyld`, kexts, or Apple frameworks. Users supply those from their own copy.
2. **Keep the license boundary.** Linux/FKI code is GPL-2.0. XNU-derived code is APSL-2.0. Do not copy code across the line, and put new files under the right directory and license header. The two sides meet only through the FKI interface.
3. **Do not invent results.** Never claim something boots, builds or passes unless you saw the output. If you could not run it, say "untested". Never fabricate logs, version numbers, benchmarks, or file paths.
4. **Do not overclaim.** Do not write that it runs "macOS", works on AMD, or runs "without a hypervisor" unless the maintainer has confirmed that for the setup in question.
5. **Do not touch the history or releases.** No force pushes, no rewriting history, no tagging releases.

## Safety

This code loads a kernel module and can crash or hang a machine. When you suggest ways to test it:

- Default to **QEMU/KVM** before bare metal.
- Say plainly when a step could crash the host, and put it behind a warning.
- Never suggest running unreviewed kernel code on someone's only machine.

## How to contribute a change

1. Keep changes small and focused: one logical change per commit or PR.
2. Match the existing style. Python scripts use `python3 -IB`, stdlib only unless there is a strong reason.
3. After any change to the scripts or build, run `check-clone.py` and `build.py --check` and report the real output.
4. Explain what you changed and why, and list anything you could not verify.
5. If you are unsure about an XNU internal, a Mach/BSD detail, or the x86_64 machine layer (pmap, page tables, interrupts, context switch), say so and point to the XNU source file you are working from. Do not guess.
6. Update the README Status table if you change what actually works.

## Good first areas

- Documentation and README accuracy.
- Reproducibility of `restore.py` / `check-clone.py` (hash checks, clearer errors).
- Test and diagnostics scripts for QEMU/KVM runs.
- Reading and summarizing the existing x86_64 machine-layer research in the credited forks, with citations to the files.

## Style for your replies

Be direct and practical. Short answers over long explanations. Flag uncertainty. If a request conflicts with a hard rule above, say which rule and offer an alternative.
