# R112: XNULINUX Fusion reaches its first functional Darwin terminal

December 14, 2026

**XNU for the PC.** Adapt XNU to the PC, not the PC to the Mac.

For the first time in our Fusion development path, GNU GRUB boots Linux, Linux and FKI bring up Monterey XNU, XNU mounts its Darwin HFS+ root, and an actual Darwin process running as PID 1 starts a Mach IPC session and a pseudoterminal. The resulting shell accepts commands, starts child processes, reads files and returns to its prompt. The shell session exits with status zero.

This is the result we have been working toward: a functioning Darwin terminal through the shared Linux/XNU execution architecture, not merely a kernel that prints its version or reaches an init loader.

The observation is scoped to a private Intel-hosted QEMU/KVM guest. The project-owned, signed development PID 1 is installed under the name `/sbin/launchd`; it is not Apple's launchd. A Fusion graphical desktop, native physical Intel/AMD operation, the independent Hosted deployment path, original macOS userspace and production DIRECT remain unqualified. No installable release is being distributed.

## What was actually observed

The owner booted an image containing Linux 7.3.5-lqx2-p01-dev, the shared Monterey XNU 8020.140.41 kernel, the FKI provider and the project-owned HFS+ root. QEMU used hardware acceleration, a host CPU model, two Linux virtual CPUs and 1,216 MiB of memory. The XNU execution path uses a single owned BSP and a 256 MiB loan.

| Boundary | Result |
| --- | --- |
| Linux and FKI initialization | Observed |
| XNU startup, page-table publication and SEAL | Observed |
| HFS+ root on md0 | Mounted |
| Development PID 1 | Actual user-mode execution |
| Mach IPC | Bidirectional round trip completed |
| PTY | Master and slave opened, canonical terminal configured |
| Shell | Child created and `/bin/dsh` executed |
| `id` | UID 0, separate PID, foreground process group, canonical terminal |
| `pwd` | Root directory `/` |
| `ls /bin` | Actual directory listing |
| `cat /motd` | Actual text read from HFS+ root |
| Shell prompt | Returned after commands |
| Shell session exit | Status 0 |

The PID 1 marker is conditional on the actual process identity and successful Mach message exchange. The PTY marker follows the real grant, unlock, name, slave open and terminal-setting checks. The shell child creates its session, acquires a controlling terminal, duplicates its descriptors and executes the separate shell binary. The command results therefore establish more than a static test message.

Console input echo and Linux logging are interleaved. A separately typed echo command was observed, but its unique response was not cleanly isolated from the echoed input. We do not count it as an exact automated nonce test. The outer QEMU watchdog subsequently terminated the guest (wrapper exit 124); this is distinct from the successful Darwin shell session exit. Controlled FKI resource withdrawal and drain remain separate acceptance work.

## How we got here

The first standalone Monterey research runs in November exposed three ordinary IOKit service waits, each with a thirty-second timeout. On November 30 an instrumented standalone run spent 60.021 seconds inside `IOKitInitializeTime()` and 30.023 seconds inside `IOFindBSDRoot()`. These old measurements explain why even a working kernel could appear to hang for roughly ninety seconds. They do not qualify the present Fusion execution path.

The December 5 DP361 baseline established a project-owned Darwin PID 1 with independent Intel Broadwell-v2 and AMD EPYC-Milan-v1 TCG observations. The December 12 standalone development terminal and two-window demonstration established a separate userspace control. Neither was an FKI-mediated Fusion desktop.

The subsequent shared implementation brought together the Linux-owned execution interval, clock services, interrupt handling, bounded memory loan, page-table import, generation and sequence accounting, and the Monterey bootstrap. Root mount and init-loader attempts followed. Each new failure was retained rather than hidden behind an unconditional success or a disabled protection.

### Commpage and memory permissions

The historical R111 observation associated a rejected publication with an implicitly writable and executable commpage data mapping. The correction separated live kernel data and user read-only data from executable text. Text is prepared before writable permissions are dropped and the executable user view is published. This preserves the distinction between mutable data and code.

### Timer and the first task address space

The next linked kernel corrected the timer identity and binding problem. A private owner boot reached SEAL and mounted the HFS+ root before a MAPS rejection. The following reviewed CPL3 boundary work established paired task views and the ordinary applicable Linux entry/return mitigations. A further boot reached the first init program loader, where PMAP publication returned EACCES.

The source and linked binary pointed to a temporary task VM map classified by its low maximum address. Monterey's historical data-execution default could turn an ordinary writable scratch page into an executable page during the first copyout. The corrected default removed that implicit permission; it did not disable FKI's W^X enforcement. The exact linked image was verified and its loader binding regenerated.

### Shared-region nested page tables

The next owner boot advanced to MAPS EINVAL. Monterey uses a software marker in bit 53 of a present non-leaf PDPTE when nesting a complete aligned shared-region subtree. The Linux importer treated it as an unknown hardware entry bit.

The correction is deliberately narrow. It removes this software metadata only from the appropriate unpublished Linux-owned copy. The original XNU page tables retain the marker, because Monterey's unnest logic consumes it. Ownership, address bounds, effective access, table roles and atomic task-pair publication remain checked. Synthetic tests reproduced the old rejection and covered the corrected import and invalid inputs; they are not a proof of every live tree or lifetime case.

### The last bit before userspace

Once MAPS succeeded, the next boot reached the user-return request and stopped with EPERM. The actual development executable's LC_UNIXTHREAD contains a zero initial RFLAGS value. Monterey initializes its software saved state with the interrupt-enable bit, giving 0x200. The x86 hardware forces the architectural fixed bit 1 when loading RFLAGS, but our Linux-side validator expected that bit already to be present in the software image.

The fix normalized that one fixed bit in the local return frame, yielding 0x202. It retained the raw word used for the native SYSRET R11 result and left the XNU saved state untouched. All other permission, selector, address and forbidden-flag checks remained intact. It did not force IF or accept arbitrary invalid flags. The actual next owner boot reached Darwin PID 1, Mach IPC, the PTY and the interactive shell.

The first rejected runtime page-table entry and prior saved-state frame were not captured directly. The explanations above are source-, linked-binary- and fixture-supported, with the progression established by subsequent owner boots. They should not be generalized to every CPU and configuration.

## Regression and build evidence

| Independent host fixture | Checks |
| --- | ---: |
| Earlier r2 PMAP diagnostics | 51/51 |
| Nested PDPTE import | 41/41 |
| URET architectural-frame handling | 43/43 |
| Prior URET rejection reproduction | 2/2 |

The final host test outputs independently reproduced the implementation agent's logs. The stage manifest had ten verified entries. Component tests use extracted functions with modeled dependencies; the actual owner boot supplies the runtime observation. The Linux image, module link, MODPOST, build identity and media readback were separately verified. The final boot manifest contains ten verified entries. The previous firmware and loader are unchanged across the last two Linux-only corrections.

| Final identity | SHA-256 |
| --- | --- |
| XNU Mach-O | `950dcd930ab2bdf3f0128639bfda8d7bc61b4a51e9d65a4e457024ae5942adb7` |
| Linux image | `c605196cae2b1c6f9c8e8c0d72b81370e16c0541d642ef73e23bffc7846eafba` |
| Linux overlay manifest | `ed77b37bdaa402adf2bc49adcf58fa0497c744d50b068db6b372b4a630712414` |
| Resident loader object | `a225b2eba557c084f9d91e237edeee57f65c03656c3f3ad050ee5fbf131b8725` |
| Linux module | `0388bb03cd340bc8d2ac7d2bf2e0984383bba8be5ae3304e88e91f57ccf86365` |
| Private test ISO | `6516816cd311ce97e70939990f3246462b47670ba564c2173a607bbe9cd2146a` |
| Boot evidence manifest | `d3b02c2482b4f561160672a732ba96047e1e2eb0e37684deb3970a96c9829192` |

These fingerprints identify retained private experimental artifacts; they are not downloads or distribution approval. The full internal construction recipe, parent receipts, candidate patches, generated inputs and dependency manifests are preserved. A fresh independent end-to-end source reconstruction remains open.

## Where the next minute of boot time went

The successful run reports the following Linux-relative times:

| Event | Seconds |
| --- | ---: |
| Beringia CPU start | 7.325851 |
| mcache | 37.377477 |
| Last network-interface readiness | 38.578016 |
| IOBSD timeout | 68.579925 |
| HFS+ root mount | 68.656226 |
| Init loader | 68.806543 |
| PID 1 Mach IPC round trip | 68.998770 |
| PTY | 69.017976 |
| Shell banner | 69.284564 |
| Shell session exit | 180.611381 |

The two known intervals account for 60.053535 seconds. Subtracting them from the shell-banner timestamp leaves 9.231029 seconds. That is arithmetic, not a measured optimized boot, and it does not include firmware, human GRUB selection or the response to a first command.

The next engineering package addresses the underlying readiness contracts. The first remaining wait has a strong static explanation: the owned platform publishes its actual RTC service but the current loader does not supply a real NVRAM backend. The second is the IOBSD matching-completion path; a successfully completed empty matching pass may not leave the expected resource-completion record. This hypothesis needs direct verification. Neither problem should be solved by announcing a nonexistent device or blindly shortening a timeout.

The wider optimization review covers development-only tests and diagnostics, repeated copies and parses, page-table publication overhead, and duplicate console output. A thirty-second periodic Beringia statistics callback is distinct from the blocking IOKit waits. It belongs in the development profile; the real lazy timer and scheduler behavior must remain.

We aim for a usable Darwin terminal in 8 to 15 seconds on suitable physical PC hardware. We will preserve the functional development baseline, separate production from development contents, and measure actual command response and repeatability. We will not advertise this target as achieved until it has been measured.

## What follows

The immediate priority is consolidation and optimization of this working baseline. Physical Intel and AMD testing, full resource lifetime and shutdown qualification, the independently deployed Hosted path, RAM and SMP scaling, SSD/NVMe and genuine GPU/Metal acceleration remain substantial engineering work. Recovery/BaseSystem and a complete macOS environment require their own compatible inputs, evidence and licensing decisions. The project does not distribute proprietary Apple components or a macOS image.

## Credits and references

This is independent research building on Apple open-source XNU and Linux, and on relevant architectural and implementation work from [AFK-surf/xnulinux](https://github.com/AFK-surf/xnulinux/tree/583b9a1e08b3af0f697031c3c7078c930d71162a), [Beringia](https://github.com/cxgreat2014/Beringia/tree/39980d4b397360cd65b0adeff35b8fd8b68dacc5), and the [external x86_64 port](https://github.com/surprizeattackxx-dotcom/xnulinux/tree/4ba77c84f90dbe7273de22fe2e470df07664a34c). Their results and ours retain distinct scopes. The maintainer directed the work and ran the owner image builds and boots. OpenAI GPT-6.2 independently reviewed and integrated the candidate changes, Anthropic Claude implemented the focused corrections, and Astra supplied earlier timer work and the subsequent optimization analysis. No new upstream import or broad qualification follows from this report.
