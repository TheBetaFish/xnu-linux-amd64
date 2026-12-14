# XNULINUX Fusion: the first working Darwin terminal

**December 14, 2026 | R112**

GNU GRUB starts Linux. Linux and FKI bring up Monterey XNU. Darwin mounts its HFS+ root, runs a project-owned PID 1, completes a Mach IPC round trip and starts a real pseudoterminal. A child process executes the Darwin shell. We can type commands, enumerate directories, read a file from the root filesystem and return to the prompt. The shell session ends with status 0.

This is our first successful interactive Darwin terminal on the Fusion path. It is a private Intel QEMU/KVM development result, not a physical-PC qualification, an Apple launchd boot, a Fusion desktop or an installable macOS release.

Three precise corrections separated the previous init-loader attempt from the terminal: preventing implicit execution permissions on temporary data pages, preserving Monterey shared-region nesting metadata while importing a private Linux page-table copy, and normalizing the architectural fixed bit of RFLAGS at the user-return boundary. The existing ownership, memory-protection and entry/return checks remain in place.

The shell banner appeared at 69.285 seconds from Linux start. Two known service-readiness waits account for roughly sixty seconds of that interval. The arithmetic remainder is 9.231 seconds, but an optimized boot has not yet been measured. Our next task is to address those waits at their source, separate development diagnostics from normal operation and profile the remaining costs. The goal is a usable terminal in 8 to 15 seconds on suitable physical PC hardware.

The actual shell exit succeeded; the outer QEMU session ended by timeout. Controlled withdrawal and drain, physical Intel/AMD and Hosted execution, and the Fusion graphical desktop remain to be qualified.

**Adapt XNU to the PC, not the PC to the Mac.**

## Suggested current status

- **Fusion development:** R112 private Intel KVM, real Darwin PID 1, Mach IPC, PTY, interactive shell and HFS+ file access.
- **Standalone development:** separate Intel/AMD TCG terminal and two-window control.
- **Next:** preserve and optimize the working baseline; qualify physical execution, resource lifetime and Hosted independently.
- **Release:** not available. Original Apple userspace, Recovery and full macOS are not qualified.
