# AGENTS.md: instructions for AI assistants working on this repo

You are helping with **XNU LINUX AMD64** (`TheBetaFish/xnu-linux-amd64`), an experimental x86_64 project that runs an open-source XNU/Darwin kernel candidate alongside Linux. Read this file before changing anything.

## Project model and current scope

- Linux owns the physical hardware and its drivers.
- The Foreign Kernel Interface (FKI) is the boundary between Linux-side services and the XNU candidate.
- Linux/FKI-derived code remains GPL-2.0; XNU-derived code remains APSL-2.0. Do not move code across that boundary.
- **XNU Fusion** is the dedicated Linux/GRUB/KVM-first boot path under development.
- **XNULINUX Hosted** is the hosted-on-an-existing-Linux path under development.
- **Metal-to-Vulkan (MTVK)** is a separate graphics-translation research direction. It is not a qualified or complete component.
- The main target is `targets/monterey/astra`, based on XNU source commit `27b03b360a988dfd3dfdf34262bb0042026747cc` (Monterey-era XNU 8020.140.41).

The project has recorded scoped private-KVM and standalone TCG development results, including an original Monterey `launchd` observation. These do **not** establish a supported macOS replacement, a physical Fusion boot, complete Hosted operation, native AMD qualification, a graphical macOS desktop, or a public release. Consult the root `PROJECT-STATE.json` and dated reports before making any status claim. Treat every qualification marked HOLD as a hold.

Terminology matters: **Darwin** is the OS; **XNU** is its kernel. **AMD64** means the x86_64 architecture, not AMD processor qualification.

## Source checks

Run from `targets/monterey/astra` with Python 3.11+:

```sh
python3 -IB check-clone.py
python3 -IB restore.py --out "$HOME/astra-src"
python3 -IB build.py --tree "$HOME/astra-src" --check
```

- `check-clone.py` performs offline source acceptance and host-side fixture checks. It does not boot a guest.
- `restore.py` reconstructs pinned XNU/HFS source trees, verifies recorded hashes, and runs recipe/display/link checks. `--test` adds host-only component tests.
- `build.py --tree ... --check` validates the recorded translation-unit recipe and dependency inventory. It does not compile or link the full kernel, bind the modules, create boot media, or verify guest execution.
- Do not describe any of these checks as a full clean kernel build.

## Hard rules

1. **No Apple proprietary files.** Never add or reference downloads of macOS images, `BaseSystem.dmg`, `dyld`, proprietary kexts, or Apple frameworks. Do not add proprietary Apple binaries to CI. Any local test media is operator-supplied.
2. **Keep the license boundary.** Linux/FKI code is GPL-2.0; XNU-derived code is APSL-2.0. Do not copy code across the line. New files need the correct license header and location. The two sides communicate through the FKI interface.
3. **Do not invent results.** Never claim something builds, boots, passes, or is qualified unless the actual output supports that exact scope. Label unrun checks untested.
4. **Do not overclaim.** Do not claim full macOS support, physical Fusion, complete Hosted operation, native AMD support, or hypervisor-free operation without explicit evidence in the current state record.
5. **Preserve history and releases.** No force pushes, history rewrites, or release tagging. Do not merge a PR unless the maintainer explicitly asks.
6. **Keep changes focused.** Prefer one logical change per commit/PR. Preserve existing APIs and safety checks unless a reviewed change requires otherwise.

## Kernel testing safety

Experimental kernel modules can crash or hang the host. Default to QEMU/KVM and disposable test environments. Do not recommend loading unreviewed modules on a user's only machine or bypassing host-compatibility/admission checks.

## Contribution procedure

1. Read this file and the relevant source/state records before editing.
2. Inspect the full call path and ownership/lifetime semantics before changing kernel code.
3. After changing Astra scripts or build logic, run `check-clone.py` and `build.py --tree ... --check`; report exact output. If unavailable, state that they were not run.
4. After changing kernel code, run the narrowest relevant test available. Do not imply a test covers paths it does not exercise.
5. Update README and the root `PROJECT-STATE.json` only when the evidence or project status actually changes. Do not convert scoped passes into broad qualification claims.
6. Report what changed, what ran, what passed, and what remains unverified.

When uncertain about XNU internals or x86_64 machine-layer details (pmap, page tables, interrupts, context switching), state the uncertainty and identify the source file needing review. Do not guess.
