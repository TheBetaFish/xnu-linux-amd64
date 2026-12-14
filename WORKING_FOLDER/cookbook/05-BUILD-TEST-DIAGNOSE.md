<!-- SPDX-License-Identifier: GPL-2.0-only -->

# Recipe 05: Build, test and diagnose a kernel change

This recipe is a method for using the actual public build/test recipes, not a substitute for missing toolchain pins or a universal XNU build command.

## Ingredients

An authorized isolated worktree, exact source revision, the relevant public build recipe, identified dependencies and licenses, and enough measured resource headroom. Follow the actual toolchain and target requirements. Start with read-only review if a required input is missing.

## A concrete first test

From a suitable Linux checkout, inspect the public [test index](../../tests/README.md) and the corresponding source and README. The following are reviewed public userspace tests, not kernel builds. The replay verifier requires Python 3; the Mach-O structural validator requires GCC with C11 and UBSan support. Run as an ordinary user after authorizing the exact test scope.

~~~sh
(cd tests/hosted/monterey/replay-verifier && python3 -B -m unittest -v test_replay_verify.py)
CC=gcc sh tests/hosted/monterey/mach-header-validator/run.sh
~~~

The reviewed baseline includes three Python unit test methods and 229 synthetic structural checks. Record the actual result for your revision; do not treat expected output as a measured result. Neither test establishes a kernel boot or physical qualification. See the [getting-started guide](../../docs/getting-started.md).

## Step 1: Find the recipe

Use the repository state to locate its build report, qualification matrix and current report. Consult the relevant public source tree, scripts, tests, notices and documented build inputs at that commit. Do not run a command just because an AI generated it. Review the actual script and its effects first.

Ask:

> Identify the exact public build or test recipe for this assigned task. List the pinned source, toolchain, configuration, dependencies, commands, expected output and acceptance conditions. Distinguish verified inputs from missing ones. Do not launch anything until I approve the bounded plan.

If the exact recipe or a legally usable dependency is missing, document the gap. Do not silently use a different SDK, compiler or binary and call it a reproduction.

## Step 2: Run only the authorized scope

Use the verified recipe on the assigned candidate and capture exit status, configuration, output hashes and relevant logs. Keep original inputs and prior qualified candidates intact. Do not claim a new kernel result from a successful tool invocation.

A compile, link and runtime observation are separate results. Keep physical testing separately authorized; do not modify installed boot configuration or load privileged modules just because a guest passed.

## Step 3: Diagnose instead of guessing

If a result is unexpected, ask the agent to identify the earliest established divergence and list competing explanations. Examine original source, relevant documentation and the actual verifier before suggesting a change. Prefer a bounded check that distinguishes the explanations. A failed assertion may mean a defective kernel or a defective observation. Record both possibilities until the evidence resolves them.

Use adaptive depth: a known routine build needs less context than an unfamiliar kernel initialization failure. Read additional source when needed, not by loading every historical file. Do not reduce required checks.

### Exercise: reconcile allocator counters

In [DP236](../../research/2026-12/updates-1216-1235/README.md), the requested PV extent accounted for 1,068 pages, not the entire increase in wired pages. The first equality assumption failed. Original page-table objects and the local free list explained the difference. At the matched return, 1,068 + 5 + 463 = 1,536 pages. As an exercise, construct a synthetic accounting checker that rejects a single unexplained page, an incorrect owner count and a false local-list count. Test negative controls independently before applying a checker to an authorized isolated observation. This arithmetic is not a kernel replay and is not a general allocator invariant.

### Exercise: model a legal cache transition

In [DP253](../../research/2026-12/updates-1236-1255/README.md), a free path stored an encoded VM map entry into a local magazine even with normal caching disabled. A local cached element remains allocated in the backing bitmap. Use a synthetic 48-byte cache and two 80-byte magazines to model the observed push, pointer swap and pop. Predict each changed byte and reject an unexplained byte, wrong owner, duplicate element or incorrect bitmap bit. Preserve negative observations. Do not generalize this model to a global depot or unsupported slow path. This is a synthetic exercise, not a kernel replay.

### Exercise: distinguish discovery from activation

A capability bit describes what a processor can do, not what the running kernel has initialized. DP271 observed OSXSAVE clear before the original FPU activation; DP272 observed actual XCR0 and a changed XSAVE size. DP276 compared two same-boot snapshots and found just one changed PAT byte. For a synthetic exercise, compare two byte arrays and allow only an explicitly declared change. Reject an extra changed byte and a missing expected change; keep the pre/post snapshots. Do not treat this exercise as an MSR test or effective mapping qualification. [DP257-DP276 chronology](../../research/2026-12/updates-1256-1275/README.md).

### Exercise: separate ownership from delivery

An expired timer is not a delivered interrupt. DP293 observed a countdown from 1,000 to zero, a pending vector in IRR, an empty ISR, and IF clear. DP295 then tested clean CPU-record construction using two private destinations with different initial contents. Keep the original admission rejection and normal interrupt order. As a synthetic exercise, distinguish a pending request from handler entry and return, and distinguish an embedded pointer from a copy of its address. Reject an invalid pointer owner or a delivery claim without a handler observation. These exercises do not qualify hardware or public CPU refresh. [DP277-DP296 chronology](../../research/2026-12/updates-1276-1295/README.md).

### Exercise: a single CPU can still have two owners

One CPU does not imply one thread. DP310 established actual timer callback return, EOI and resumption at the interrupted RIP. DP315 then showed two threads interleaving CPU discovery against one backing record. In a synthetic exercise, track thread identity, destination and publication separately; reject a second construction while the first is incomplete. Normalize only known embedded pointers when comparing records. Keep the original admission rejection. DP316 is a private pre-interrupt reference, not a qualified public record. [DP297-DP316 chronology](../../research/2026-12/updates-1296-1315/README.md).

### Exercise: ownership, embedded pointers and refresh

A CPU record can contain a pointer into itself. DP321 found direct backing readers in the linked kernel. DP329 staged a private record with XSAVE rebased; DP333 gave the private bundle a single atomic owner, release READY and nonwaiting acquire reader. Test a second claim before and after READY, compare normalized bytes, and distinguish an actual later read from concurrent stress. DP336 distinguishes lazy construction from explicit refresh, but neither private readiness nor a classifier result admits the public record or proves AMD mitigation. [DP317-DP336 chronology](../../research/2026-12/updates-1316-1335/README.md).

### Exercise: a rejected clock measurement

A timer rejection is not a diagnosis. DP356 retained raw PM/TSC samples and independently reconstructed every predicate. Ten rejections exceeded only the combined bracket-width limit; other checked predicates passed. Serial retests recovered eight of nine previously rejected model combinations, without establishing a scheduler cause. Preserve the rejected samples, distinguish earlier CPU and clock preview failures, and test a bounded retry against the original validator rather than weakening it. [DP337-DP356 chronology](../../research/2026-12/updates-1336-1355/README.md).

### Exercise: a successful allocation is not a successful pin

DP361 result 20 combines a previously tested CMA provider and a previously tested small-allocator VMA/pin path. The first run timed out. Add bounded markers before and after allocation, VMA access and the long-term pin call; preserve the original timeout, exact guest identity, exit receipt and instrumented run separately. Check the observed call boundary before attributing the cause. Do not infer clean teardown from a forced stop or remove Linux pin restrictions to make a test pass. [Results 11-20](../../research/2026-12/dp361-interim/reports/2026-12-05-xnu-fusion-memory-context.md).

### Exercise: an address is not a reservation

Compare the actual Linux-managed mapping with the Mach-O link address; check every page, its permissions and backing identity. Keep offline fixups separate from executable mappings. Inspect the exact instruction bytes for fixed address literals that are not relocation sites. A failed modpost is evidence of an unavailable interface, not permission to bypass it. [Results 21-30](../../research/2026-12/dp361-interim/reports/2026-12-05-xnu-fusion-address-entry.md).

### Exercise: one clock domain at a time

Record TSC presence, constant/nonstop flags, calibrated frequency and Linux instability independently. Compare ordered cross-CPU samples from the logical counter without changing CPU flags. Check the XNU consumers before changing units. Keep component compile, partial link, Linux-only boot and foreign execution as separate results. [Results 31-40](../../research/2026-12/dp361-interim/reports/2026-12-05-xnu-fusion-linux-owns-machine.md).

### Exercise: stop admission before releasing ownership

Trace the actual upstream callers first. Keep a pending request, close admission, cancel waiters, drain execution, then verify the last reference and asynchronous callback before freeing anything. Do not use a synchronous IPI as proof of asynchronous completion. In a network test identify your own packet and wait for its callback rather than assuming global counters are yours. Record the exact path, hooks, source identity and removal procedure of each temporary checker. Keep test tooling outside production source where possible. [Results 41-50](../../research/2026-12/dp361-interim/reports/2026-12-05-xnu-fusion-stop-before-free.md).

### Exercise: code is not its owner

Pin the original object and linked image. Compare instruction bytes, relocation targets and exact permitted transformations. Use a real native loader and its own unwind metadata for a carrier experiment; do not attribute that metadata to unrelated memory. In a separate mapping test check the actual allocation and byte ranges without calling unqualified text. Keep the negative admission case. Distinguish Linux reference calculations from actual foreign instructions. A captured NMI inside the original loop is stronger evidence than an uneventful boot. [Results 51-60](../../research/2026-12/dp361-interim/reports/2026-12-05-xnu-fusion-code-and-ownership.md).

### Exercise: preserve the boot sequence

Read the original machine entry and its consumers before adding a hosted adapter. Trace the boot CPU object, per-CPU data, first thread and stack ownership separately. A NULL current thread may be the correct early state. Count actual callback entries, check relocations and keep the native return and unwind checks. Do not advance the startup phase by hand or borrow the host CPU register base. [Development snapshot](../../research/2026-12/dp361-interim/reports/2026-12-06-xnu-fusion-toward-bootstrap.md).

### Exercise: the compiler flag is not the instruction

Pin the compiler source and actual object. Compare the generated constructor's LLVM function attributes with an ordinary function; inspect the final disassembly and relocations. Trace the missing attribute to its source condition. Rebuild only the affected compiler unit in an isolated candidate, keep the original compiler, and test explicit keep and extern overrides as well as real generated consumers. Do not rewrite a one-byte return in place or disable mitigations. Separately check when the original kernel writes and seals late-const data. Report a link, offline reconstruction, actual execution and unwind test as different evidence. [Results 61-70](../../research/2026-12/dp361-interim/reports/2026-12-06-xnu-fusion-building-the-kernel.md).

### Exercise: an unwind row is not an entry permit

Pin the exact linked image and reconstruct actual instruction intervals with external branch relocations. Verify bytes and destinations independently. Keep undefined ORC gaps, distinguish a static lookup from live registration and inspect callback arguments and ownership separately. A userspace sort test is not a startup callback test. [Results 71-80](../../research/2026-12/dp361-interim/reports/2026-12-06-xnu-fusion-the-bootstrap-boundary.md).

### Exercise: stop analyzing what the test can observe

Retain a known-good reference, distinguish a static overapproximation from a conditional execution path, preserve negative controls, and compare the actual build and runtime receipts. Keep component, scoped execution, and full qualification separate. Assign one integrator and retain independent implementation and review provenance. [Build15 report](../../research/2026-12/dp361-interim/reports/2026-12-08-xnu-fusion-the-first-bootstrap-return.md).

### Exercise: distinguish a missing input from a source defect

For a new translation unit, compare a missing header with the pinned upstream tree, the full export tree and the reduced build stage. Preserve the first failure. Identify whether the staging recipe or the candidate source is at fault, then keep the corrected attempt separate. A previous unit's complete dependency list may be incomplete for a new consumer.

Before admitting a new link, reconcile changed header consumers, retained object identities and generated metadata. Distinguish a target export-table check from an actual target build, and a complete incremental link from a clean-source reconstruction. Keep standalone regression evidence separate from hosted runtime qualification. [December 10 build report](../../research/2026-12/dp361-interim/reports/2026-12-10-first-complete-shared-monterey-build.md).

### Exercise: test the serializer before the CPU

In the December 11 loader test, one field claimed 4,096 more bytes than the memory grants covered. The original serializer accepted that disagreement. The repaired version returned an error before changing either output buffer or entry state. The test also checked that valid layouts still produced identical bytes on a second pass. Which assertion proves error handling? Which observation would require running the physical CPU? [Component verification](../../research/2026-12/dp361-interim/reports/2026-12-11-shared-monterey-component-verification.md)

## Step 4: Verify and report

Compare the result with the original acceptance criteria, relevant regressions and known negative controls. Keep full local evidence, but send a compact review packet. Use [the result template](../templates/RESULT.md). Report PASS_SCOPED, FAIL, HOLD, INCOMPLETE or UNVERIFIED as warranted by the actual observation.

If uncertainty persists, use [Recipe 06](06-MULTIPLE-AGENTS.md). If verified, prepare the handoff described in [Recipe 07](07-HANDOFF-AND-CONTRIBUTION.md).

## Exercise: a module build is not an execution test

Keep the candidate and integrated source identities separate. Build against the installed target headers, preserve actual MODPOST output, and compare results from cloud and local hosts without assuming interchangeable binaries. Check the same data contract independently and preserve the failing input before fixing it. A clean module build does not qualify the kernel lifecycle. [DP361 results 88-90](../../research/2026-12/dp361-interim/reports/2026-12-09-shared-monterey-module-integration.md).

### Exercise: distinguish a software frame from the hardware return

Read the actual producer and consumer of a saved register word, including architectural fixed bits and separate general-register results. A minimal correction preserves the other validation predicates and does not change the original saved image. Compare a negative fixture, the changed function and the next owner boot; they answer different questions. Measure terminal readiness separately from shell exit and resource withdrawal. [R112 report](../../research/2026-12/dp361-interim/reports/2026-12-14-fusion-first-darwin-terminal-r112.md).

### Exercise: a timeout is not a slow kernel

Verify the actual producer, match condition, completion and error cases before correcting a readiness dependency. Preserve the original deadline for configurations that need it. Measure complete first command response and prompt with explicit start boundaries. [R112 case](../../research/2026-12/dp361-interim/reports/2026-12-14-fusion-optimized-terminal-r112.md).
