# From the first Darwin terminal to Monterey Recovery

Use the commands below from `targets/monterey/astra`. Keep the output directories outside the checkout. All object counts refer to ordered linker inputs. A hash in a report identifies an original result. It does not guarantee that a new computer can produce it yet.

The [first 25 experimental kernels](bootstrap/early/README.md) have an ordered object inventory and 132 later input records. For image 1, 950 of 993 object digests match a preserved slot. The first 43 unmatched objects and their historical commands still require provenance work. See also the [checkpoint map](cookbook/CHECKPOINT-MAP.json) for source changes whose exact introduction may be unknown.

## Pick a working point

| Step | Open these files | What the owner observed |
| --- | --- | --- |
| GRUB to XNU | [Standalone report](../../../research/2026-12/dp361-interim/reports/2026-12-12-darwin-terminal-and-two-window-desktop.md), [console](bootstrap/console), [wm1 builder](bootstrap/console/graphics/wm1/build.py), [historical recipes](cookbook) | GRUB loaded the standalone kernel and HFS+ ramdisk. The project session program ran as PID 1. The framebuffer terminal and the two-window demonstration belong to this stage. |
| Hosted work | [Shared kernel report](../../../research/2026-12/dp361-interim/reports/2026-12-10-first-complete-shared-monterey-build.md), [hosted slot changes](bootstrap/kernels/hosted.json) | The earlier 1,119-input comparison includes XnuProvider. Use it to study the shared kernel. The later Fusion link uses a different file list. |
| GRUB to Linux, FKI, XNU and a Darwin terminal | [First R112 report](../../../research/2026-12/dp361-interim/reports/2026-12-14-fusion-first-darwin-terminal-r112.md), [Linux overlay](linux-overlay), [loader](loader), [runtime packer](bootstrap/media/terminal/boot/pack.py) | Linux owned the machine. FKI entered XNU. The terminal ran inside Darwin using the project root. The standalone profile changed in 42 slots and gained four more. |
| Faster terminal | [Optimized R112 report](../../../research/2026-12/dp361-interim/reports/2026-12-14-fusion-optimized-terminal-r112.md), [controller](bootstrap/parent/controller/terminal.py), [parent inventory](bootstrap/parent/README.md) | Slots 26, 893, 960, 962, 978 and 1117 changed. An Intel KVM run reached the prompt at 12.448396 seconds. That time belongs to the development terminal. |
| Recovery, SIDT | [Sources](xnu.patch), [module and media templates](bootstrap/owner-templates), [reader](host/service) | The trap change is slot 723. The module and embedded Linux identity must both match the kernel. A previous pair was rejected before XNU entered. |
| Recovery, HFS+ | [HFS change](hfs.patch), [session](host/session), [stage guide](STAGES.md) | Slot 1065 changed. BaseSystem mounted as md0 with copy-on-write. Original Apple launchd reported SIP engaged and ran the mount phase. FKI rejected XNUMAPS1 after the data-protection announcement. |
| Latest MAPS diagnostic boot | [MAPS source](diagnostics/maps), [experiment handoff](EXPERIMENTS.md) | Original launchd and SIP observed; XNUURET1 rejected dispatch with EINVAL. |
| Next experiment | [URET candidate](diagnostics/uret/README.md), [KC inspection](diagnostics/kc/README.md) | Candidate patch syntax only. KC remains HOLD. |

See [the GRUB and screen guide](bootstrap/console/README.md) for the transition from serial output to the framebuffer and [the FKI history](bootstrap/fki-history/README.md) for the 20 Linux and loader stages. Run `python3 -IB bootstrap/fki-history/replay.py --stage Visv5leu --out "$HOME/astra-terminal-source"` to recover the first terminal checkpoint from the checked-in baseline.

## Export the sources behind a report

```sh
python3 -IB check-clone.py
python3 -IB restore.py --out "$HOME/astra-src"
python3 -IB bootstrap/kernels/catalog.py --tree "$HOME/astra-src" --changes
python3 -IB bootstrap/kernels/catalog.py --tree "$HOME/astra-src" --profile standalone --out "$HOME/astra-standalone"
```

Replace `standalone` with `hosted`, `fusion`, `optimized`, `sidt` or `hfs` and choose a different output directory. Open `slots.tsv` there. Each row gives the slot, exported path, input location, source digest, historical object digest, recipe reference and hold status. Exported directories contain translation units for comparison. The full patched tree, headers and tools remain separate. Keep historical exports out of the current build directory.

[profiles.json](bootstrap/kernels/profiles.json) preserves each kernel SHA-256, ordered object digest, normalized ld64 arguments and exceptions to the current source list. [The catalog](bootstrap/kernels/catalog.py) checks the older seven recipe groups against the original 1,114 object identities. `tree/` means a restored input. `repo/` means a path under this directory. The generated comments in slots 842 through 844 and the machine name in the hosted XnuProvider comment have been normalized. The original digests remain recorded. A historical variant without a portable recipe needs the original include and compile context before a rebuild can be claimed.

## Recover every recorded standalone dependency

Run `python3 -IB bootstrap/kernels/inputs.py --tree "$HOME/astra-src" --out "$HOME/astra-cookbook"`. Open `inputs.tsv` to look up a dependency by index or recorded name. The script resolves all 7,567 references to 3,037 unique contents by SHA-256. For three generated syscall files it restores the original virtual build-directory comment in memory before hashing. Two candidate files go to a separate hold directory. The index is for review. It never approves them for a kernel link.

The [historical cookbook](cookbook) includes the staged recipes, per-file patches, generator plans and original [link arguments](cookbook/link.command.json). The virtual `/workspace` paths describe the recorded environment. Six generator records replace a local machine label or build directory component. Some historical scripts also refer to omitted result files. Use [the dependency inventory](cookbook/BUILD-DEPENDENCIES.json) and the portable scripts above for offline checking. An older generator's instruction to load a receipt is a prerequisite for that generator. Do not fabricate receipts or run the historical full build as a smoke test.

## Get the matching Linux input

The stock baseline was downloaded from the MX AHS pool. It was the amd64 `linux-liquorix` package version `7.3-7mx25ahs`, release `7.3.5-2-liquorix-amd64`. Keep both [image and header package records](bootstrap/liquorix/packages.json). Each includes the original URL, byte count and SHA-256. A mirror or local archive must provide the same bytes. The original comparison used local APT index data. Authenticate package metadata separately through the distribution.

```sh
dest=$(mktemp -d)
python3 -IB bootstrap/liquorix/verify.py > "$dest/urls"
while IFS= read -r url; do
    curl --fail --location --proto '=https' --proto-redir '=https' --output "$dest/${url##*/}" "$url" || exit 1
done < "$dest/urls"
python3 -IB bootstrap/liquorix/verify.py --packages "$dest"
```

The verifier checks both files, package names, versions, architecture, the kernel image, both configurations, System.map and Module.symvers. It streams the archives without installing packages. Availability of the historical URLs can change.

The hosted module was checked against the matching header target. The later Fusion path needs the built-in FKI provider. See [Liquorix packaging 7.3-7](https://github.com/damentz/liquorix-package/tree/a8806eb13b81acf23196ae2f097f1d9bb43b2266), [zen-kernel v7.3.5-lqx2](https://github.com/zen-kernel/zen-kernel/tree/093781a37fe2de7f455949068c46dfa4105c9222), [base configuration](linux-base.config), [resolved reference](linux.config) and [composition recipe](fusion/recipes/compose-astra-source.sh). Preserve the original build. The latest diagnostic reused 2,410 of 2,411 members and recompiled the FKI worker. A fresh machine needs the matching source, tools and Kbuild outputs before the incremental recipe can run. The stock image cannot substitute for the paired Fusion image.

## Reproduce a component

Set `LLVM_BIN` to the directory with the pinned XNU Clang. The tool hashes are in [tools.json](compile/tools.json). Use the toolchain [build script](tools/build-xnu-clang-x86_64.sh) and [builtin check](tools/verify-xnu-clang-builtins.sh) as references. The exact original tools are external.

```sh
python3 -IB build.py --tree "$HOME/astra-src" --check
python3 -IB build.py --tree "$HOME/astra-src" --compiler-bin "$LLVM_BIN" --slot 723 --output "$HOME/astra-723"
python3 -IB verify-deps.py --tree "$HOME/astra-src" --compiler-bin "$LLVM_BIN"
python3 -IB bootstrap/iig/verify-fixtures.py --tree "$HOME/astra-src" --compiler-bin "$LLVM_BIN"
python3 -IB bootstrap/parent/check.py --list-external
python3 -IB bootstrap/parent/ipc/replay.py --clang /usr/bin/clang-19
```

The slot command emits one checked object. The dependency scan asks Clang which files it actually reads. The IIG tests exercise the two candidate headers with the original fixture sources. Both candidates remain held for slots 946 through 948. A fixture pass alone cannot establish historical provenance. The parent check verifies the GRUB source, stamps the controller and init in memory, checks the 90-member runtime manifest and checks all 219 IPC input paths. The optional Clang 19 command recompiles six IPC units in temporary storage and compares their dependency contents and object hashes.

## Regenerate matching private headers

Only use a trusted local link directory with its kernel, map, ordered file list, verified objects and associated assembly inputs. The two profiles below refer to the optimized pre-SIDT kernel and the HFS-corrected kernel respectively. Use a new, private directory outside Git.

```sh
python3 -IB binding/regenerate.py --profile parent --tree "$HOME/astra-src" --link "$PARENT_LINK" --out "$HOME/parent-headers"
python3 -IB binding/regenerate.py --profile hfs --tree "$HOME/astra-src" --link "$HFS_LINK" --out "$HOME/hfs-headers"
```

The generator verifies 1,118 objects, 52 ABI fields, 69 executable spans and 66 fixups. Its four outputs belong to the exact kernel and loader pair. Do not commit generated headers or feed stale outputs to a new build.

## Finish Recovery before the installed desktop

Keep the owner-supplied 21G83 image private. Capture the first rejection from the pending diagnostic and fix the demonstrated cause without weakening memory ownership, ABI, UUID or signature checks. Keep KC and DIRECT on hold. The next end-to-end test needs original launchd to finish startup, then WindowServer and Recovery Springboard, keyboard, mouse, Terminal, Disk Utility, networking and clean restart. Only then qualify installation, continuation and automatic desktop boot from SSD or NVMe. Keep test commands and interactive GRUB editing out of the normal menu.
