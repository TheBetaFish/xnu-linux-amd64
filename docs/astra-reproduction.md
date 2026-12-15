# Reconstructing Astra, from a clean clone to the last ISO

This is the route from the public XNU sources to the last experimental R112 Astra 1 media. It is not a release or a promise that the original machine can already be replaced by a single build command. Keep all output in new directories. Never use an old object, generated header or media file simply because it has the expected name.

## 1. Start from the public source

Use Linux with Git, Python 3.11+, Bash, GNU patch, GCC with sanitizer support, GNU binutils, Perl, make, and the OpenSSL and zlib development headers.

```sh
git clone https://github.com/mikorist/xnulinux-x86_64.git
cd xnulinux-x86_64
git rev-parse HEAD
git status --short
cd targets/monterey/astra
python3 -IB check-clone.py
```

This is the tested offline starting point. It checks source layout, hashes, historical inputs, object comparison metadata, boot assets and host models. It needs neither root privilege nor the original lab disk. Intentional refusal messages in the diagnostic model are expected. Look for the final host check pass, not merely a successful Git clone. The checks do not start a guest or generate a complete kernel.

[STAGES.md](../targets/monterey/astra/STAGES.md) describes the expected results. [FILES.md](../targets/monterey/astra/FILES.md) tells you what every recipe does.

## 2. Select the historical kernel you intend to reproduce

From the Astra directory, choose an unused output path.

```sh
python3 -IB restore.py --out "$HOME/astra-src"
python3 -IB build.py --tree "$HOME/astra-src" --check
python3 -IB bootstrap/kernels/catalog.py --tree "$HOME/astra-src" --changes
python3 -IB bootstrap/kernels/catalog.py --tree "$HOME/astra-src" --profile hfs --out "$HOME/astra-hfs"
```

Read slots.tsv in the exported profile. Earlier profiles include standalone, hosted, fusion, optimized and sidt. The current HFS profile follows SIDT and uses 1,118 ordered link inputs. The pristine open sources are separate from project changes. For the compiler, use the pinned [Clang builder and builtin check](../targets/monterey/astra/tools). The compiler and SDK environment must be reconstructed; arbitrary current compilers are not exact substitutes.

Run the following only with the matching compiler directory available in LLVM_BIN.

```sh
python3 -IB verify-deps.py --tree "$HOME/astra-src" --compiler-bin "$LLVM_BIN"
python3 -IB link.py --check
```

The dependency scan covers 1,115 eligible units. Slots 946 through 948 are held because the two IIG header candidates lack independent provenance. Preserve these holds. The link plan is not a successful clean-source link. Use [the original ordered link data](../targets/monterey/astra/link/ld64.json) and [the binding and regeneration recipes](../targets/monterey/astra/binding) after resolving the missing inputs.

## 3. Start from the correct Linux baseline

The original stock amd64 Linux was downloaded from MX AHS, not built from scratch. The image and header packages use version 7.3-7mx25ahs and release 7.3.5-2-liquorix-amd64. [Exact original URLs, sizes and hashes](../targets/monterey/astra/bootstrap/liquorix/packages.json).

```sh
python3 -IB bootstrap/liquorix/verify.py
```

That prints both package URLs. Download the exact packages to a new local directory and verify the original package contents using bootstrap/liquorix/verify.py --packages with that directory as its argument. Authenticate the distribution metadata separately. Do not install the development kernel on your running host merely to inspect it.

The later Fusion image has the matching FKI built into Linux. Reconstruct the [pinned Linux source and overlay](../targets/monterey/astra/linux-overlay), [Linux config](../targets/monterey/astra/linux-base.config), [FKI history and replay](../targets/monterey/astra/bootstrap/fki-history/README.md). The downloaded stock image and the later FKI image are different things.

## 4. Produce and verify one matched pair

Use the source-built XNU, its map, ordered objects, and the actual build environment to regenerate the loader and FKI identities. See [binding](../targets/monterey/astra/binding), [loader](../targets/monterey/astra/loader), [module recipe](../targets/monterey/astra/fusion/recipes/astra-xnu-module.sh) and [the owner HFS templates](../targets/monterey/astra/bootstrap/owner-templates/hfs-review). Check the module imports, versions, kernel identity, vector/header bounds and all admission tests. Do not transplant generated headers across builds.

The saved owner incremental workflow first linked HFS slot 1065, then built the xnu module and relinked the embedded FKI. It subsequently applied the failure-only MAPS diagnostic to the FKI worker and relinked it again. The original recipe order was owner-hfs.sh --kernel, owner-pair.sh --pair, owner-fki-maps.sh --check, owner-fki-maps.sh --relink. These exact historical entry points are preserved as .in files in [bootstrap/owner-templates](../targets/monterey/astra/bootstrap/owner-templates). They contain unresolved local selectors and require prior Kbuild output, pinned receipts and generated inputs. They are not shell scripts ready to launch from this clone.

## 5. Restore the GRUB and Linux runtime parent

The first public development terminal uses the project-owned Darwin PID 1, not Apple's launchd. [Bootstrap guide](../targets/monterey/astra/bootstrap/README.md) walks through the standalone HFS+ root, first terminal, reader, parity and Fusion parent. The [first terminal packer](../targets/monterey/astra/bootstrap/media/terminal/boot/pack.py) builds newc archives from explicit inputs. The [later Fusion packer](../targets/monterey/astra/bootstrap/media/fusion/boot/pack.py) works against verified previous media. Reconstruct that parent from source, checking runtime members and hashes. The original private parent terminal ISO is not in the clone.

Inspect the [reader, COW and display source](../targets/monterey/astra/host) and run the public display verification.

```sh
python3 -IB display.py
```

A matching host reader and framebuffer component do not prove an active guest graphical session.

## 6. Assemble the last Astra media

The last owner launcher is [maps-review/owner-monterey.sh.in](../targets/monterey/astra/bootstrap/owner-templates/maps-review/owner-monterey.sh.in). It checks prior receipts and pairs, then invokes [make-astra-media.py](../targets/monterey/astra/fusion/recipes/make-astra-media.py) with the terminal parent ISO, the matched Linux bzImage, a new media output directory, the verified module pair and the display output. The diagnostic [media.patch](../targets/monterey/astra/diagnostics/maps/media.patch) belongs to this variant. The [GRUB configuration](../targets/monterey/astra/fusion/boot/grub-recovery.cfg) defines the intended Recovery / Live menu and separates the Linux maintenance and Darwin console entries. Unqualified installation and desktop options remain disabled.

The original entry points were owner-monterey.sh --check and then --iso for assembly, or --kvm for the private development run. Those are historical local commands, not new-clone commands. Their output was a new media directory containing xnu-fusion-astra1-monterey-x86_64.iso. The verified diagnostic media identification is recorded by its paired component hashes below.

| Expected diagnostic component | SHA-256 or build ID |
| --- | --- |
| XNU 8020.140.41 | e6ef620764340d1e6e15bbbdd9e2efd088e99b2fcf73b84030e215be2988125e |
| xnu.ko | bc3aeda393d78f4d2caa3b072bca600d0af1bcf9a5101be3f73208cc96a689bf |
| Linux build ID | d6426aa9082a515db1400a66fe37dbb7bf207c03 |
| Linux bzImage | 06480e586fc2ceb83d34e020bafce1d5764b6bf51ac9a5dcd8e5f85b429d929a |

The [diagnostic input identities](../targets/monterey/astra/diagnostics/maps/inputs.json) describe this pair. The original Recovery input is separate, privately supplied Monterey 21G83. The repository contains neither that media nor proprietary Apple software. See [the distribution and external input policy](../LICENSES/README.md). No production media or installer is distributed.

## 7. What must still be recovered, and where to resume

| Missing or unqualified input | Work to do |
| --- | --- |
| IIG header provenance for three slots | Reproduce and qualify the two retained candidate texts against independent evidence. |
| Toolchain, generated inputs and complete link | Restore exact tools and ordered sources, regenerate independently and verify hashes. |
| Prior Linux Kbuild output and generated bound inputs | Reconstruct the matched FKI Linux and XNU loader from the pinned source. |
| Parent terminal ISO, runtime and media receipts | Regenerate from the saved open recipes, then verify member identities and media readback. |
| User-supplied Apple Recovery input | Separate from Git and subject to the applicable license. Not provided by the project. |
| Original Recovery GUI and installed desktop | Not achieved; runtime is blocked in FKI dispatch. |

The best Recovery run reached original launchd, reported SIP engaged and announced data protection. The newest diagnostic run stopped earlier at XNUURET1, EINVAL, sequence 51590. Earlier XNUMAPS1 ESTALE at sequence 120043 remains unresolved. See [NEXT.md](../targets/monterey/astra/NEXT.md), [EXPERIMENTS.md](../targets/monterey/astra/EXPERIMENTS.md) and [the unadmitted candidate](../targets/monterey/astra/diagnostics/uret/README.md). Keep KC and DIRECT on HOLD.

Independent contributors should save source changes, exact input identities, commands, results and the first failure in each new experiment. Do not conflate a clean source restoration with the ability to generate the last ISO. That reconstruction is a useful contribution in its own right.
