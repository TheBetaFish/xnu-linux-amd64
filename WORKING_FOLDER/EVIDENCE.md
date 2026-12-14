<!-- SPDX-License-Identifier: GPL-2.0-only -->

# Evidence and qualification

Keep the exact conditions behind every technical claim. A source review, successful object compilation, partial link, full link, synthetic fixture, emulator observation, ordinary standalone boot, hosted execution and physical qualification are different evidence classes. A build on an AMD host is not proof of AMD kernel execution. A successful mount is not user-mode completion.

For every significant result record source revision, target version, host and execution class, CPU model where applicable, recipe, exact commands, configuration, artifact hashes, expected acceptance conditions, actual exit and observations, positive and negative controls, and known limitations. Keep local raw logs; publish only reviewed, relevant material that may be redistributed.

Before reporting PASS, check the exact applicable criteria and the actual evidence. PASS_SCOPED describes a narrower verified result. HOLD remains open until its original closure conditions and review are satisfied. INCOMPLETE and UNVERIFIED distinguish missing evidence from a demonstrated failure. Do not invent a result, relax a criterion, or infer physical or hosted success from a TCG test.

Count what was measured. A checksum list records artifact identities. A functional test needs an executed path, an input and an observed outcome. The [component report](../research/2026-12/dp361-interim/reports/2026-12-11-shared-monterey-component-verification.md) gives distinct results for source replay, compiler/linker output, HFS+ file contents and the unexecuted physical interval.

Use the repository's public qualification matrix and current project state. If the required acceptance condition or proof is not public, record that limitation and seek maintainer clarification or independently establish the necessary evidence. Never silently reconstruct unavailable evidence from an old summary.

Use templates/RESULT.md and templates/HANDOFF.md. These are documentation aids, not new gates or a replacement for the established checkpoint and review history.

## DP361 desktop evidence

R94: standalone GRUB/XNU, two TCG models, owned PID 1, independent PTYs and two windows. Saved raw guest records reconstruct fourteen identical-scope frames. R95 is a separate Linux image, not a boot observation. [Report](../research/2026-12/dp361-interim/reports/2026-12-12-darwin-terminal-and-two-window-desktop.md).

## DP361 Fusion startup evidence

Separate a build, pre-entry resource failure, guest startup fault, offline regression and an actual functional result. Record the first observed failure and exact image; a later QEMU exit does not identify the first stop. The [R105-R110 report](../research/2026-12/dp361-interim/reports/2026-12-13-fusion-late-monterey-startup.md) also distinguishes a plausible producer from an observed one.

## From root mount to process execution

Verify the mounted filesystem and the actual init loader separately from the first user instruction. Retain the exact image and final run manifest. A new failure after a real milestone is not a completed boot; a suspected producer is not an observed call stack. [Case study](../research/2026-12/dp361-interim/reports/2026-12-14-fusion-darwin-root-and-init-loader.md).

## R112: verify the process, not just the screen

Pin the exact image and root. Identify the actual PID 1 check, bidirectional Mach reply, PTY master/slave operations, fork and exec, independent command results and exit status. A duplicated console echo does not prove a nonce response. A shell exit does not establish host resource drain. Preserve both the successful result and outer timeout. [Case study](../research/2026-12/dp361-interim/reports/2026-12-14-fusion-first-darwin-terminal-r112.md).

## R112: measure the actual response

Retain an invalid measurement record. Compare the entire raw serial stream with the timed transport, establish the exact transformation and replay the real command recognizer against original bytes and timestamps. Do not generalize a transport correction into acceptance of arbitrary malformed output. [Case study](../research/2026-12/dp361-interim/reports/2026-12-14-fusion-optimized-terminal-r112.md).
