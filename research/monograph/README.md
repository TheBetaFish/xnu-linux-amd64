# Research monograph

The chapters below follow the decisions and failures in journal order. The dated reports record later changes to the shared XNU kernel. For the current candidate, use [R112 optimized Fusion Darwin terminal](../2026-12/dp361-interim/reports/2026-12-14-fusion-optimized-terminal-r112.md) and [Current Status](../../README.md#current-status). The [December 10 build](../2026-12/dp361-interim/reports/2026-12-10-first-complete-shared-monterey-build.md) has its own standalone observation.

## DP361 interim update (December 5, 2026)

DP361 is our kernel baseline for the hosted desktop; QEMU provides isolated kernel and userspace diagnostics. The integrated 1,114-object build produces the same kernel on two independent development hosts. Standard GNU GRUB reaches the project-owned PID 1 on Intel Broadwell-v2 and AMD EPYC-Milan-v1 under single-vCPU QEMU TCG. The original console captures show XNUL_PID1_624_PASS, HFS root mount and SMEP/SMAP enabled. We now test original Darwin userspace components incrementally on this kernel, changing it only when a demonstrated functional need warrants a reproducible test. This is not bare-metal or desktop qualification. [Evidence and screenshots](../2026-12/dp361-interim/README.md).

**Adapt XNU to the PC, not the PC to the Mac.**

We started with a question: what would it take to make XNU run on a PC without asking the PC to pretend to be a Mac? The first answers came from a compiler, a linker, and a long list of things that did not work. This is the story of following those failures down to their causes, one experiment at a time.

The point is not to collect green check marks. It is to understand the kernel well enough to change only what needs changing, to keep the software free, and to leave evidence that somebody else can check. A successful link is not a boot, and a boot is not a desktop. We will make those distinctions even when they spoil a perfectly good headline.

The maintainer uses paid Pro-level services from OpenAI (ChatGPT/GPT), Anthropic (Claude), and xAI (Grok). GPT and Claude contribute to assigned engineering and review; Grok is consulted occasionally for independent comparative analysis. The chapter records distinguish the actual participants from the general workflow.

The chapters follow the original journal appearance order, including nonsequential section numbers. Later corrections are marked as such. For the current state of the project rather than this historical narrative, use the [research journal](../README.md) and [qualification matrix](../../docs/qualification-matrix.md).

## Volume I: Recovering the Intel build chain

Before a kernel can run, somebody has to build it. This volume starts with cctools and the original assembly offsets, works through missing Mach and BSD providers, and ends where the C++ and generated interfaces become the next real obstacle.

| Chapter | Source checkpoint | Report |
| --- | ---: | --- |
| 0001 | 23 | [Restoring cctools and assembling the first Intel units](0001-cctools-and-assembly.md) |
| 0002 | 24 | [OSFMK C coverage and the 316/319-input links](0002-osfmk-and-mig.md) |
| 0003 | 25 | [Current-root provider expansion to 794 inputs](0003-root-provider-expansion.md) |
| 0004 | 21 | [The public fork and source-version decision](0004-fork-and-source-pins.md) |
| 0005 | 26 | [Current-root genassym and the 812-input link](0005-current-root-assembly.md) |
| 0006 | 27 | [Rejecting an unproven hibernation provider](0006-hibernate-provider-rejected.md) |
| 0007 | 28 | [Correcting MIG exports and linking 813 inputs](0007-mig-exports-and-hibernate.md) |
| 0008 | 29 | [Historical planning estimate at the 813-input boundary](0008-historical-planning.md) |
| 0009 | 30 | [Component inventory and the 969-symbol audit](0009-component-and-symbol-audit.md) |
| 0010 | 31 | [Reconstructing missing component recipes: 841 inputs](0010-missing-c-batch.md) |
| 0011 | 32 | [BSD syscall generation and the 845-input link](0011-bsd-syscall-generation.md) |
| 0012 | 33 | [Exact-recipe C recheck: 852 inputs](0012-exact-recipe-recheck.md) |
| 0013 | 34 | [Completing configured C and assembly coverage](0013-c-compatibility-track.md) |
| 0014 | 35 | [First complete C++ target audit](0014-cxx-first-pass.md) |

## Volume II: DriverKit generation and C++ provider compatibility

The compiler is now asking harder questions. A generator from a different XNU era can produce plausible C++ that is wrong for Monterey. This volume follows the work from parser setup through message layout, port direction, dispatch and the cross-translation-unit ABI.

| Chapter | Source checkpoint | Report |
| --- | ---: | --- |
| 0015 | 36 | [Recovering the IIG parser environment](0015-iig-parser-environment.md) |
| 0016 | 37 | [Ordinary Monterey RPC adaptation and typed-allocation probes](0016-monterey-rpc-kalloc.md) |
| 0017 | 38 | [Annotated Mach port direction and measured wire layout](0017-port-direction-and-layout.md) |
| 0018 | 39 | [Alignment-safe wire parsing and the first generated implementation](0018-alignment-safe-wire.md) |
| 0019 | 40 | [IOEventLink and IOWorkGroup port families](0019-eventlink-workgroup.md) |
| 0020 | 41 | [One-way action dispatch and inheritance](0020-action-inheritance.md) |
| 0021 | 42 | [Local CheckForWork and InterruptOccurred reply reuse](0021-reply-reuse.md) |
| 0022 | 43 | [Service and state notification families](0022-notification-families.md) |
| 0023 | 44 | [Memory map and buffer descriptor wire families](0023-memory-wire-families.md) |
| 0024 | 45 | [Fixed-array contracts in memory descriptor and DMA methods](0024-memory-dma-arrays.md) |
| 0025 | 46 | [IOUserClient range and asynchronous completion boundaries](0025-userclient-ranges.md) |
| 0026 | 47 | [IOService generated dispatch](0026-ioservice-wire.md) |
| 0027 | 48 | [OSObject base dispatch and qualified vtable calls](0027-osobject-base-wire.md) |
| 0028 | 49 | [Completing the generated IOUserServer unit](0028-userserver-generator.md) |
| 0029 | 50 | [First handwritten IOKit provider repairs](0029-handwritten-format-repairs.md) |
| 0030 | 51 | [Cross-translation-unit vtable consistency](0030-cross-tu-vtable-audit.md) |

## Volume III: Handwritten providers and the first strict executable

The remaining work moves from generated interfaces to handwritten code, callbacks, startup records and final-build machinery. The payoff is a strict executable link with no undefined names. It is a milestone, not the end of the boot story.

| Chapter | Source checkpoint | Report |
| --- | ---: | --- |
| 0031 | 52 | [Independent architecture version targets](0031-architecture-version-decision.md) |
| 0032 | 53 | [Darwin knote layout and five handwritten providers](0032-knote-and-handwritten-probes.md) |
| 0033 | 54 | [Polled I/O and command-gate callback storage](0033-polled-and-commandgate.md) |
| 0034 | 55 | [Typed startup and member callback adapters](0034-typed-startup-and-members.md) |
| 0035 | 56 | [Typed startup, timer storage and filter block lifecycle](0035-startup-timer-and-filter.md) |
| 0036 | 57 | [Statistics startup and NVRAM serializer evidence](0036-statistics-and-nvram.md) |
| 0037 | 58 | [Interrupt event-source and power queue callback contracts](0037-interrupt-and-power-queue.md) |
| 0038 | 59 | [Thread-start and workloop continuation contracts](0038-thread-and-workloop.md) |
| 0039 | 60 | [IOService and controller conditional integration gates](0039-service-controller-gates.md) |
| 0040 | 61 | [Hibernate diagnostics and power-management adapters](0040-hibernate-and-power-management.md) |
| 0041 | 62 | [Complete component coverage and conditional integration](0041-complete-component-coverage.md) |
| 0042 | 63 | [First complete 984-input diagnostic relocatable link](0042-diagnostic-link-984.md) |
| 0043 | 64 | [Original final-build providers and the 988-input link](0043-final-build-providers-988.md) |
| 0044 | 65 | [Correct kernel-mode MIG generation](0044-kernel-mode-mig.md) |
| 0045 | 66 | [Bootstrap lifecycle and original KLD routing](0045-bootstrap-and-kld.md) |
| 0046 | 67 | [External Firehose and historical profiling providers](0046-firehose-and-historical-pgo.md) |
| 0047 | 68 | [First strict Intel XNU executable link](0047-first-strict-executable.md) |

Current coverage (DP356 / CP1355): 47 public individual historical accounts through R0047 (CP68), verified against their original journal records. The indexed source journal contains 1,334 records through CP1355. The next public individual chapter is R0048 (CP69). These counts are not equivalent to independently reproduced experiments or completed individual publication-ledger records (currently zero). The [engineering history](../2026-11/history/engineering-history-through-612.md) and thematic reports cover later milestones without pretending to be individual-record monograph coverage.

Historical inventory snapshots remain valid for their stated boundaries: 659 records at CP680, 734 at CP755, 874 at CP895 and 975 at CP996. Journal order is original appearance order, not a renumbered sequence. Chronological cycle reports are separate from individually authored chapters; the current published chronology is [DP337-DP356](../2026-12/updates-1336-1355/README.md).

The original experiment records and evidence remain in the research archive. These historical accounts do not constitute a complete public reproduction bundle. Historical commands, results and hashes require independent review. No new runtime tests were performed for this series.

The [CP643-755 chronology](../2026-11/updates-643-755/README.md) is a separate scoped research account, not additional monograph chapters or complete individual reproduction bundles.

## Later research: chronological cycle notes

<a id="research-update-dp137-to-dp156"></a><a id="research-update-dp157-to-dp176"></a><a id="research-update-dp177-to-dp196"></a><a id="research-update-dp197-to-dp216"></a><a id="research-update-dp337-to-dp356"></a><a id="research-update-dp317-to-dp336"></a><a id="research-update-dp297-to-dp316"></a><a id="research-update-dp277-to-dp296"></a><a id="research-update-dp257-to-dp276"></a><a id="research-update-dp237-to-dp256"></a><a id="research-update-dp217-to-dp236"></a><a id="research-update-dp117-to-dp136"></a><a id="research-update-cp996-to-dp016"></a><a id="research-update-dp017-to-dp036"></a><a id="research-update-dp037-to-dp056"></a><a id="research-update-dp057-to-dp076"></a><a id="research-update-dp077-to-dp096"></a><a id="research-update-dp097-to-dp116"></a>

The numbered chapters follow the original journal. For later entries, the [cycle index](../README.md#cycle-reports) links each range to its original evidence. The [latency charts](../2026-11/updates-996-1015/benchmarks/README.md) include the underlying measurements.

## DP361: memory ownership and the way back

The 308 MiB allocation and cooperative Linux CPU-context tests passed within their diagnostic scopes; the large-CMA long-term pin did not return. Native XNU entry remains unresolved. The dated report preserves the distinction between an inactive table walk and a real address-space transition. [Results 11-20](../2026-12/dp361-interim/reports/2026-12-05-xnu-fusion-memory-context.md).

This is a reviewed research update, not a newly expanded numbered monograph chapter.

## DP361: the address is not the kernel

The non-CMA diagnostic resolves the scoped pin problem without weakening Linux restrictions. Active RO/NX mappings and offline relocation expose a native address assumption that is not a relocation. The separate XNU address service links into a full candidate and reaches native VM initialization, but PID 1 and hosted entry remain open. The external execmem modpost rejection and IBT compile correction define the next boundary. [Results 21-30](../2026-12/dp361-interim/reports/2026-12-05-xnu-fusion-address-entry.md).

This is a reviewed research update, not a newly expanded numbered monograph chapter.

## DP361: Linux owns the machine

The dedicated Linux image boots to its own PID 1 on both TCG CPU models. The lease, synchronous callback and drain experiments use the original control kernel; the new provider objects compile together but XNU has not entered them. A missing TSC guarantee is now an observed predicate, and a logical nanosecond clock is a separate candidate, not a native TSC substitute. The fixed execmem probe is a compile result. [Results 31-40](../2026-12/dp361-interim/reports/2026-12-05-xnu-fusion-linux-owns-machine.md).

This is a reviewed research update, not a newly expanded numbered monograph chapter.

## DP361: Stop before you free

The dedicated Linux image now tests one private executable allocation without calling it. Offline Mach-O and ELF text agree for three functions; runtime unwind ownership is still missing. On the control kernel, service cancellation, actual execution drain, file references and asynchronous callbacks establish small pieces of the shutdown contract. The network test also found that an unrelated IPv6 frame can confuse absolute packet counts. [Results 41-50](../2026-12/dp361-interim/reports/2026-12-05-xnu-fusion-stop-before-free.md).

This is a reviewed research update, not a new numbered chapter.

## DP361: Code and ownership

A useful distinction emerged once the first original Monterey routines ran through the Linux adapter. The ELF carrier has a real Linux text owner. A separate Mach-O allocation does not acquire that owner by containing identical bytes. A real NMI inside the carrier tested the native unwind path. Later, the dedicated Linux image admitted a private M1 call while refusing production FKI clock admission; the separate Mach-O test mapped bytes but executed none of them. [Results 51-60](../2026-12/dp361-interim/reports/2026-12-05-xnu-fusion-code-and-ownership.md).

This is a reviewed research update, not a new numbered chapter.

## DP361: Toward bootstrap

A working foreign function does not imply a working foreign kernel. The separate Mach-O map now has scoped execution and real NMI unwind evidence. The next image links original clock, startup and master CPU initialization; its new loader binding is still open. On x86, Linux must keep GS and the exception context. The XNU boot CPU precedes the first XNU thread, just as in Monterey. [December 6 development snapshot](../2026-12/dp361-interim/reports/2026-12-06-xnu-fusion-toward-bootstrap.md).

This is an editorial research update, not a new numbered chapter.

## DP361: Building the kernel

The separate Mach-O mapping experiments led to a real Linux logical memory provider, then a coherent hosted XNU link. The byte-exact offline relocation was necessary, but it did not make the image executable. The linked DATA_CONST segment exposed the original late lockdown contract; the compiler exposed a missing return-thunk attribute in generated functions. Both cases are reminders to read the actual code and binary, not merely the flags or the names of sections. The patched compiler passes scoped real C++ regressions; the new kernel has not run. [Results 61-70](../2026-12/dp361-interim/reports/2026-12-06-xnu-fusion-building-the-kernel.md).

This is a reviewed research update, not a new numbered chapter.

## DP361: The bootstrap boundary (December 6, historical snapshot)

At that reporting boundary, DP361 results 71-80: coherent hosted Monterey relinks with corrected compiler-generated returns, native-only code isolated, hosted logging and DF-preserving memory routines, exact-image NX loader metadata, and scoped foreign ORC and startup target analysis. The actual 2,724-record startup table sorts correctly in isolated userspace. The new kernel has not executed; RX admission, complete call/data ownership, panic recovery and live unwind remain open. Linux image 7 and the production clock HOLD are unchanged. BaseSystem First is the next graphical Darwin target after hosted kernel prerequisites. We intend to boot version-matched Monterey Recovery before the full desktop. The optional XNU Fusion USB profile will use standard GNU GRUB, Liquorix Linux, FKI and our separate XNU, then a user-supplied BaseSystem image. Generic XNULINUX hosted installations retain the existing AFK-surf prepared-system-disk workflow. No proprietary Recovery image is included; user-supplied Apple software remains subject to applicable license restrictions. Recovery boot, installation, USB layout and physical operation are not yet qualified. [Results 71-80](../2026-12/dp361-interim/reports/2026-12-06-xnu-fusion-the-bootstrap-boundary.md).

This is a reviewed research update, not a new numbered chapter.

## DP361: The first bootstrap return

[Read the thematic monograph entry](dp361-the-first-bootstrap-return.md). The historical numbered chapters retain their original order.

## DP361: Shared Monterey Module Integration

[Read the thematic monograph entry](dp361-shared-monterey-module-integration.md). The numbered chapter sequence is unchanged.

### December 10, 2026: The first complete shared Monterey build

[Read the engineering narrative](dp361-first-complete-shared-monterey-build.md) and its [technical report](../2026-12/dp361-interim/reports/2026-12-10-first-complete-shared-monterey-build.md). This thematic account preserves the numbered chapter sequence and does not claim a hosted boot.

### December 11, 2026: From the first root to the real VM code

The real difficulty in a dual-kernel system is not getting two kernels to link. It is keeping one kernel's ordinary startup assumptions from breaking the other's resource ownership. This evening's work connected three successive Monterey candidates: the owned entry and Idle successor, the shared Intel/AMD clock and CPU preparation, and the early VM/pmap and resident loader. A read-only header write moved into the loader. Late constants acquired a separate lifetime instead of making every constant writable. The module's negative MODPOST was reproduced rather than hidden. The original Monterey BSP has not executed, and no new numbered chapter or functional milestone is claimed. [Technical narrative](../2026-12/dp361-interim/reports/2026-12-11-monterey-bsp-clock-and-vm-integration.md).

### December 12, 2026: The last eleven imports

The actual Linux build made the failure precise. Instead of publishing every symbol to get a green MODPOST, the next loader removed sixteen irrelevant dependencies and retained the existing export gate. The linked return thunk now has its actual return-site record. [Read the engineering report](../2026-12/dp361-interim/reports/2026-12-12-monterey-bsp-execution-boundary.md). No original BSP execution claimed.

### December 12, 2026: A screen a human can use

After years of Unix teaching us to love terminals, we finally have one of our own. Two Darwin processes, two windows, real files. GRUB starts the standalone reference; the shared Linux provider is still being qualified. [Read the engineering report](../2026-12/dp361-interim/reports/2026-12-12-darwin-terminal-and-two-window-desktop.md).

[Back to research journal](../README.md)

---

<p align="center">
  <sub>Support the maintainer via the existing <a href="https://diyaudio.rs/">diyAudio.rs</a> donation button. Thank you!</sub>
</p>

<p align="center">
  <a href="https://www.paypal.com/cgi-bin/webscr?cmd=_s-xclick&amp;hosted_button_id=AEXH39XRNHZQ2&amp;currency_code=EUR"><img src="https://img.shields.io/badge/PayPal-donate-0070BA?logo=paypal&amp;logoColor=white" alt="Donate via PayPal"></a>
</p>

### December 13, 2026: The kernel on the other side of the interface

The standalone desktop provides a known Darwin workload. The private Fusion runs bring the shared kernel to a narrower memory-publication disagreement. A rejected mapping is evidence that a contract is enforced, not evidence of a finished boot. [Read the engineering report](../2026-12/dp361-interim/reports/2026-12-13-fusion-late-monterey-startup.md).

## R112: from the first init loader to an interactive process

The first working Fusion terminal follows three independent corrections to the actual map and user-return contracts: writable scratch data must stay NX; software nesting markers belong in logical XNU tables, not hardware copies; and a software saved flags image is not identical to the architectural return frame. The owner boot demonstrates process execution, Mach messages, PTY and HFS+ file access. The shell exits normally; the outer guest timeout and the remaining IOKit waits are retained. [R112 report](../2026-12/dp361-interim/reports/2026-12-14-fusion-first-darwin-terminal-r112.md).

## R112: remove the two service waits

The optimized R112 development image reaches a complete Darwin prompt 12.448396 seconds after GRUB selection, executes a real command and displays the next prompt at 12.787253 seconds in one private Intel QEMU/KVM run. Both former thirty-second IOKit waits are absent. Linux remains running beneath XNU through FKI; actual project-owned PID 1, Mach IPC, PTY and HFS+ file access remain functional. The original automatic timeline rejected a host PTY CR translation; a separate byte-checked replay of the retained raw serial stream confirms the exact response and prompt. Shell exit 0 and QEMU SIGINT/rc0 were observed; controlled FKI drain remains unverified. A successful empty match must be distinguished from a failed or incomplete match. The verified no-NVRAM platform retains a real RTC and ordinary deadlines for other configurations. [Engineering account](../2026-12/dp361-interim/reports/2026-12-14-fusion-optimized-terminal-r112.md).
