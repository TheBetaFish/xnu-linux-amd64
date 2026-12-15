# Astra R112 on Monterey x86_64

[Source map](FILES.md) · [First runtime](bootstrap/README.md) · [Driver matrix](drivers/DRIVER-MATRIX.json) · [Source requirements](README.md)

## Start with the part you can test

Use a new checkout with Python 3.11+, Git, GNU patch, Bash, GCC, GNU binutils, OpenSSL and zlib development headers. From the repository root run

```sh
cd targets/monterey/astra
python3 -IB restore.py --test
bash diagnostics/maps/test.sh
```

The first command after cd reconstructs the open source in temporary storage, checks hashes and runs host tests. The second applies the diagnostic patch to a temporary copy and tests a model. The lines for sequences 12 and 13 are intentional refusals. Look for `fails=0`. Neither command needs root, a disk image or a running guest.

To keep an editable source tree, pick an unused path outside the checkout. Run the last command only with the matching compiler from [tools](tools).

```sh
python3 -IB restore.py --out "$HOME/astra-src"
python3 -IB build.py --tree "$HOME/astra-src" --check
python3 -IB verify-deps.py --tree "$HOME/astra-src" --compiler-bin "$LLVM_BIN"
```

Expect 1,118 primary inputs, 1,932 of 1,934 distinct dependency contents and 1,115 units available for Clang dependency scanning. Slots 946 and 947 need `array-bounds.h`. Slot 948 needs `client-bounds.h`. The [two retained headers](bootstrap/iig/unqualified) match the present inventory but lack independent historical digests. Keep these slots blocked. Clang -M reads dependencies without emitting objects. Debug paths, object hashes and complete linking still need independent reproduction.

## What happens at each stage

| Stage | Where to start | What goes in and what comes out |
| --- | --- | --- |
| 1. Restore | [restore.py](restore.py), [sources.json](sources.json) | Pristine open XNU and HFS texts plus local patches and generated inputs become a working source tree. Edit a copy of the restored file. Keep the pristine base for comparison. |
| 2. Prepare | [tools](tools), [cookbook](cookbook), [compile](compile) | Tool pins, generator recipes, headers and flags describe each translation unit. Historical 1,114-slot recipes need their old manifests. Use the 1,118-slot plan for R112. |
| 3. Build XNU | [build.py](build.py), [link.py](link.py), [drivers](drivers) | A selected unit produces one object to check against its recorded digest. The ordered file list, symbols and ld64 are needed for the shared Mach-O kernel and map. The link check reads the plan only. |
| 4. Bind | [binding](binding), [loader](loader), [linux-overlay](linux-overlay) | Match the XNU image and loader to the FKI built into Liquorix. Generate the vector and BSP identity headers and loader inputs for the same image. A new image needs new binding checks. |
| 5. Assemble the host | [host](host), [display.py](display.py), [fusion](fusion) | Check nine mailbox sources, build the reader with its receipt, then verify the module, host services and initramfs. The old owner scripts still require local inputs. |
| 6. Start Recovery | [GRUB](fusion/boot/grub-recovery.cfg), [init](fusion/boot/init), [controller](fusion/controller) | GRUB loads Linux, init prepares the platform, the reader supplies md0 and the XNU loader starts the shared kernel. Supply 21G83 privately. The project contains no Apple Recovery image. |
| 7. Continue | [MAPS](diagnostics/maps), [FKI worker](linux-overlay/drivers/fki/x86_64/exec/cpu.c) | Compare the first refusal with the matching run. Fix the confirmed cause before evaluating the graphical session. |

## Handoff for 15 December 2026

Latest diagnostic boot: original launchd and SIP observed, then XNUURET1 dispatch rejected sequence 51590 with -22. No MAPS diagnostic refusal was emitted. See [NEXT.md](NEXT.md) and [the separate candidate](diagnostics/uret/README.md) before selecting any new build. The earlier best run follows.

The HFS-corrected kernel reached the original Apple launchd on the mounted macOS Base System. SIP was engaged. After mount-phase-1, launchd announced data-protection. The first confirmed stop was XNUMAPS1 at dispatch, sequence 120043, error -116 (ESTALE). The announcement alone does not identify the failing process. The Linux maintenance console is the fallback.

Use the diagnostic patch separately from the last booted code. The owner relink reused 2,410 of 2,411 Linux members and rebuilt the FKI worker. Compare the new owner boot against the following identities.

| Component | Identity |
| --- | --- |
| Earlier HFS Linux build ID | `475acb69745d9d1af3898fa96549e66b236560f8` |
| Diagnostic Linux build ID | `d6426aa9082a515db1400a66fe37dbb7bf207c03` |
| XNU 8020.140.41 SHA-256 | `e6ef620764340d1e6e15bbbdd9e2efd088e99b2fcf73b84030e215be2988125e` |
| xnu.ko SHA-256 | `bc3aeda393d78f4d2caa3b072bca600d0af1bcf9a5101be3f73208cc96a689bf` |

For -116, `called=0 gen_ok=0` isolates the direct generation mismatch. With `called=1`, follow the switch into [commit_kernel_view](linux-overlay/arch/x86/mm/xnufusion_mm.c) and [fki_interval_replace_view](linux-overlay/arch/x86/kernel/fki_interval.c). An open window on another stack is a clue. The service sample is taken after rejection. Neither field establishes which predicate fired first. Check the restored XNU files osfmk/i386/pcb.c (662) and osfmk/x86_64/pmap.c (667). Keep all guards, ABI 9, signatures and protections enabled. KC and DIRECT remain on hold.

## What users should eventually see

The USB menu offers Recovery first, disk installation, the Darwin framebuffer console, installation continuation, installed desktop, Linux maintenance and advanced information. Read the menu labels before testing. Disabled entries remain unavailable. The next milestone is a working WindowServer and Recovery Springboard with keyboard, mouse, Terminal, Disk Utility, networking and clean restart. Installation and automatic desktop boot without USB follow that milestone. Keep development tests out of the normal boot path.

Start driver work with the [x86_64 port](https://github.com/surprizeattackxx-dotcom/xnulinux/tree/7cff022c3f1f14e231214bf7513c219403a3d500), then compare [AFK-surf/xnulinux](https://github.com/AFK-surf/xnulinux/tree/ed27e1a3907a7bb51bc2d2b5b395724fb64ec222) and [Beringia](https://github.com/cxgreat2014/Beringia/tree/7ee545325480b66887e5e18ae73a4df5eac85eee). Check the actual Monterey consumer before importing a change.


## Check the whole source package

Run `python3 -IB check-clone.py` here on Linux with the tools listed above plus Perl, make-compatible shell utilities and the GCC sanitizer runtimes. Add `--ready` for the longer simulated deadline test. Add `--compiler-bin "$LLVM_BIN"` only if the exact compiler is available. To inspect the generated symbol data separately use `python3 -IB link/symbolsets.py "$HOME/astra-symbols"` with a new destination. The result should contain 6,025 exports, 101 aliases and nine symbol sets. Both the binary plist and the text aliases are checked against the original recipe.

[The run history](EXPERIMENTS.md) separates work done on the original machine from tests you can repeat locally. The Linux tree needs the pinned zen-kernel revision and the toolchain described in the recipes. The captured 1,114-slot manifests record historical virtual paths. They do not provide the missing objects, compilers, old Kbuild output or previous boot medium. Use [regenerate.py](binding/regenerate.py) with the matching kernel, map, ordered objects, assembly constants and layout. The four pre-SIDT parent headers are identified in [required-generated.json](binding/required-generated.json). The HFS profile has separate pins. A stale header cannot be recycled.

The [owner examples](bootstrap/owner-templates) describe the sequence HFS, module, incremental FKI and media. They contain unresolved host and run selectors and historical pins. They cannot be executed from a clean checkout. The diagnostic changes in [media.patch](diagnostics/maps/media.patch) and [maps-reason.patch](diagnostics/maps/maps-reason.patch) are separate from the last booted baseline. A deployment still needs the original owner inputs and independent review of the pair. Do not supply placeholders or copy someone else's device identity.

## Select a previous kernel

Start with [the source history](HISTORY.md). It connects the original MX packages, standalone GRUB session, Fusion terminal and Recovery to their own source trees. For a short handoff, read [the next experiment](NEXT.md).
