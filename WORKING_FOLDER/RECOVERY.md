<!-- SPDX-License-Identifier: GPL-2.0-only -->

# Recover the project, not the disk

If the original development disk disappears, start with Git, not with a new AI prompt about how to build XNU. The repository contains the public record, the method, source pins, reviewed code and a growing reconstruction inventory. It must never pretend to contain artifacts that are still missing.

The purpose of this guide is to help another developer continue the work, not to promise a complete laboratory restore from Git. The DP296 inventory remains a historical reference. The main candidate source and applicable build information will be published when cleared under existing technical and license requirements. Contributors establish their own environments. Clean-source and distribution requirements are unchanged.

## Establish the last known state

On a new Linux machine, clone the repository into an unused directory. Record the actual commit and check that the worktree is clean. Read the repository-root PROJECT-STATE.json, this folder's AGENTS.md, DEVELOPMENT.md, EVIDENCE.md, the qualification matrix and the current report. The public checkpoint is a recovery baseline, not a live copy of a private journal. Do not assume any later private work survived. Keep a new local journal and explicitly mark historical observations as inherited, not newly reproduced.

```sh
git clone https://github.com/mikorist/xnulinux-x86_64.git
cd xnulinux-x86_64
git rev-parse HEAD
git status --short
python3 WORKING_FOLDER/recovery/check.py
```

The checker reads local JSON and hashes the inventory when an object directory is provided. It does not download, build, admit or delete anything. A missing object is reported as missing, not recovered from its checksum.

## Astra source recovery

For the newer R112 source snapshot, enter `targets/monterey/astra` and read [NEXT.md](../targets/monterey/astra/NEXT.md). Use [HISTORY.md](../targets/monterey/astra/HISTORY.md) for the kernel and Linux source stages and [STAGES.md](../targets/monterey/astra/STAGES.md) for the actual offline clone check. Do not assume that a fresh clone can reproduce every private owner runtime output. Preserve the unqualified inputs and all protection gates. The older public checkpoint recovery below remains useful for its recorded scope.

## The factual minimum

| Item | Location or status |
| --- | --- |
| Architecture, version and policy | DEVELOPMENT.md, AGENTS.md and repository docs |
| Technical history and scope | PROJECT-STATE.json, research reports and qualification matrix |
| Exact ordered candidate object identities | recovery/dp296-inputs.json (1,114 rows) |
| Recorded compile, link and ISO argv | recovery/dp296-recipes.json (paths normalized) |
| Published continuation and output identities | recovery/dp296-state.json |
| Original source and toolchain pins | ../targets/monterey/target.json and ../docs/build.md |
| Working test examples | ../tests/README.md and cookbook/05-BUILD-TEST-DIAGNOSE.md |
| Private patches, generated headers and retained objects | Not a complete public export; recover from an authorized backup or reconstruct from licensed sources |
| Local MCP server and authentication | Reprovision your own authorized service; implementation and credentials are not included |

The inventory is for DP296 / CP1295, a historical reviewed public boundary. It includes object basenames, order, byte lengths and SHA256 identities, not the binaries. The recorded command vectors preserve flags and argument order but map laboratory paths to a proposed local recovery layout. They are reference data, not a ready-to-run build script. Path normalization changes command bytes and can change debug information or binary hashes; the original recipe hashes identify the historical versions. The public repository does not yet supply all source modifications, generated dependencies, linker metadata, the retained fifteen historical inputs or the exact owned root fixture. Source-license clearance remains open. A clean clone can recover the method and continue eligible research, but cannot yet reproduce the exact DP296 kernel by itself.

## Reconstruct in dependency order

1. Verify the pinned Monterey XNU revision and LLVM revision. Acquire third-party sources from verified lawful upstream locations. The exact historical XNU-builtin compiler patch has a recorded reference commit but its distribution source must be confirmed. Do not substitute an ordinary Clang without checking the required XNU builtins and Mach-O target.
2. Reproduce the compiler, resource headers and ld64 version. The historical compiler recipe used CMake/Ninja, X86 only, Release with assertions enabled, tests/examples/benchmarks disabled, and a bounded parallel build. Preserve the exact tool identity and patch. Generate the RELEASE_X86_64 configuration and kernel MIG files, then restore the required local headers with their provenance.
3. Recover or rebuild individual input objects with exact source, generated dependencies and compile arguments. Compare each object against the ordered inventory; do not quietly replace a missing retained object with an unrelated build. Mach-O section layout, symbol providers, relocation and linkage must match the intended target. Keep historical and new candidate identities distinct.
4. Link with the recorded Mach-O linker and ordered file list, linker metadata and section options. Audit undefined symbols and output hash. Rebuild the standard GNU GRUB ISO only when its modules and owned HFS root fixture are available and authorized. Verify extracted kernel, root and GRUB configuration hashes. Do not invent a loader epoch or introduce a mandatory custom loader.
5. Run scoped native Milan and Intel Broadwell-v2 TCG UP controls, then separately qualify other execution modes. Reuse unchanged verified evidence; changed inputs require relevant regression tests. A relink is not a runtime result. A pending IRQ is not delivery. Recover the actual proof, not just its summary.

To check recovered objects, stage them in a flat directory using the unique basenames in the inventory and run `python3 WORKING_FOLDER/recovery/check.py --objects /path/to/recovered/objects`. The verifier refuses missing or mismatched files and never rewrites the objects. Byte identity is only one part of provenance and qualification. If exact reproduction is impossible, record the missing dependency, legal status and next safe action. Continue independent eligible tasks instead of silently replacing inputs.

## Keep a small recovery set outside the working disk

Retain a reviewed source and patch set, pinned upstream revisions, generated dependency recipes, ordered input and output hashes, raw positive and negative observations that cannot be reproduced, the current journal and HOLD criteria, and backup/restore receipts. Use an encrypted independent backup for nonpublic material. Test restoration into a new directory; verify dependency closure and hashes before declaring recovery or removing any artifact. Credentials and private configuration belong in a separately managed secret store, never Git. Preserve license notices and don't assume that public access grants redistribution rights.

At normal reviewed publications, keep the guidance and evidence references accurate; retain historical inventories with their original scope. Keep the public Git tree and the website handbook aligned. The maintainer controls publication. No new administrative checkpoint is needed for a documentation update.
