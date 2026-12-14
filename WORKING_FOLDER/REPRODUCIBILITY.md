<!-- SPDX-License-Identifier: GPL-2.0-only -->

# Reproduction on your own infrastructure

Use the public repository at an exact revision. Public sources, recipes, tests, notices, patches and reports are the starting point; the private laboratory is not a dependency that a contributor is assumed to have.

Record your Linux distribution and kernel, compiler and toolchain versions, relevant source revisions and test environment. Choose resources appropriate to the task; do not copy host-specific storage paths, quotas, backup schedules or authentication details from another installation. Use relative workspace paths or explicitly configured local paths. Keep private configuration outside tracked files.

Inspect the public README, CONTRIBUTING.md, LICENSE-COMPLIANCE.md and referenced qualification and build documents. Obtain pinned third-party sources through their authorized upstream distribution channels, with exact revision and applicable license. Do not distribute retained binaries, proprietary SDK contents, private books, or artifacts without confirmed redistribution rights. Preserve attribution, original license texts and code semantics.

Prepare isolated candidates and finite test plans. Record the exact commands, inputs, environment, expected results, exit status and evidence hashes. Avoid unapproved physical module loads or host policy changes. Do not treat emulator, nested virtualization, and physical hardware as interchangeable.

When an artifact or original recipe is absent from the public revision, identify the precise missing dependency and whether it can be reconstructed from public sources. Report what can actually be reproduced; do not promise that every historical experiment can run from the repository alone until a clean-clone test establishes that fact.

## A retained build is not a fresh build

A previously verified object may be reused only within its established scope. Keep the original input identity, dependency record, compiler identity and output hash. When shared headers change, inspect their recorded consumers as well as the edited sources. Check the actual dependency paths used by the new compile; a matching filename is not proof of matching contents.

The December 10 integration compiled 183 affected or new units and linked 1,118 objects, including 935 verified retained objects. The complete incremental link and target module builds are recorded separately from the standalone guest observation. Missing generated inputs and unavailable build tools remain explicit limitations. This report is not a publicly distributed clean-source build kit. [Shared Monterey build evidence](../research/2026-12/dp361-interim/reports/2026-12-10-first-complete-shared-monterey-build.md).

The [recovery inventory](RECOVERY.md) now carries the exact ordered DP296 input identities and normalized command vectors. This does not remove the clean-source and license HOLDs.

## R112 retained construction chain

The first working Fusion terminal has a preserved internal chain of pinned parent builds, affected-object changes, binding generation, source overlays, component checks and owner receipts. The public report identifies the artifacts and dependencies; private binaries, logs and the internal cookbook are not released. Independent fresh source reproduction remains a separate task. [R112 evidence](../research/2026-12/dp361-interim/reports/2026-12-14-fusion-first-darwin-terminal-r112.md).

## Optimized R112

The cleanup and wait corrections were reviewed as separable changes and combined for an owner build. Six XNU objects changed; actual linked image and binding were regenerated. Keep old and new identities, negative test receipts and exact replay conditions. The public report records the retained chain, not an independently complete clean build kit. [Report](../research/2026-12/dp361-interim/reports/2026-12-14-fusion-optimized-terminal-r112.md).
