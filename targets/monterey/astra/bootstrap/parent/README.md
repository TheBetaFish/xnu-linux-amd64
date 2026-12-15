# Terminal parent of the Astra development image

From the Astra directory run `python3 -IB bootstrap/parent/check.py --list-external`. The check reads the checkout only. It verifies the parent's GRUB source, stamps the development controller and Linux init in memory, and checks their SHA-256 digests against the unchanged Astra packager. These older sources are distinct from the current Recovery controller.

## Runtime

The earlier packer in ../media/fusion/boot/pack.py defines the newc format. The waits stage changed exactly three member digests in runtime-inputs.json. Two come from terminal.py and the existing fusion/controller/console.py. The third is the recorded digest of the old b841a020 kernel. The resulting 90-member manifest must hash to 341c59a9. No kernel bytes are present in this test.

The owner build also needs the six application inputs, the exact BusyBox, insmod, Python 3.13 runtime and libraries, gen_init_cpio, microcode and the matching owner module, identities and Linux image. Use ../reader/rootd.c and host/service/eight.c with the reader build flags. The md0.so inputs are in host/session and the compile command is in ../controller-next/build.sh.

The original runtime rewrite retained newc order, inodes, modes, device numbers and the old trailer padding. It then padded to a 512-byte boundary and used gzip level 3 with mtime zero. Rebuilding a file list alone cannot establish those archive bytes or the original ISO digest. Keep the parent checks in fusion/recipes/make-astra-media.py in force.

## Darwin console IPC

The wm1 console link takes six objects from the end of ipc/link.command.json. ipc/inputs.json records each compile recipe, primary file and dependency. The file field points to equivalent bytes inside the Astra checkout. A null value identifies a required external input by digest. @ROOT@ identifies the historical build root and @CLANG19@ identifies Clang 19 builtin headers. The verifier reverses these substitutions when checking the original command hashes. Do not run the command records directly. The development console has its own session program. The Apple Recovery system remains a separate local input.

ipc/ipc.c is the project IPC fixture. Four source units come from upstream/xnu. The remaining unit and related headers retain their notices from [libplatform](https://github.com/apple-oss-distributions/libplatform/tree/5aa14932bb35b701c64bf7cab9dd26bae741b0fe) and [libpthread](https://github.com/apple-oss-distributions/libpthread/tree/cf9e1c7e611440e511af230905be2cfefc5c6121). No SDK or prebuilt object is included.

## Staging the six IPC units

From Astra run `python3 -IB bootstrap/parent/ipc/stage.py` for an offline audit. Add `--out NEW_DIR` to create a source tree only after all 219 identities match. The output retains the literal @ROOT@ and @CLANG19@ directories. Keep local input and output trees outside the repository. No command records are executed.

The checkout now supplies all 219 inputs. Use python3 -IB bootstrap/parent/ipc/replay.py to check the public Git blob identities and the exported headers. Add --clang /usr/bin/clang-19 to recompile all six units in temporary storage and check the resulting objects. The original toolchain remains external. The release source references are [Libc](https://github.com/apple-oss-distributions/Libc/tree/dbde50970329ace8793fca2b63d708d280c33d88) and [libmalloc](https://github.com/apple-oss-distributions/libmalloc/tree/941b0cda8249b4f87e2e0190006a6c6f79f12967). Some historical exports applied source transformations. A raw checkout alone does not establish the expected hashes.

### Source notices

ipc/origins.json maps the 19 additional headers to their project records. MIT applies to the private availability adapter. Five public XNU MIG outputs derive from the DP060 and DP061 generation runs. The POSIX and symbol alias headers came from the CP705 public source generators. XNULINUX adapted availability declarations in CP711, CP720 and CP723 using the Monterey [AvailabilityVersions](https://github.com/apple-oss-distributions/AvailabilityVersions/tree/8bd3774e67032d7a75a53df46664b4231829976e) release. The CP708 target header comes from PureDarwin b3b4b281. The six integer type declarations are the Apple public source headers retained in the CP715 source dependency record. Original notices remain in the files. See [Apple Public Source License](../../upstream/xnu/APPLE_LICENSE). These individual source dependencies do not include an installed SDK or establish runtime or release qualification.

[The public input ledger](ipc/public.json) records seven Libc and libmalloc headers and two LLVM compiler headers. Five are exact upstream files. For the four historical Libc exports, omit_lines records one-based inclusive line ranges removed from the public original. The replay checks the result byte for byte. The raw sources and their license texts remain under ipc/public. The [Clang headers](https://github.com/llvm/llvm-project/tree/llvmorg-19.1.7/clang/lib/Headers) are from LLVM 19.1.7.
