# Kernel Collection investigations (HOLD)

The source-built Monterey kernel is XNU 8020.140.41. The verified owner Recovery 12.5.1 build 21G83 has XNU 8020.141.5. The December 14 R112 static review decoded 377,660 BootKC and 276,912 BaseSystemKC fixups. It compared 454,286 named external kernel references and 195,843 decoded direct branches with matching external names. No missing external name occurred in those comparisons. Eight segment placements failed the layout check, including an 872,448-byte deficit in the Apple DATA slot. The 1 MiB FKI staging area is an ABI 9 contract, not spare capacity.

These counts do not prove binary ABI equivalence, calling convention equivalence, object layout or startup compatibility. Neither 21G83 nor the proposed version-aligned 21G72 is admitted for collection integration. The actual 21G72 donor was not verified. Keep collection execution and DIRECT on hold. The md0 route uses the verified owner root without importing a KC.

## Read-only source archive

The [historical](historical) directory preserves the project-authored inspection programs, native decoder and original shell recipes. No collection, Apple executable, data dump, private receipt or compiled decoder is included. The scripts retain historical virtual paths and expected identities. They are not a portable command to build or load an Apple collection.

| File | Purpose |
| --- | --- |
| inventory.py, recovery-compatibility.py | Inspect owner-supplied signed Recovery metadata and the kernel/fileset structure. |
| chains.py | Classify format 11 chained fixups and compare external symbol names. |
| branches.c, branches.py, compile-branches.sh | Compile the pinned Capstone decoder and test marker classification, then inspect direct branches. |
| r112-branches-review.py | Compare direct references with the R112 source-built kernel as well as the earlier kernel. |
| layout.py | Compare actual segment geometry and available collection slots. |
| kcselect.py | Select the source-built kernel profile and refuse unsupported collection admission. |
| build.sh, read-payload.c | Historical host payload parser build with pinned loader inputs. |
| integrated.sh, tests.py | Historical comparison and negative admission checks. |
| source-pins.txt, targets.txt | Original expected source hashes and requested bundle identifiers. |

Reconstruct the read-only investigation layout from the original source records before running a historical test. It requires the exact local 21G83 media, verified chunklist, source-built kernel(s), matching loader source, parser tools, Capstone library and prior receipt files. The original reference parsers are in [the pinned x86_64 port](https://github.com/surprizeattackxx-dotcom/xnulinux/tree/7cff022c3f1f14e231214bf7513c219403a3d500/tools/x86). Read kcbuild.py, kcpageable.py, kcpatch.py, kcrebind.py and kc-relink.sh there, and compare AFK's [pinned revision](https://github.com/AFK-surf/xnulinux/tree/ed27e1a3907a7bb51bc2d2b5b395724fb64ec222). The historical source digest pins take precedence over an unverified current checkout. Do not copy upstream's protection-changing settings. Prefer exact compatible original Apple families only after the original hold conditions have been satisfied. Do not redistribute Apple media or collections.

The historical tools have been preserved and syntax-checked for this source snapshot. The original private KC comparison is not rerun by the offline source check.
