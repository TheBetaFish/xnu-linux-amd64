# Reproduction and evidence index

For the December 15 source snapshot, start with [Astra source history](../targets/monterey/astra/HISTORY.md), [stage guide](../targets/monterey/astra/STAGES.md) and [source file index](../targets/monterey/astra/FILES.md). The fresh-checkout tests validate open inputs and component models; they do not build a bootable ISO. The original Apple root and remaining local artifacts are not supplied.

For the selected common kernel, the integrator reproduced the final link from one rebuilt resident HFS object and 1,117 checked inputs. The public repository contains the reviewed result and scoped runnable tests. The full private build tree is outside that public set. [December 11 shared Monterey component verification](../research/2026-12/dp361-interim/reports/2026-12-11-shared-monterey-component-verification.md) · [Public tests](../tests/README.md)

| Experiment | Required evidence |
| --- | --- |
| Toolchain | Exact pins, patch provenance, compiler probe and output object |
| Strict link | Ordered input hashes, linker command, executable header and undefined-symbol result |
| Root mount | Matching kernel, loader, RAM disk, boot plan and replay assertions |
| Named file read | Matching kernel and owned fixture, lookup/read result and disk integrity comparison |

See [selected evidence manifest](../research/2026-11/evidence-manifest.md).

Do not publish raw register traces or entropy-bearing logs without review. Export minimal reviewed evidence and license-compatible reproduction scripts instead. Historical result hashes identify artifacts; they are not a replacement for the artifacts or build procedures.

A reproduction run must use its own output directory and independently check both verifier outcome and actual guest boundary.

## Retained reproduction evidence through CP612

CP602: matching unstripped 1,114-input kernel, ordered input manifest, loader and fixture across Intel/Ryzen; six strict Broadwell TCG UP passes. CP605-610 verify patch lineage, dependency identity and generated-header closure. All 44 generated dependencies match recorded generation outputs; 27 inherited candidate-local headers match the direct predecessor. Clean full-source generation and public replay remain open. The [CP599-612 report](../research/2026-11/hosted/commpage-reproduction-599-612.md) records candidate identifiers. The [history audit](../research/2026-11/history/engineering-history-through-612.md) distinguishes 371 verified primary evidence hashes from older entries using other formats.

## CP621 follow-up

The exact CP602 relink with three regenerated and 1,111 retained inputs is not a clean full-source build. Four independent observer-free smoke launches did not yield a validated completion signal. Keep this HOLD distinct from the six earlier observed Intel standalone passes. See [CP613-620](../research/2026-11/checkpoint-613-620.md) and [CP621](../research/2026-11/checkpoint-621.md).

## CP629 retained artifact boundary

CP627 ordinary Intel-model owned PID 1 completion passes on both hosts with identical kernel, root, loader and initrd. CP629 validates their identity via the Monterey descriptor. HFS was transferred, not independently regenerated on Ryzen. Clean-source and complete public replay remain HOLD. Tahoe uses separate future source/build/runtime qualification. See [CP627](../research/2026-11/checkpoint-627.md) and [CP629](../research/2026-11/checkpoint-629.md).

<a id="retained-input-boundary-through-dp236"></a>

<a id="retained-input-boundary-through-dp256"></a>

<a id="retained-input-boundary-through-dp316"></a>

## Retained-input boundary through DP356

CP639 establishes exact dual-host relink with 28 regenerated and 1,086 retained inputs, not full clean-source reproduction. CP637 shows reproducibility within each GCC environment but different cross-environment binaries for the public C test; CP638 reproduces a self-contained private source package. Distribution still requires attribution, common pinned binary reproduction and separate approval. See [CP639](../research/2026-11/checkpoint-639.md) and [distribution plan](maintainers/distribution-plan.md).

CP700 reproduces the exact CP602 executable with 95 regenerated and 1,019 retained inputs. CP745-747 establish scoped dual-host compiler and Blocks compile/link regressions; CP754 reaches 249 staged SDK headers. CP755 reproduces an instrumented object from one shared preprocessed input and passes 229 native checks per host; independent preprocessing and final binaries still differ. No complete common native build or source-only kernel replay is established. See [CP643-755 research update](../research/2026-11/updates-643-755/README.md).

[Complete chronology and input identities](../research/README.md)
