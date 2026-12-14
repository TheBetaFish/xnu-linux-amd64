# Frequently asked questions

## What is the latest documented result?

The shared Monterey kernel and its matched Linux modules passed offline build and component checks. The public firmware recipe produced identical bytes with an external Recovery input absent, present or changed. The proposed early memory layout passed an independent reader. The current CPU mappings still extend outside the memory loan. See [Current Status](../README.md#current-status) for the selected candidate and [the dated report](../research/2026-12/dp361-interim/reports/2026-12-11-shared-monterey-component-verification.md) for the actual measurements.

## Is XNU Linux?

XNU is the kernel that implements Mach and BSD for Darwin. Linux owns the PC hardware and physical drivers in the Fusion and Hosted designs. FKI is the Foreign Kernel Interface between them. Fusion would start the stock Liquorix kernel with GRUB. Hosted would run the shared XNU kernel alongside an existing Linux installation. [Architecture](architecture.md)

## Is this a Hackintosh?

The project adapts XNU to the PC. Linux already knows how to drive the hardware. The job here is to connect it to a real Darwin execution environment while preserving ownership, memory permissions and normal entry and return on each CPU.

## Why PC rather than Intel?

Both Intel and AMD PCs are targets. The five physical machines booted the Linux foundation. The first target for a physical Fusion run is the Core i5-7500T. CPU detection, a working Linux driver, an emulated XNU boot and a first physical Fusion instruction each need their own evidence. [Hardware compatibility](hardware-compatibility.md)

## Can I download an installer or an EFI folder?

There is no qualified Fusion installer or Hosted release. The [public tests](../tests/README.md) run from source on an ordinary Linux system. [Getting started](getting-started.md) describes the current public entry points.

## Does it need QEMU?

The standalone track uses QEMU for controlled kernel experiments. A QEMU guest can demonstrate a Mach trap, a mounted filesystem or a first process with a specified kernel and CPU model. The physical Fusion target boots Linux on the PC. [Standalone evidence](../research/2026-12/dp361-interim/README.md)

## What does PID 1 actually mean here?

In the standalone console captures, PID 1 was a project-owned test program installed at `/sbin/launchd`. The December 11 component build produced `wait4path`, a helper from an open launchd release. It was extracted from an HFS+ disk with the expected permissions and identical bytes. R112 now runs the project-owned PID 1 and interactive Darwin terminal through Fusion in a private Intel KVM guest. Original Apple launchd remains unqualified. [R112 report](../research/2026-12/dp361-interim/reports/2026-12-14-fusion-first-darwin-terminal-r112.md). [Standalone captures](../research/2026-12/dp361-interim/README.md) · [Open component test](../research/2026-12/dp361-interim/reports/2026-12-11-shared-monterey-component-verification.md)

## Can I run macOS applications today?

No macOS application runtime has been qualified. An open Darwin root still needs matching runtime libraries, a working dynamic loader and service startup. Optional Apple software must be obtained independently by the user under the applicable terms. The project supplies no Apple license. [User-Supplied Apple Software](../LICENSES/README.md#user-supplied-apple-software)

## Can you distribute macOS or its frameworks?

XNULINUX excludes proprietary Apple software from its repositories, release media, packages, CI artifacts and website. The same rule covers material nested in another archive. Open XNU source and independently licensed open Darwin code have their own terms. [What We Never Distribute](../LICENSES/README.md#what-we-never-distribute)

## Why Monterey?

Monterey gives both paths a pinned x86_64 implementation to measure. Tahoe has a separate preparation track. Golden Gate is a research target. A newer source tag does not establish ABI compatibility. [Version targets](version-targets.md)

## Do I need a particular GPU?

The [hardware table](hardware-compatibility.md) records what the Linux drivers saw. A working Darwin display, acceleration and audio stack still need testing on each target. The [device plan](post-kernel-platform.md) describes the proposed interfaces.

## Can I learn kernel engineering with AI here?

Start with the [AI Kernel Engineering Handbook](../WORKING_FOLDER/README.md). Its first exercise uses public state and results. Later recipes show how to run a test, preserve the failing case and hand the result to another person for review.
