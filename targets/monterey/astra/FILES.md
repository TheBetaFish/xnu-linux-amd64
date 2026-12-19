# Finding a file in Astra

[Stage guide](STAGES.md) · [Results](EXPERIMENTS.md)

Run these from this directory. A query shows the path, stage, role and any recorded primary or header slots. A range such as 20-25 includes both endpoints. The TSV is for local searching. Store it outside the checkout.

```sh
python3 -IB source-map.py exec/cpu.c
python3 -IB source-map.py osfmk/x86_64/pmap.c
python3 -IB source-map.py hfs_catalog.c
python3 -IB source-map.py --all > "$HOME/astra-files.tsv"
```

A primary path under upstream is the pristine source. The patched file is under the restored tree without the upstream prefix. Use sources.json to check its expected digest. A header can serve many slots. A path in the inventory does not prove it was linked.

## Scripts and integration points

Only the host checks in the stage guide are clean-checkout commands. Earlier recipes use their own working directories and captured inputs. The table lists roles, not an instruction to run every program. For the original upstream trees use the filename search above.

## 01 Origins

| File | Purpose and result |
| --- | --- |
| [bootstrap/console/check.py](bootstrap/console/check.py) | Compare standalone GRUB, the historical root inventories and the current Astra menu. |
| [bootstrap/console/display/build.sh](bootstrap/console/display/build.sh) | Earlier runtime or test fixture. Follow the bootstrap guide for its original inputs and outputs. |
| [bootstrap/console/display/display.c](bootstrap/console/display/display.c) | Earlier runtime or test fixture. Follow the bootstrap guide for its original inputs and outputs. |
| [bootstrap/console/display/fbterm.c](bootstrap/console/display/fbterm.c) | Earlier runtime or test fixture. Follow the bootstrap guide for its original inputs and outputs. |
| [bootstrap/console/display/main.c](bootstrap/console/display/main.c) | Start the host reader service with its chosen device backend. |
| [bootstrap/console/display/test.sh](bootstrap/console/display/test.sh) | Earlier runtime or test fixture. Follow the bootstrap guide for its original inputs and outputs. |
| [bootstrap/console/display/tests.c](bootstrap/console/display/tests.c) | Earlier runtime or test fixture. Follow the bootstrap guide for its original inputs and outputs. |
| [bootstrap/console/executable-root/init.S](bootstrap/console/executable-root/init.S) | Early standalone PID 1 entry and Mach IPC exercise. |
| [bootstrap/console/executable-root/iso-tree/boot/grub/grub.cfg](bootstrap/console/executable-root/iso-tree/boot/grub/grub.cfg) | Development menu template for the existing platform. |
| [bootstrap/console/executable-root/run-models.py](bootstrap/console/executable-root/run-models.py) | Earlier runtime or test fixture. Follow the bootstrap guide for its original inputs and outputs. |
| [bootstrap/console/executable-root/sign.py](bootstrap/console/executable-root/sign.py) | Process the historical console executable and emit its local signing data. |
| [bootstrap/console/executable-root/verify.py](bootstrap/console/executable-root/verify.py) | Check the resulting historical console executable and image identities. |
| [bootstrap/console/foundation/platform-updates/grub-platform-next.cfg.in](bootstrap/console/foundation/platform-updates/grub-platform-next.cfg.in) | Earlier runtime or test fixture. Follow the bootstrap guide for its original inputs and outputs. |
| [bootstrap/console/foundation/stage/boot/grub/grub.cfg](bootstrap/console/foundation/stage/boot/grub/grub.cfg) | Development menu template for the existing platform. |
| [bootstrap/console/foundation/usb-preparation/grub-logged.cfg.in](bootstrap/console/foundation/usb-preparation/grub-logged.cfg.in) | Earlier runtime or test fixture. Follow the bootstrap guide for its original inputs and outputs. |
| [bootstrap/console/foundation/usb-preparation/grub.cfg.in](bootstrap/console/foundation/usb-preparation/grub.cfg.in) | Earlier runtime or test fixture. Follow the bootstrap guide for its original inputs and outputs. |
| [bootstrap/console/graphics/actions.py](bootstrap/console/graphics/actions.py) | Run the scripted mouse and keyboard sequence for the display test. |
| [bootstrap/console/graphics/build-desktop.py](bootstrap/console/graphics/build-desktop.py) | Assemble the 14-member development root with the desktop transports. |
| [bootstrap/console/graphics/check-live.py](bootstrap/console/graphics/check-live.py) | Earlier runtime or test fixture. Follow the bootstrap guide for its original inputs and outputs. |
| [bootstrap/console/graphics/desktop-test.py](bootstrap/console/graphics/desktop-test.py) | Drive the two-window session under a private X server and collect observations. |
| [bootstrap/console/graphics/desktop.c](bootstrap/console/graphics/desktop.c) | Earlier runtime or test fixture. Follow the bootstrap guide for its original inputs and outputs. |
| [bootstrap/console/graphics/dev1/boot.py](bootstrap/console/graphics/dev1/boot.py) | Earlier runtime or test fixture. Follow the bootstrap guide for its original inputs and outputs. |
| [bootstrap/console/graphics/dev1/build.py](bootstrap/console/graphics/dev1/build.py) | Earlier runtime or test fixture. Follow the bootstrap guide for its original inputs and outputs. |
| [bootstrap/console/graphics/files.c](bootstrap/console/graphics/files.c) | Earlier runtime or test fixture. Follow the bootstrap guide for its original inputs and outputs. |
| [bootstrap/console/graphics/host/adapter.c](bootstrap/console/graphics/host/adapter.c) | Translate console framebuffer tiles and user input for the XCB viewer. |
| [bootstrap/console/graphics/host/build.sh](bootstrap/console/graphics/host/build.sh) | Build the host viewer library using GCC, pthreads and XCB. |
| [bootstrap/console/graphics/host/check.py](bootstrap/console/graphics/host/check.py) | Earlier runtime or test fixture. Follow the bootstrap guide for its original inputs and outputs. |
| [bootstrap/console/graphics/host/decode.py](bootstrap/console/graphics/host/decode.py) | Earlier runtime or test fixture. Follow the bootstrap guide for its original inputs and outputs. |
| [bootstrap/console/graphics/host/screen.py](bootstrap/console/graphics/host/screen.py) | Earlier runtime or test fixture. Follow the bootstrap guide for its original inputs and outputs. |
| [bootstrap/console/graphics/host/verify_session.py](bootstrap/console/graphics/host/verify_session.py) | Earlier runtime or test fixture. Follow the bootstrap guide for its original inputs and outputs. |
| [bootstrap/console/graphics/interactive.sh](bootstrap/console/graphics/interactive.sh) | Earlier runtime or test fixture. Follow the bootstrap guide for its original inputs and outputs. |
| [bootstrap/console/graphics/live.py](bootstrap/console/graphics/live.py) | Open the interactive development viewer on the existing bridge. |
| [bootstrap/console/graphics/prepare.py](bootstrap/console/graphics/prepare.py) | Generate the serial display source from the framebuffer terminal and transport. |
| [bootstrap/console/graphics/test.py](bootstrap/console/graphics/test.py) | Earlier runtime or test fixture. Follow the bootstrap guide for its original inputs and outputs. |
| [bootstrap/console/graphics/transport.c](bootstrap/console/graphics/transport.c) | Earlier runtime or test fixture. Follow the bootstrap guide for its original inputs and outputs. |
| [bootstrap/console/graphics/verify-desktop.py](bootstrap/console/graphics/verify-desktop.py) | Check guest desktop captures from a recorded session. |
| [bootstrap/console/graphics/wire.py](bootstrap/console/graphics/wire.py) | Decode the serial display stream and encode input events for the guest. |
| [bootstrap/console/graphics/wm1/boot.py](bootstrap/console/graphics/wm1/boot.py) | Earlier runtime or test fixture. Follow the bootstrap guide for its original inputs and outputs. |
| [bootstrap/console/graphics/wm1/build.py](bootstrap/console/graphics/wm1/build.py) | Assemble and verify the historical Darwin framebuffer console filesystem from its original prerequisites. |
| [bootstrap/console/graphics/wm1/dsh.c](bootstrap/console/graphics/wm1/dsh.c) | Earlier runtime or test fixture. Follow the bootstrap guide for its original inputs and outputs. |
| [bootstrap/console/graphics/wm1/fbserial.c](bootstrap/console/graphics/wm1/fbserial.c) | Earlier runtime or test fixture. Follow the bootstrap guide for its original inputs and outputs. |
| [bootstrap/console/graphics/wm1/session.c](bootstrap/console/graphics/wm1/session.c) | Earlier runtime or test fixture. Follow the bootstrap guide for its original inputs and outputs. |
| [bootstrap/console/graphics/wm1/start.S](bootstrap/console/graphics/wm1/start.S) | Earlier runtime or test fixture. Follow the bootstrap guide for its original inputs and outputs. |
| [bootstrap/console/graphics/wm1/tool.c](bootstrap/console/graphics/wm1/tool.c) | Earlier runtime or test fixture. Follow the bootstrap guide for its original inputs and outputs. |
| [bootstrap/console/november/first-user-01/build-fixture.sh](bootstrap/console/november/first-user-01/build-fixture.sh) | Earlier runtime or test fixture. Follow the bootstrap guide for its original inputs and outputs. |
| [bootstrap/console/november/first-user-01/init.S](bootstrap/console/november/first-user-01/init.S) | Earlier runtime or test fixture. Follow the bootstrap guide for its original inputs and outputs. |
| [bootstrap/console/november/first-user-01/sign.py](bootstrap/console/november/first-user-01/sign.py) | Process the historical console executable and emit its local signing data. |
| [bootstrap/console/november/hfs-file-read-01/prepare-fixture.sh](bootstrap/console/november/hfs-file-read-01/prepare-fixture.sh) | Earlier runtime or test fixture. Follow the bootstrap guide for its original inputs and outputs. |
| [bootstrap/console/november/hfs-resident-sysctl-trace-01/init.S](bootstrap/console/november/hfs-resident-sysctl-trace-01/init.S) | Earlier runtime or test fixture. Follow the bootstrap guide for its original inputs and outputs. |
| [bootstrap/console/november/hfs-resident-sysctl-trace-01/sign.py](bootstrap/console/november/hfs-resident-sysctl-trace-01/sign.py) | Process the historical console executable and emit its local signing data. |
| [bootstrap/console/r112/recipes/r112-waits-owner-kvm.sh.in](bootstrap/console/r112/recipes/r112-waits-owner-kvm.sh.in) | Earlier runtime or test fixture. Follow the bootstrap guide for its original inputs and outputs. |
| [bootstrap/console/r112/recipes/r112-waits-owner-media.sh.in](bootstrap/console/r112/recipes/r112-waits-owner-media.sh.in) | Earlier runtime or test fixture. Follow the bootstrap guide for its original inputs and outputs. |
| [bootstrap/console/r112/recipes/r112-waits-owner-stage.py.in](bootstrap/console/r112/recipes/r112-waits-owner-stage.py.in) | Earlier runtime or test fixture. Follow the bootstrap guide for its original inputs and outputs. |
| [bootstrap/console/r112/recipes/r112_guard.py](bootstrap/console/r112/recipes/r112_guard.py) | Validate prerequisites shared by the R112 recipes and stop on inconsistencies. |
| [bootstrap/console/r112/recipes/r112_profile.py](bootstrap/console/r112/recipes/r112_profile.py) | Select the boot profile and stamp controller and init settings. |
| [bootstrap/console/r112/tests/bridge-test.py](bootstrap/console/r112/tests/bridge-test.py) | Earlier runtime or test fixture. Follow the bootstrap guide for its original inputs and outputs. |
| [bootstrap/console/r112/tools/receipt.py](bootstrap/console/r112/tools/receipt.py) | Earlier runtime or test fixture. Follow the bootstrap guide for its original inputs and outputs. |
| [bootstrap/console/r112/tools/tty-timeline.py](bootstrap/console/r112/tools/tty-timeline.py) | Earlier runtime or test fixture. Follow the bootstrap guide for its original inputs and outputs. |
| [bootstrap/console/r112/tools/ttybridge.py](bootstrap/console/r112/tools/ttybridge.py) | Earlier runtime or test fixture. Follow the bootstrap guide for its original inputs and outputs. |
| [bootstrap/console/standalone/grub.cfg](bootstrap/console/standalone/grub.cfg) | Load standalone XNU and its HFS+ root with the serial console enabled. |
| [bootstrap/console/tty/build.py](bootstrap/console/tty/build.py) | Add serial output and the project PTY session to the standalone development root. |
| [bootstrap/console/tty/dsh.c](bootstrap/console/tty/dsh.c) | Earlier runtime or test fixture. Follow the bootstrap guide for its original inputs and outputs. |
| [bootstrap/console/tty/interactive.sh](bootstrap/console/tty/interactive.sh) | Earlier runtime or test fixture. Follow the bootstrap guide for its original inputs and outputs. |
| [bootstrap/console/tty/run.py](bootstrap/console/tty/run.py) | Drive the standalone serial command test with an existing guest image. |
| [bootstrap/console/tty/session.c](bootstrap/console/tty/session.c) | Earlier runtime or test fixture. Follow the bootstrap guide for its original inputs and outputs. |
| [bootstrap/console/tty/start.S](bootstrap/console/tty/start.S) | Earlier runtime or test fixture. Follow the bootstrap guide for its original inputs and outputs. |
| [bootstrap/console/tty/tool.c](bootstrap/console/tty/tool.c) | Earlier runtime or test fixture. Follow the bootstrap guide for its original inputs and outputs. |
| [bootstrap/console/tty/verify.py](bootstrap/console/tty/verify.py) | Check the standalone command test results against the expected session. |
| [bootstrap/console/userspace/root_hostcall.c](bootstrap/console/userspace/root_hostcall.c) | Earlier runtime or test fixture. Follow the bootstrap guide for its original inputs and outputs. |
| [bootstrap/controller-next/build.sh](bootstrap/controller-next/build.sh) | Build the historical host controller and its support components. |
| [bootstrap/controller-next/checks.py](bootstrap/controller-next/checks.py) | Run offline binding and refusal checks with synthetic state. |
| [bootstrap/controller-next/console.patch](bootstrap/controller-next/console.patch) | Earlier runtime or test fixture. Follow the bootstrap guide for its original inputs and outputs. |
| [bootstrap/controller-next/order.py](bootstrap/controller-next/order.py) | Check foreground child supervision and exit ordering with a pipe. |
| [bootstrap/controller-next/terminal.py.in](bootstrap/controller-next/terminal.py.in) | Template for the historical foreground terminal controller. The earlier controller build supplies its platform inputs. |
| [bootstrap/early/check.py](bootstrap/early/check.py) | Check all 25 original image link orders and the 132 later primary inputs against their recorded hashes. |
| [bootstrap/early/providers/2c10c0e19dbf/hmac.c](bootstrap/early/providers/2c10c0e19dbf/hmac.c) | Earlier runtime or test fixture. Follow the bootstrap guide for its original inputs and outputs. |
| [bootstrap/early/providers/37da65feb62c/guest-kat.c](bootstrap/early/providers/37da65feb62c/guest-kat.c) | Earlier runtime or test fixture. Follow the bootstrap guide for its original inputs and outputs. |
| [bootstrap/early/providers/7325302fb4f0/dig_size.c](bootstrap/early/providers/7325302fb4f0/dig_size.c) | Earlier runtime or test fixture. Follow the bootstrap guide for its original inputs and outputs. |
| [bootstrap/early/providers/c7e25c67f05b/nist_hash_drbg.c](bootstrap/early/providers/c7e25c67f05b/nist_hash_drbg.c) | Earlier runtime or test fixture. Follow the bootstrap guide for its original inputs and outputs. |
| [bootstrap/early/providers/f2e1974ee32a/hmac_drbg.c](bootstrap/early/providers/f2e1974ee32a/hmac_drbg.c) | Earlier runtime or test fixture. Follow the bootstrap guide for its original inputs and outputs. |
| [bootstrap/fki-history/01-direct.patch](bootstrap/fki-history/01-direct.patch) | Historical FKI or loader delta. See bootstrap/fki-history/README.md for the transition and replay.py for the pinned result. |
| [bootstrap/fki-history/02-kaby.patch](bootstrap/fki-history/02-kaby.patch) | Historical FKI or loader delta. See bootstrap/fki-history/README.md for the transition and replay.py for the pinned result. |
| [bootstrap/fki-history/04-05vHgiWk.patch](bootstrap/fki-history/04-05vHgiWk.patch) | Historical FKI or loader delta. See bootstrap/fki-history/README.md for the transition and replay.py for the pinned result. |
| [bootstrap/fki-history/05-4aAdygHg.patch](bootstrap/fki-history/05-4aAdygHg.patch) | Historical FKI or loader delta. See bootstrap/fki-history/README.md for the transition and replay.py for the pinned result. |
| [bootstrap/fki-history/06-iQxHhMuU.patch](bootstrap/fki-history/06-iQxHhMuU.patch) | Historical FKI or loader delta. See bootstrap/fki-history/README.md for the transition and replay.py for the pinned result. |
| [bootstrap/fki-history/09-glgjAkKe.patch](bootstrap/fki-history/09-glgjAkKe.patch) | Historical FKI or loader delta. See bootstrap/fki-history/README.md for the transition and replay.py for the pinned result. |
| [bootstrap/fki-history/10-Og6GwoE2.patch](bootstrap/fki-history/10-Og6GwoE2.patch) | Historical FKI or loader delta. See bootstrap/fki-history/README.md for the transition and replay.py for the pinned result. |
| [bootstrap/fki-history/11-nvram.patch](bootstrap/fki-history/11-nvram.patch) | Historical FKI or loader delta. See bootstrap/fki-history/README.md for the transition and replay.py for the pinned result. |
| [bootstrap/fki-history/12-UQFNb8Sa.patch](bootstrap/fki-history/12-UQFNb8Sa.patch) | Historical FKI or loader delta. See bootstrap/fki-history/README.md for the transition and replay.py for the pinned result. |
| [bootstrap/fki-history/15-gzKWHya1.patch](bootstrap/fki-history/15-gzKWHya1.patch) | Historical FKI or loader delta. See bootstrap/fki-history/README.md for the transition and replay.py for the pinned result. |
| [bootstrap/fki-history/16-S5inon9h.patch](bootstrap/fki-history/16-S5inon9h.patch) | Historical FKI or loader delta. See bootstrap/fki-history/README.md for the transition and replay.py for the pinned result. |
| [bootstrap/fki-history/17-ecKZAjlb.patch](bootstrap/fki-history/17-ecKZAjlb.patch) | Historical FKI or loader delta. See bootstrap/fki-history/README.md for the transition and replay.py for the pinned result. |
| [bootstrap/fki-history/18-Visv5leu.patch](bootstrap/fki-history/18-Visv5leu.patch) | Historical FKI or loader delta. See bootstrap/fki-history/README.md for the transition and replay.py for the pinned result. |
| [bootstrap/fki-history/19-100UHhXH.patch](bootstrap/fki-history/19-100UHhXH.patch) | Historical FKI or loader delta. See bootstrap/fki-history/README.md for the transition and replay.py for the pinned result. |
| [bootstrap/fki-history/replay.py](bootstrap/fki-history/replay.py) | Apply the reverse deltas in temporary storage. Verify all 20 FKI source stages before exporting the chosen one. |
| [bootstrap/iig/array-families/adapt-retry.py](bootstrap/iig/array-families/adapt-retry.py) | Adapt the recorded IIG family sources with existing bounds helpers. The headers are inputs. |
| [bootstrap/iig/array-families/driver.c](bootstrap/iig/array-families/driver.c) | Run the host-side cases for IOMemoryDescriptor and IODMACommand. Historical header provenance remains open. |
| [bootstrap/iig/array-families/generate-fixture.py](bootstrap/iig/array-families/generate-fixture.py) | Generate a temporary fixture from the recorded source for IOMemoryDescriptor and IODMACommand. Historical header provenance remains open. |
| [bootstrap/iig/userclient/adapt-retry.py](bootstrap/iig/userclient/adapt-retry.py) | Adapt the recorded IIG family sources with existing bounds helpers. The headers are inputs. |
| [bootstrap/iig/userclient/driver.c](bootstrap/iig/userclient/driver.c) | Run the host-side cases for IOUserClient. Historical header provenance remains open. |
| [bootstrap/iig/userclient/generate-fixture.py](bootstrap/iig/userclient/generate-fixture.py) | Generate a temporary fixture from the recorded source for IOUserClient. Historical header provenance remains open. |
| [bootstrap/iig/verify-fixtures.py](bootstrap/iig/verify-fixtures.py) | Build and run the two recorded Clang fixture models without approving the held headers. |
| [bootstrap/kernels/catalog.py](bootstrap/kernels/catalog.py) | Check all five recorded XNU links and the Hosted comparison. Export primary inputs and slots.tsv for a selected stage. |
| [bootstrap/kernels/inputs.py](bootstrap/kernels/inputs.py) | Resolve all 7,567 original dependency references by SHA-256. Keep the two unqualified candidates in a separate hold directory. |
| [bootstrap/liquorix/verify.py](bootstrap/liquorix/verify.py) | Print the historical MX AHS URLs or verify the two downloaded packages and five members without installing them. |
| [bootstrap/media/fusion/boot/check-closure.py](bootstrap/media/fusion/boot/check-closure.py) | Verify that the recorded archive contains its required runtime dependencies. |
| [bootstrap/media/fusion/boot/grub.cfg](bootstrap/media/fusion/boot/grub.cfg) | Development menu template for the existing platform. |
| [bootstrap/media/fusion/boot/init](bootstrap/media/fusion/boot/init) | Start the platform, mount its Linux services and hand off to the selected controller. |
| [bootstrap/media/fusion/boot/pack.py](bootstrap/media/fusion/boot/pack.py) | Assemble the runtime and owner archives for this historical boot stage. |
| [bootstrap/media/iso-builder/assemble-linux-foundation.sh](bootstrap/media/iso-builder/assemble-linux-foundation.sh) | Build the historical Linux foundation staging layout from the selected platform files. |
| [bootstrap/media/iso-builder/check-fusion-inputs.py](bootstrap/media/iso-builder/check-fusion-inputs.py) | Check existing Nova assembly inputs without extracting, loading or writing them. |
| [bootstrap/media/iso-builder/fusion_inputs.py](bootstrap/media/iso-builder/fusion_inputs.py) | Pinned JSON and kernel input selection shared by the Nova packaging commands. |
| [bootstrap/media/iso-builder/pack-xnu-payload.py](bootstrap/media/iso-builder/pack-xnu-payload.py) | Emit the reviewed public XNU firmware, or an explicitly selected local developer payload. |
| [bootstrap/media/iso-builder/verify-stage.py](bootstrap/media/iso-builder/verify-stage.py) | Check the exact staging tree for an explicitly selected Nova composition. |
| [bootstrap/media/parity/boot/check-closure.py](bootstrap/media/parity/boot/check-closure.py) | Verify that the recorded archive contains its required runtime dependencies. |
| [bootstrap/media/parity/boot/grub.cfg](bootstrap/media/parity/boot/grub.cfg) | Development menu template for the existing platform. |
| [bootstrap/media/parity/boot/init](bootstrap/media/parity/boot/init) | Start the platform, mount its Linux services and hand off to the selected controller. |
| [bootstrap/media/parity/boot/pack.py](bootstrap/media/parity/boot/pack.py) | Assemble the runtime and owner archives for this historical boot stage. |
| [bootstrap/media/parity/recipes/common.py](bootstrap/media/parity/recipes/common.py) | Share input checks between the parity runtime recipes. |
| [bootstrap/media/parity/recipes/md0.py](bootstrap/media/parity/recipes/md0.py) | Prepare the earlier md0 stage using the recorded parity input layout. |
| [bootstrap/media/parity/recipes/terminal.py](bootstrap/media/parity/recipes/terminal.py) | Prepare the earlier terminal stage from the recorded parity inputs. |
| [bootstrap/media/terminal/boot/check-closure.py](bootstrap/media/terminal/boot/check-closure.py) | Verify that the recorded archive contains its required runtime dependencies. |
| [bootstrap/media/terminal/boot/grub.cfg](bootstrap/media/terminal/boot/grub.cfg) | Development menu template for the existing platform. |
| [bootstrap/media/terminal/boot/init](bootstrap/media/terminal/boot/init) | Start the platform, mount its Linux services and hand off to the selected controller. |
| [bootstrap/media/terminal/boot/pack.py](bootstrap/media/terminal/boot/pack.py) | Assemble the runtime and owner archives for this historical boot stage. |
| [bootstrap/owner-templates/claude-recovery-20261215/owner-fki-maps.sh.in](bootstrap/owner-templates/claude-recovery-20261215/owner-fki-maps.sh.in) | Overlay the diagnostic cpu.c during the matching FKI relink and write a separate receipt. |
| [bootstrap/owner-templates/hfs-review/owner-fki.sh.in](bootstrap/owner-templates/hfs-review/owner-fki.sh.in) | Replay the pinned HFS FKI relink on a fresh work copy. |
| [bootstrap/owner-templates/hfs-review/owner-hfs.sh.in](bootstrap/owner-templates/hfs-review/owner-hfs.sh.in) | Owner template for the HFS metadata relink and binding. Requires the exact prior build. |
| [bootstrap/owner-templates/hfs-review/owner-module.sh.in](bootstrap/owner-templates/hfs-review/owner-module.sh.in) | Rebuild the paired module against the recorded parent Kbuild inputs. |
| [bootstrap/owner-templates/hfs-review/owner-monterey.sh.in](bootstrap/owner-templates/hfs-review/owner-monterey.sh.in) | Validate the selected pair and stage a private ISO for the corresponding development run. |
| [bootstrap/owner-templates/hfs-review/owner-pair.sh.in](bootstrap/owner-templates/hfs-review/owner-pair.sh.in) | Coordinate the matched module and built-in FKI for the HFS image. |
| [bootstrap/owner-templates/maps-review/owner-monterey.sh.in](bootstrap/owner-templates/maps-review/owner-monterey.sh.in) | Validate the selected pair and stage a private ISO for the corresponding development run. |
| [bootstrap/parent/boot/grub.cfg](bootstrap/parent/boot/grub.cfg) | Linux and FKI menu from the parent terminal build. The current Astra menu is separate. |
| [bootstrap/parent/boot/init](bootstrap/parent/boot/init) | Earlier Linux PID 1. Stamp with the matching terminal and console digests. |
| [bootstrap/parent/check.py](bootstrap/parent/check.py) | Stamp the parent init and controller in memory. Verify the GRUB source, 90-member manifest and six IPC recipes. |
| [bootstrap/parent/controller/terminal.py](bootstrap/parent/controller/terminal.py) | Earlier Linux terminal supervisor. The parent checker applies the development stamp before comparing its digest. |
| [bootstrap/parent/ipc/ipc.c](bootstrap/parent/ipc/ipc.c) | Freestanding Mach IPC fixture used by the project terminal root. |
| [bootstrap/parent/ipc/libplatform/src/string/generic/memmove.c](bootstrap/parent/ipc/libplatform/src/string/generic/memmove.c) | Open-source libplatform implementation compiled into the historical console fixture. |
| [bootstrap/parent/ipc/replay.py](bootstrap/parent/ipc/replay.py) | Verify public Git blobs, reproduce header exports and optionally compile all six IPC units for byte comparison. |
| [bootstrap/parent/ipc/stage.py](bootstrap/parent/ipc/stage.py) | Check and stage all 219 inputs for the original six IPC commands in a new directory. |
| [bootstrap/reader/build.sh](bootstrap/reader/build.sh) | Build the historical reader from its service source for the earlier component checks. |
| [bootstrap/reader/joint.sh](bootstrap/reader/joint.sh) | Combine the earlier reader and service for a joint component test. |
| [bootstrap/reader/rootd.c](bootstrap/reader/rootd.c) | Serve one checked medium in the foreground for the early md0 reader. |
| [bootstrap/reader/service.patch](bootstrap/reader/service.patch) | Earlier runtime or test fixture. Follow the bootstrap guide for its original inputs and outputs. |
| [bootstrap/reader/tests/adapter.c](bootstrap/reader/tests/adapter.c) | Earlier runtime or test fixture. Follow the bootstrap guide for its original inputs and outputs. |
| [bootstrap/reader/tests/lifetime.py](bootstrap/reader/tests/lifetime.py) | Run two simulated foreground reader lifetimes and check teardown. |
| [bootstrap/reader/tests/transaction.py](bootstrap/reader/tests/transaction.py) | Exercise the earlier reader request and reply sequence with test inputs. |
| [bootstrap/support/system-integration/console.py](bootstrap/support/system-integration/console.py) | XNULINUX, OpenAI Codex. |

## 01 Restore

| File | Purpose and result |
| --- | --- |
| [hfs.patch](hfs.patch) | Apply to the matching HFS source through restore.py to recover the filesystem fixes. |
| [restore.py](restore.py) | Read upstream texts and patches. Verify hashes and produce an editable tree in a fresh directory. |
| [xnu.patch](xnu.patch) | Apply to the pinned XNU sources through restore.py to recover the project changes. |

## 02 Generation

| File | Purpose and result |
| --- | --- |
| [cookbook/CP1359-to-current.patch](cookbook/CP1359-to-current.patch) | Historical recipe or intermediate consumed by its matching replay tool. Keep separate from current R112 slots. |
| [cookbook/generator-recipes/bearssl-origin-894.py](cookbook/generator-recipes/bearssl-origin-894.py) | Historical bearssl origin step. Inspect its recorded input paths before reproducing the intermediate in a separate tree. |
| [cookbook/generator-recipes/bootstrap-origin-926.py](cookbook/generator-recipes/bootstrap-origin-926.py) | Historical bootstrap origin step. Inspect its recorded input paths before reproducing the intermediate in a separate tree. |
| [cookbook/generator-recipes/bsd-init-origin-934.py](cookbook/generator-recipes/bsd-init-origin-934.py) | Historical bsd init origin step. Inspect its recorded input paths before reproducing the intermediate in a separate tree. |
| [cookbook/generator-recipes/bsd-mig-807.py](cookbook/generator-recipes/bsd-mig-807.py) | Historical bsd mig step. Inspect its recorded input paths before reproducing the intermediate in a separate tree. |
| [cookbook/generator-recipes/cpu-origin-941.py](cookbook/generator-recipes/cpu-origin-941.py) | Historical cpu origin step. Inspect its recorded input paths before reproducing the intermediate in a separate tree. |
| [cookbook/generator-recipes/crypto-glue-origin-906.py](cookbook/generator-recipes/crypto-glue-origin-906.py) | Historical crypto glue origin step. Inspect its recorded input paths before reproducing the intermediate in a separate tree. |
| [cookbook/generator-recipes/crypto-tail-origin-907.py](cookbook/generator-recipes/crypto-tail-origin-907.py) | Historical crypto tail origin step. Inspect its recorded input paths before reproducing the intermediate in a separate tree. |
| [cookbook/generator-recipes/cxx-mig-812.py](cookbook/generator-recipes/cxx-mig-812.py) | Historical cxx mig step. Inspect its recorded input paths before reproducing the intermediate in a separate tree. |
| [cookbook/generator-recipes/export-mig-834-v2.py](cookbook/generator-recipes/export-mig-834-v2.py) | Historical export mig step. Inspect its recorded input paths before reproducing the intermediate in a separate tree. |
| [cookbook/generator-recipes/final-dependencies/crypto-glue-origin-906.py](cookbook/generator-recipes/final-dependencies/crypto-glue-origin-906.py) | Historical crypto glue origin step. Inspect its recorded input paths before reproducing the intermediate in a separate tree. |
| [cookbook/generator-recipes/final-dependencies/mbed-glue-origin-893.py](cookbook/generator-recipes/final-dependencies/mbed-glue-origin-893.py) | Historical mbed glue origin step. Inspect its recorded input paths before reproducing the intermediate in a separate tree. |
| [cookbook/generator-recipes/final-dependencies/profile-origin-891.py](cookbook/generator-recipes/final-dependencies/profile-origin-891.py) | Historical profile origin step. Inspect its recorded input paths before reproducing the intermediate in a separate tree. |
| [cookbook/generator-recipes/final-project-inputs/hfs_iokit.h.patch](cookbook/generator-recipes/final-project-inputs/hfs_iokit.h.patch) | Historical recipe or intermediate consumed by its matching replay tool. Keep separate from current R112 slots. |
| [cookbook/generator-recipes/final-project-inputs/historical-prepare.py](cookbook/generator-recipes/final-project-inputs/historical-prepare.py) | Prepare the project-specific input staging tree for the earlier cookbook. |
| [cookbook/generator-recipes/generated-exports-666.py](cookbook/generator-recipes/generated-exports-666.py) | Historical generated exports step. Inspect its recorded input paths before reproducing the intermediate in a separate tree. |
| [cookbook/generator-recipes/gss-origin-913.py](cookbook/generator-recipes/gss-origin-913.py) | Historical gss origin step. Inspect its recorded input paths before reproducing the intermediate in a separate tree. |
| [cookbook/generator-recipes/historical-overlays/0.patch](cookbook/generator-recipes/historical-overlays/0.patch) | Historical recipe or intermediate consumed by its matching replay tool. Keep separate from current R112 slots. |
| [cookbook/generator-recipes/historical-overlays/1.patch](cookbook/generator-recipes/historical-overlays/1.patch) | Historical recipe or intermediate consumed by its matching replay tool. Keep separate from current R112 slots. |
| [cookbook/generator-recipes/historical-overlays/10.patch](cookbook/generator-recipes/historical-overlays/10.patch) | Historical recipe or intermediate consumed by its matching replay tool. Keep separate from current R112 slots. |
| [cookbook/generator-recipes/historical-overlays/11.patch](cookbook/generator-recipes/historical-overlays/11.patch) | Historical recipe or intermediate consumed by its matching replay tool. Keep separate from current R112 slots. |
| [cookbook/generator-recipes/historical-overlays/3.patch](cookbook/generator-recipes/historical-overlays/3.patch) | Historical recipe or intermediate consumed by its matching replay tool. Keep separate from current R112 slots. |
| [cookbook/generator-recipes/historical-overlays/9.patch](cookbook/generator-recipes/historical-overlays/9.patch) | Historical recipe or intermediate consumed by its matching replay tool. Keep separate from current R112 slots. |
| [cookbook/generator-recipes/iig-generator-839-historical-host.patch](cookbook/generator-recipes/iig-generator-839-historical-host.patch) | Historical recipe or intermediate consumed by its matching replay tool. Keep separate from current R112 slots. |
| [cookbook/generator-recipes/iig-headers-840.py](cookbook/generator-recipes/iig-headers-840.py) | Historical iig headers step. Inspect its recorded input paths before reproducing the intermediate in a separate tree. |
| [cookbook/generator-recipes/iig-implementation/IOBufferMemoryDescriptor.final.patch](cookbook/generator-recipes/iig-implementation/IOBufferMemoryDescriptor.final.patch) | Historical recipe or intermediate consumed by its matching replay tool. Keep separate from current R112 slots. |
| [cookbook/generator-recipes/iig-implementation/IOBufferMemoryDescriptor.intermediate.patch](cookbook/generator-recipes/iig-implementation/IOBufferMemoryDescriptor.intermediate.patch) | Historical recipe or intermediate consumed by its matching replay tool. Keep separate from current R112 slots. |
| [cookbook/generator-recipes/iig-implementation/IODMACommand.final.patch](cookbook/generator-recipes/iig-implementation/IODMACommand.final.patch) | Historical recipe or intermediate consumed by its matching replay tool. Keep separate from current R112 slots. |
| [cookbook/generator-recipes/iig-implementation/IODMACommand.intermediate.patch](cookbook/generator-recipes/iig-implementation/IODMACommand.intermediate.patch) | Historical recipe or intermediate consumed by its matching replay tool. Keep separate from current R112 slots. |
| [cookbook/generator-recipes/iig-implementation/IODataQueueDispatchSource.final.patch](cookbook/generator-recipes/iig-implementation/IODataQueueDispatchSource.final.patch) | Historical recipe or intermediate consumed by its matching replay tool. Keep separate from current R112 slots. |
| [cookbook/generator-recipes/iig-implementation/IODataQueueDispatchSource.intermediate.patch](cookbook/generator-recipes/iig-implementation/IODataQueueDispatchSource.intermediate.patch) | Historical recipe or intermediate consumed by its matching replay tool. Keep separate from current R112 slots. |
| [cookbook/generator-recipes/iig-implementation/IODispatchQueue.final.patch](cookbook/generator-recipes/iig-implementation/IODispatchQueue.final.patch) | Historical recipe or intermediate consumed by its matching replay tool. Keep separate from current R112 slots. |
| [cookbook/generator-recipes/iig-implementation/IODispatchQueue.intermediate.patch](cookbook/generator-recipes/iig-implementation/IODispatchQueue.intermediate.patch) | Historical recipe or intermediate consumed by its matching replay tool. Keep separate from current R112 slots. |
| [cookbook/generator-recipes/iig-implementation/IODispatchSource.final.patch](cookbook/generator-recipes/iig-implementation/IODispatchSource.final.patch) | Historical recipe or intermediate consumed by its matching replay tool. Keep separate from current R112 slots. |
| [cookbook/generator-recipes/iig-implementation/IOEventLink.final.patch](cookbook/generator-recipes/iig-implementation/IOEventLink.final.patch) | Historical recipe or intermediate consumed by its matching replay tool. Keep separate from current R112 slots. |
| [cookbook/generator-recipes/iig-implementation/IOEventLink.intermediate.patch](cookbook/generator-recipes/iig-implementation/IOEventLink.intermediate.patch) | Historical recipe or intermediate consumed by its matching replay tool. Keep separate from current R112 slots. |
| [cookbook/generator-recipes/iig-implementation/IOInterruptDispatchSource.final.patch](cookbook/generator-recipes/iig-implementation/IOInterruptDispatchSource.final.patch) | Historical recipe or intermediate consumed by its matching replay tool. Keep separate from current R112 slots. |
| [cookbook/generator-recipes/iig-implementation/IOMemoryDescriptor.final.patch](cookbook/generator-recipes/iig-implementation/IOMemoryDescriptor.final.patch) | Historical recipe or intermediate consumed by its matching replay tool. Keep separate from current R112 slots. |
| [cookbook/generator-recipes/iig-implementation/IOMemoryDescriptor.intermediate.patch](cookbook/generator-recipes/iig-implementation/IOMemoryDescriptor.intermediate.patch) | Historical recipe or intermediate consumed by its matching replay tool. Keep separate from current R112 slots. |
| [cookbook/generator-recipes/iig-implementation/IOMemoryMap.final.patch](cookbook/generator-recipes/iig-implementation/IOMemoryMap.final.patch) | Historical recipe or intermediate consumed by its matching replay tool. Keep separate from current R112 slots. |
| [cookbook/generator-recipes/iig-implementation/IOMemoryMap.intermediate.patch](cookbook/generator-recipes/iig-implementation/IOMemoryMap.intermediate.patch) | Historical recipe or intermediate consumed by its matching replay tool. Keep separate from current R112 slots. |
| [cookbook/generator-recipes/iig-implementation/IOService.final.patch](cookbook/generator-recipes/iig-implementation/IOService.final.patch) | Historical recipe or intermediate consumed by its matching replay tool. Keep separate from current R112 slots. |
| [cookbook/generator-recipes/iig-implementation/IOService.intermediate.patch](cookbook/generator-recipes/iig-implementation/IOService.intermediate.patch) | Historical recipe or intermediate consumed by its matching replay tool. Keep separate from current R112 slots. |
| [cookbook/generator-recipes/iig-implementation/IOServiceNotificationDispatchSource.final.patch](cookbook/generator-recipes/iig-implementation/IOServiceNotificationDispatchSource.final.patch) | Historical recipe or intermediate consumed by its matching replay tool. Keep separate from current R112 slots. |
| [cookbook/generator-recipes/iig-implementation/IOServiceNotificationDispatchSource.intermediate.patch](cookbook/generator-recipes/iig-implementation/IOServiceNotificationDispatchSource.intermediate.patch) | Historical recipe or intermediate consumed by its matching replay tool. Keep separate from current R112 slots. |
| [cookbook/generator-recipes/iig-implementation/IOServiceStateNotificationDispatchSource.final.patch](cookbook/generator-recipes/iig-implementation/IOServiceStateNotificationDispatchSource.final.patch) | Historical recipe or intermediate consumed by its matching replay tool. Keep separate from current R112 slots. |
| [cookbook/generator-recipes/iig-implementation/IOServiceStateNotificationDispatchSource.intermediate.patch](cookbook/generator-recipes/iig-implementation/IOServiceStateNotificationDispatchSource.intermediate.patch) | Historical recipe or intermediate consumed by its matching replay tool. Keep separate from current R112 slots. |
| [cookbook/generator-recipes/iig-implementation/IOUserClient.final.patch](cookbook/generator-recipes/iig-implementation/IOUserClient.final.patch) | Historical recipe or intermediate consumed by its matching replay tool. Keep separate from current R112 slots. |
| [cookbook/generator-recipes/iig-implementation/IOUserClient.intermediate.patch](cookbook/generator-recipes/iig-implementation/IOUserClient.intermediate.patch) | Historical recipe or intermediate consumed by its matching replay tool. Keep separate from current R112 slots. |
| [cookbook/generator-recipes/iig-implementation/IOUserServer.final.patch](cookbook/generator-recipes/iig-implementation/IOUserServer.final.patch) | Historical recipe or intermediate consumed by its matching replay tool. Keep separate from current R112 slots. |
| [cookbook/generator-recipes/iig-implementation/IOUserServer.intermediate.patch](cookbook/generator-recipes/iig-implementation/IOUserServer.intermediate.patch) | Historical recipe or intermediate consumed by its matching replay tool. Keep separate from current R112 slots. |
| [cookbook/generator-recipes/iig-implementation/IOWorkGroup.final.patch](cookbook/generator-recipes/iig-implementation/IOWorkGroup.final.patch) | Historical recipe or intermediate consumed by its matching replay tool. Keep separate from current R112 slots. |
| [cookbook/generator-recipes/iig-implementation/IOWorkGroup.intermediate.patch](cookbook/generator-recipes/iig-implementation/IOWorkGroup.intermediate.patch) | Historical recipe or intermediate consumed by its matching replay tool. Keep separate from current R112 slots. |
| [cookbook/generator-recipes/iig-implementation/OSAction.final.patch](cookbook/generator-recipes/iig-implementation/OSAction.final.patch) | Historical recipe or intermediate consumed by its matching replay tool. Keep separate from current R112 slots. |
| [cookbook/generator-recipes/iig-implementation/OSAction.intermediate.patch](cookbook/generator-recipes/iig-implementation/OSAction.intermediate.patch) | Historical recipe or intermediate consumed by its matching replay tool. Keep separate from current R112 slots. |
| [cookbook/generator-recipes/iig-implementation/OSObject.final.patch](cookbook/generator-recipes/iig-implementation/OSObject.final.patch) | Historical recipe or intermediate consumed by its matching replay tool. Keep separate from current R112 slots. |
| [cookbook/generator-recipes/iig-implementation/OSObject.intermediate.patch](cookbook/generator-recipes/iig-implementation/OSObject.intermediate.patch) | Historical recipe or intermediate consumed by its matching replay tool. Keep separate from current R112 slots. |
| [cookbook/generator-recipes/iig-implementation/corrected-tool.patch](cookbook/generator-recipes/iig-implementation/corrected-tool.patch) | Historical recipe or intermediate consumed by its matching replay tool. Keep separate from current R112 slots. |
| [cookbook/generator-recipes/iokit-bsd-prestage-904.py](cookbook/generator-recipes/iokit-bsd-prestage-904.py) | Historical iokit bsd prestage step. Inspect its recorded input paths before reproducing the intermediate in a separate tree. |
| [cookbook/generator-recipes/iokit-callback-prestage-898.py](cookbook/generator-recipes/iokit-callback-prestage-898.py) | Historical iokit callback prestage step. Inspect its recorded input paths before reproducing the intermediate in a separate tree. |
| [cookbook/generator-recipes/iokit-catalog-prestage-905.py](cookbook/generator-recipes/iokit-catalog-prestage-905.py) | Historical iokit catalog prestage step. Inspect its recorded input paths before reproducing the intermediate in a separate tree. |
| [cookbook/generator-recipes/iokit-event-prestage-902.py](cookbook/generator-recipes/iokit-event-prestage-902.py) | Historical iokit event prestage step. Inspect its recorded input paths before reproducing the intermediate in a separate tree. |
| [cookbook/generator-recipes/iokit-hibernate-prestage-918.py](cookbook/generator-recipes/iokit-hibernate-prestage-918.py) | Historical iokit hibernate prestage step. Inspect its recorded input paths before reproducing the intermediate in a separate tree. |
| [cookbook/generator-recipes/iokit-nvram-prestage-916.py](cookbook/generator-recipes/iokit-nvram-prestage-916.py) | Historical iokit nvram prestage step. Inspect its recorded input paths before reproducing the intermediate in a separate tree. |
| [cookbook/generator-recipes/iokit-platform-prestage-917.py](cookbook/generator-recipes/iokit-platform-prestage-917.py) | Historical iokit platform prestage step. Inspect its recorded input paths before reproducing the intermediate in a separate tree. |
| [cookbook/generator-recipes/iokit-userclient-prestage-921.py](cookbook/generator-recipes/iokit-userclient-prestage-921.py) | Historical iokit userclient prestage step. Inspect its recorded input paths before reproducing the intermediate in a separate tree. |
| [cookbook/generator-recipes/kalloc-origin-923.py](cookbook/generator-recipes/kalloc-origin-923.py) | Historical kalloc origin step. Inspect its recorded input paths before reproducing the intermediate in a separate tree. |
| [cookbook/generator-recipes/kalloc-stage-842.py](cookbook/generator-recipes/kalloc-stage-842.py) | Historical kalloc stage step. Inspect its recorded input paths before reproducing the intermediate in a separate tree. |
| [cookbook/generator-recipes/kpc-origin-928.py](cookbook/generator-recipes/kpc-origin-928.py) | Historical kpc origin step. Inspect its recorded input paths before reproducing the intermediate in a separate tree. |
| [cookbook/generator-recipes/libkern-config-811.py](cookbook/generator-recipes/libkern-config-811.py) | Historical libkern config step. Inspect its recorded input paths before reproducing the intermediate in a separate tree. |
| [cookbook/generator-recipes/libkern-xts-origin-910.py](cookbook/generator-recipes/libkern-xts-origin-910.py) | Historical libkern xts origin step. Inspect its recorded input paths before reproducing the intermediate in a separate tree. |
| [cookbook/generator-recipes/mach-headers-798.py](cookbook/generator-recipes/mach-headers-798.py) | Historical mach headers step. Inspect its recorded input paths before reproducing the intermediate in a separate tree. |
| [cookbook/generator-recipes/mach-headers-799.py](cookbook/generator-recipes/mach-headers-799.py) | Historical mach headers step. Inspect its recorded input paths before reproducing the intermediate in a separate tree. |
| [cookbook/generator-recipes/mbed-glue-origin-893.py](cookbook/generator-recipes/mbed-glue-origin-893.py) | Historical mbed glue origin step. Inspect its recorded input paths before reproducing the intermediate in a separate tree. |
| [cookbook/generator-recipes/mbed-origin-892.py](cookbook/generator-recipes/mbed-origin-892.py) | Historical mbed origin step. Inspect its recorded input paths before reproducing the intermediate in a separate tree. |
| [cookbook/generator-recipes/memory-entry-header-887.py](cookbook/generator-recipes/memory-entry-header-887.py) | Historical memory entry header step. Inspect its recorded input paths before reproducing the intermediate in a separate tree. |
| [cookbook/generator-recipes/mig-c-comment-876.py](cookbook/generator-recipes/mig-c-comment-876.py) | Historical mig c comment step. Inspect its recorded input paths before reproducing the intermediate in a separate tree. |
| [cookbook/generator-recipes/mig-c-comment-882.py](cookbook/generator-recipes/mig-c-comment-882.py) | Historical mig c comment step. Inspect its recorded input paths before reproducing the intermediate in a separate tree. |
| [cookbook/generator-recipes/mig-c-source-876.py](cookbook/generator-recipes/mig-c-source-876.py) | Historical mig c source step. Inspect its recorded input paths before reproducing the intermediate in a separate tree. |
| [cookbook/generator-recipes/mig-c-source-882.py](cookbook/generator-recipes/mig-c-source-882.py) | Historical mig c source step. Inspect its recorded input paths before reproducing the intermediate in a separate tree. |
| [cookbook/generator-recipes/mig-export-657.py](cookbook/generator-recipes/mig-export-657.py) | Historical mig export step. Inspect its recorded input paths before reproducing the intermediate in a separate tree. |
| [cookbook/generator-recipes/mig-kernel-comment-903.py](cookbook/generator-recipes/mig-kernel-comment-903.py) | Historical mig kernel comment step. Inspect its recorded input paths before reproducing the intermediate in a separate tree. |
| [cookbook/generator-recipes/mig-kernel-source-903.py](cookbook/generator-recipes/mig-kernel-source-903.py) | Historical mig kernel source step. Inspect its recorded input paths before reproducing the intermediate in a separate tree. |
| [cookbook/generator-recipes/mtrr-origin-935.py](cookbook/generator-recipes/mtrr-origin-935.py) | Historical mtrr origin step. Inspect its recorded input paths before reproducing the intermediate in a separate tree. |
| [cookbook/generator-recipes/netbsd-origin-908-lf.py](cookbook/generator-recipes/netbsd-origin-908-lf.py) | Historical netbsd origin step. Inspect its recorded input paths before reproducing the intermediate in a separate tree. |
| [cookbook/generator-recipes/nfs-generated-776.py](cookbook/generator-recipes/nfs-generated-776.py) | Historical nfs generated step. Inspect its recorded input paths before reproducing the intermediate in a separate tree. |
| [cookbook/generator-recipes/osfmk-config-793.py](cookbook/generator-recipes/osfmk-config-793.py) | Historical osfmk config step. Inspect its recorded input paths before reproducing the intermediate in a separate tree. |
| [cookbook/generator-recipes/pcb-origin-929.py](cookbook/generator-recipes/pcb-origin-929.py) | Historical pcb origin step. Inspect its recorded input paths before reproducing the intermediate in a separate tree. |
| [cookbook/generator-recipes/pexpert-config-792.py](cookbook/generator-recipes/pexpert-config-792.py) | Historical pexpert config step. Inspect its recorded input paths before reproducing the intermediate in a separate tree. |
| [cookbook/generator-recipes/pm-source-prestage-960.py](cookbook/generator-recipes/pm-source-prestage-960.py) | Historical pm source prestage step. Inspect its recorded input paths before reproducing the intermediate in a separate tree. |
| [cookbook/generator-recipes/preprocessed-mig-803.py](cookbook/generator-recipes/preprocessed-mig-803.py) | Historical preprocessed mig step. Inspect its recorded input paths before reproducing the intermediate in a separate tree. |
| [cookbook/generator-recipes/profile-origin-891.py](cookbook/generator-recipes/profile-origin-891.py) | Historical profile origin step. Inspect its recorded input paths before reproducing the intermediate in a separate tree. |
| [cookbook/generator-recipes/pthread-pointer-compat-984.patch](cookbook/generator-recipes/pthread-pointer-compat-984.patch) | Historical recipe or intermediate consumed by its matching replay tool. Keep separate from current R112 slots. |
| [cookbook/generator-recipes/security-config-808.py](cookbook/generator-recipes/security-config-808.py) | Historical security config step. Inspect its recorded input paths before reproducing the intermediate in a separate tree. |
| [cookbook/generator-recipes/smp-origin-932.py](cookbook/generator-recipes/smp-origin-932.py) | Historical smp origin step. Inspect its recorded input paths before reproducing the intermediate in a separate tree. |
| [cookbook/generator-recipes/source-stage-802.py](cookbook/generator-recipes/source-stage-802.py) | Historical source stage step. Inspect its recorded input paths before reproducing the intermediate in a separate tree. |
| [cookbook/generator-recipes/source-stage-804.py](cookbook/generator-recipes/source-stage-804.py) | Historical source stage step. Inspect its recorded input paths before reproducing the intermediate in a separate tree. |
| [cookbook/generator-recipes/source-stage-805.py](cookbook/generator-recipes/source-stage-805.py) | Historical source stage step. Inspect its recorded input paths before reproducing the intermediate in a separate tree. |
| [cookbook/generator-recipes/source-stage-810.py](cookbook/generator-recipes/source-stage-810.py) | Historical source stage step. Inspect its recorded input paths before reproducing the intermediate in a separate tree. |
| [cookbook/generator-recipes/subtype-origin-919.py](cookbook/generator-recipes/subtype-origin-919.py) | Historical subtype origin step. Inspect its recorded input paths before reproducing the intermediate in a separate tree. |
| [cookbook/generator-recipes/syscall-generated-836-v2.py](cookbook/generator-recipes/syscall-generated-836-v2.py) | Historical syscall generated step. Inspect its recorded input paths before reproducing the intermediate in a separate tree. |
| [cookbook/generator-recipes/topology-origin-922.py](cookbook/generator-recipes/topology-origin-922.py) | Historical topology origin step. Inspect its recorded input paths before reproducing the intermediate in a separate tree. |
| [cookbook/generator-recipes/typed-startup-source-prestage-895.py](cookbook/generator-recipes/typed-startup-source-prestage-895.py) | Historical typed startup source prestage step. Inspect its recorded input paths before reproducing the intermediate in a separate tree. |
| [cookbook/generator-recipes/uio-source-832.py](cookbook/generator-recipes/uio-source-832.py) | Historical uio source step. Inspect its recorded input paths before reproducing the intermediate in a separate tree. |
| [cookbook/generator-recipes/version-header-801.py](cookbook/generator-recipes/version-header-801.py) | Historical version header step. Inspect its recorded input paths before reproducing the intermediate in a separate tree. |
| [cookbook/generator-recipes/vfs-origin-915.py](cookbook/generator-recipes/vfs-origin-915.py) | Historical vfs origin step. Inspect its recorded input paths before reproducing the intermediate in a separate tree. |
| [cookbook/generator-recipes/vmx-origin-943.py](cookbook/generator-recipes/vmx-origin-943.py) | Historical vmx origin step. Inspect its recorded input paths before reproducing the intermediate in a separate tree. |
| [cookbook/replay-active-exports.py](cookbook/replay-active-exports.py) | Use the matching historical manifest to reconstruct active exports in the staging area for comparison. |
| [cookbook/replay-asm.py](cookbook/replay-asm.py) | Use the matching historical manifest to reconstruct asm in the staging area for comparison. |
| [cookbook/replay-assym.py](cookbook/replay-assym.py) | Use the matching historical manifest to reconstruct assym in the staging area for comparison. |
| [cookbook/replay-build.py](cookbook/replay-build.py) | Consume the seven historical recipe groups and corresponding input map for 1,114 slots. Do not use as the R112 build plan. |
| [cookbook/replay-config.py](cookbook/replay-config.py) | Use the matching historical manifest to reconstruct config in the staging area for comparison. |
| [cookbook/replay-filtered-headers.py](cookbook/replay-filtered-headers.py) | Use the matching historical manifest to reconstruct filtered headers in the staging area for comparison. |
| [cookbook/replay-final-dependencies.py](cookbook/replay-final-dependencies.py) | Use the matching historical manifest to reconstruct final dependencies in the staging area for comparison. |
| [cookbook/replay-final-overlays.py](cookbook/replay-final-overlays.py) | Use the matching historical manifest to reconstruct final overlays in the staging area for comparison. |
| [cookbook/replay-historical-overlays.py](cookbook/replay-historical-overlays.py) | Use the matching historical manifest to reconstruct historical overlays in the staging area for comparison. |
| [cookbook/replay-iig-headers.py](cookbook/replay-iig-headers.py) | Use the matching historical manifest to reconstruct iig headers in the staging area for comparison. |
| [cookbook/replay-iig-implementations.py](cookbook/replay-iig-implementations.py) | Use the matching historical manifest to reconstruct iig implementations in the staging area for comparison. |
| [cookbook/replay-mig-direct.py](cookbook/replay-mig-direct.py) | Use the matching historical manifest to reconstruct mig direct in the staging area for comparison. |
| [cookbook/replay-mig-headers.py](cookbook/replay-mig-headers.py) | Use the matching historical manifest to reconstruct mig headers in the staging area for comparison. |
| [cookbook/replay-mig-server-variants.py](cookbook/replay-mig-server-variants.py) | Use the matching historical manifest to reconstruct mig server variants in the staging area for comparison. |
| [cookbook/replay-mig-sources.py](cookbook/replay-mig-sources.py) | Use the matching historical manifest to reconstruct mig sources in the staging area for comparison. |
| [cookbook/replay-provider-exports.py](cookbook/replay-provider-exports.py) | Use the matching historical manifest to reconstruct provider exports in the staging area for comparison. |
| [cookbook/replay-pthread-inputs.py](cookbook/replay-pthread-inputs.py) | Use the matching historical manifest to reconstruct pthread inputs in the staging area for comparison. |
| [cookbook/replay-staged.py](cookbook/replay-staged.py) | Use the matching historical manifest to reconstruct staged in the staging area for comparison. |
| [cookbook/replay-syscalls.py](cookbook/replay-syscalls.py) | Use the matching historical manifest to reconstruct syscalls in the staging area for comparison. |
| [cookbook/replay-uio.py](cookbook/replay-uio.py) | Use the matching historical manifest to reconstruct uio in the staging area for comparison. |
| [cookbook/vanilla-to-current.patch](cookbook/vanilla-to-current.patch) | Historical recipe or intermediate consumed by its matching replay tool. Keep separate from current R112 slots. |

## 02 Toolchain

| File | Purpose and result |
| --- | --- |
| [tools/build-xnu-clang-x86_64.sh](tools/build-xnu-clang-x86_64.sh) | Use the pinned LLVM tree and UniXNU builtin patch to prepare the XNU compiler. |
| [tools/verify-xnu-clang-builtins.sh](tools/verify-xnu-clang-builtins.sh) | Check that the resulting compiler implements the required builtins. |

## 03 Compile

| File | Purpose and result |
| --- | --- |
| [build.py](build.py) | Check the inventory or replay a selected unit with the pinned compiler. A successful replay must match its recorded object hash. |
| [compile-layout.py](compile-layout.py) | Use the recorded working directory and include spellings under a temporary root. build.py and verify-deps.py share this logic. |
| [verify-deps.py](verify-deps.py) | Run Clang -M on restored inputs. Report missing content or unexpected external headers without emitting objects. |

## 03 Drivers

| File | Purpose and result |
| --- | --- |
| [drivers/recipes/gpt-desktop-units.py](drivers/recipes/gpt-desktop-units.py) | Check which desktop driver translation units compile with the selected headers. |
| [drivers/recipes/r112-desktop-units.py](drivers/recipes/r112-desktop-units.py) | Record compilation coverage for the selected desktop families. |
| [drivers/recipes/r112-drivers-build.py](drivers/recipes/r112-drivers-build.py) | Compile the recorded resident family units and configuration for R112. |
| [drivers/src/upstream/afk-ed27e1a3/kexts/free/corecrypto/test/run.sh](drivers/src/upstream/afk-ed27e1a3/kexts/free/corecrypto/test/run.sh) | Run the upstream corecrypto host comparison against OpenSSL using its separate dependencies. |
| [drivers/tests/check-config-fidelity.py](drivers/tests/check-config-fidelity.py) | Compare compiled matching personalities against the selected driver metadata. |
| [drivers/tests/check-config-tables.py](drivers/tests/check-config-tables.py) | Parse and check compiled IOKit configuration tables. |
| [drivers/tools/gen-config-tables.py](drivers/tools/gen-config-tables.py) | Generate KernelConfigTables.cpp for slot 868 from the selected personalities. |

## 04 Link

| File | Purpose and result |
| --- | --- |
| [link/symbolsets.py](link/symbolsets.py) | Read XNU config exports and Info.plist files. Produce and check nine symbol sets and the alias list in a new directory. |
| [link.py](link.py) | Validate the link order. Linking requires all qualified objects, exact symbol sets and ld64. |

## 05 Identity

| File | Purpose and result |
| --- | --- |
| [binding/bsp_identity.h.in](binding/bsp_identity.h.in) | Private generation template for the pinned stack bounds and gate returns. Fill only through regenerate.py. |
| [binding/identity.py](binding/identity.py) | Derive the paired vector data from qualification inputs and the verified Mach-O. |
| [binding/kalloc-loader.py](binding/kalloc-loader.py) | Check the pinned loader and validate its expected imports and layout. |
| [binding/r112-binding.py](binding/r112-binding.py) | Generate identity inputs and the matched loader from a verified relink and its map. |
| [binding/r112-xnu-link.py](binding/r112-xnu-link.py) | Rebuild the HFS unit against the SIDT baseline and verify the relink and map. |
| [binding/r112_guard.py](binding/r112_guard.py) | Validate prerequisites shared by the R112 recipes and stop on inconsistencies. |
| [binding/regenerate.py](binding/regenerate.py) | Check either the optimized parent or HFS kernel, map and ordered object inputs. Write four bound headers outside Git. |
| [binding/replay.py](binding/replay.py) | Use recorded Kbuild commands and the matched headers for an owner-only incremental relink. |

## 05 Linux

| File | Purpose and result |
| --- | --- |
| [linux-overlay/arch/x86/entry/common.c](linux-overlay/arch/x86/entry/common.c) | Overlay this path on the pinned Liquorix source before building the target. Check the matching source manifest. |
| [linux-overlay/arch/x86/entry/entry.S](linux-overlay/arch/x86/entry/entry.S) | Overlay this path on the pinned Liquorix source before building the target. Check the matching source manifest. |
| [linux-overlay/arch/x86/entry/entry_64_fred.S](linux-overlay/arch/x86/entry/entry_64_fred.S) | Overlay this path on the pinned Liquorix source before building the target. Check the matching source manifest. |
| [linux-overlay/arch/x86/entry/entry_fred.c](linux-overlay/arch/x86/entry/entry_fred.c) | Overlay this path on the pinned Liquorix source before building the target. Check the matching source manifest. |
| [linux-overlay/arch/x86/kernel/fki_cpu.c](linux-overlay/arch/x86/kernel/fki_cpu.c) | Save the foreign frame, deliver events and track the stack window before another slice. |
| [linux-overlay/arch/x86/kernel/fki_entry.c](linux-overlay/arch/x86/kernel/fki_entry.c) | Overlay this path on the pinned Liquorix source before building the target. Check the matching source manifest. |
| [linux-overlay/arch/x86/kernel/fki_interval.c](linux-overlay/arch/x86/kernel/fki_interval.c) | Check ownership, service sequence and flush receipt before replacing the published view pair. |
| [linux-overlay/arch/x86/kernel/fki_selftest.c](linux-overlay/arch/x86/kernel/fki_selftest.c) | Overlay this path on the pinned Liquorix source before building the target. Check the matching source manifest. |
| [linux-overlay/arch/x86/kernel/fki_selftest_payload.S](linux-overlay/arch/x86/kernel/fki_selftest_payload.S) | Overlay this path on the pinned Liquorix source before building the target. Check the matching source manifest. |
| [linux-overlay/arch/x86/kernel/fki_switch_64.S](linux-overlay/arch/x86/kernel/fki_switch_64.S) | Switch low-level CPU context and return the exit frame to Linux. |
| [linux-overlay/arch/x86/kernel/fki_task_mm.c](linux-overlay/arch/x86/kernel/fki_task_mm.c) | Bind the task address space to the lifetime of its FKI interval. |
| [linux-overlay/arch/x86/kernel/nmi.c](linux-overlay/arch/x86/kernel/nmi.c) | Overlay this path on the pinned Liquorix source before building the target. Check the matching source manifest. |
| [linux-overlay/arch/x86/mm/fki_xroot_test.c](linux-overlay/arch/x86/mm/fki_xroot_test.c) | Overlay this path on the pinned Liquorix source before building the target. Check the matching source manifest. |
| [linux-overlay/arch/x86/mm/tlb.c](linux-overlay/arch/x86/mm/tlb.c) | Overlay this path on the pinned Liquorix source before building the target. Check the matching source manifest. |
| [linux-overlay/arch/x86/mm/xnufusion_mm.c](linux-overlay/arch/x86/mm/xnufusion_mm.c) | Build and validate the next kernel and user views. Commit both together or retain the previous pair. |
| [linux-overlay/arch/x86/mm/xnufusion_mm_kunit.c](linux-overlay/arch/x86/mm/xnufusion_mm_kunit.c) | Overlay this path on the pinned Liquorix source before building the target. Check the matching source manifest. |
| [linux-overlay/drivers/fki/x86_64/exec/arch/x86_64/world.c](linux-overlay/drivers/fki/x86_64/exec/arch/x86_64/world.c) | Overlay this path on the pinned Liquorix source before building the target. Check the matching source manifest. |
| [linux-overlay/drivers/fki/x86_64/exec/arch/x86_64/world_asm.S](linux-overlay/drivers/fki/x86_64/exec/arch/x86_64/world_asm.S) | Overlay this path on the pinned Liquorix source before building the target. Check the matching source manifest. |
| [linux-overlay/drivers/fki/x86_64/exec/cpu.c](linux-overlay/drivers/fki/x86_64/exec/cpu.c) | Dispatch FKI host calls on the worker CPU. For the built-in XNUMAPS1 path use linux-overlay, not the modular copy. |
| [linux-overlay/drivers/fki/x86_64/fki_chan.c](linux-overlay/drivers/fki/x86_64/fki_chan.c) | Carry channel data between the host and foreign kernel. |
| [linux-overlay/drivers/fki/x86_64/fki_common.c](linux-overlay/drivers/fki/x86_64/fki_common.c) | Overlay this path on the pinned Liquorix source before building the target. Check the matching source manifest. |
| [linux-overlay/drivers/fki/x86_64/fki_hostcall.c](linux-overlay/drivers/fki/x86_64/fki_hostcall.c) | Service the FKI host-call interface. |
| [linux-overlay/drivers/fki/x86_64/fki_x86_clock.c](linux-overlay/drivers/fki/x86_64/fki_x86_clock.c) | Provide the x86 clock data used by FKI. |
| [linux-overlay/drivers/fki/x86_64/fki_x86_contig.c](linux-overlay/drivers/fki/x86_64/fki_x86_contig.c) | Manage the contiguous memory backing the loan. |
| [linux-overlay/drivers/fki/x86_64/fki_x86_exec.c](linux-overlay/drivers/fki/x86_64/fki_x86_exec.c) | Overlay this path on the pinned Liquorix source before building the target. Check the matching source manifest. |
| [linux-overlay/drivers/fki/x86_64/fki_x86_module.c](linux-overlay/drivers/fki/x86_64/fki_x86_module.c) | Overlay this path on the pinned Liquorix source before building the target. Check the matching source manifest. |

## 05 Loader

| File | Purpose and result |
| --- | --- |
| [loader/fki-ko/x86_64/exec/arch/x86_64/world.c](loader/fki-ko/x86_64/exec/arch/x86_64/world.c) | Loader or modular FKI input. Use its own Kbuild, headers and target symbol versions. |
| [loader/fki-ko/x86_64/exec/arch/x86_64/world_asm.S](loader/fki-ko/x86_64/exec/arch/x86_64/world_asm.S) | Loader or modular FKI input. Use its own Kbuild, headers and target symbol versions. |
| [loader/fki-ko/x86_64/exec/cpu.c](loader/fki-ko/x86_64/exec/cpu.c) | Dispatch FKI host calls on the worker CPU. For the built-in XNUMAPS1 path use linux-overlay, not the modular copy. |
| [loader/fki-ko/x86_64/fki_chan.c](loader/fki-ko/x86_64/fki_chan.c) | Carry channel data between the host and foreign kernel. |
| [loader/fki-ko/x86_64/fki_common.c](loader/fki-ko/x86_64/fki_common.c) | Loader or modular FKI input. Use its own Kbuild, headers and target symbol versions. |
| [loader/fki-ko/x86_64/fki_hostcall.c](loader/fki-ko/x86_64/fki_hostcall.c) | Service the FKI host-call interface. |
| [loader/fki-ko/x86_64/fki_x86_clock.c](loader/fki-ko/x86_64/fki_x86_clock.c) | Provide the x86 clock data used by FKI. |
| [loader/fki-ko/x86_64/fki_x86_contig.c](loader/fki-ko/x86_64/fki_x86_contig.c) | Manage the contiguous memory backing the loan. |
| [loader/fki-ko/x86_64/fki_x86_exec.c](loader/fki-ko/x86_64/fki_x86_exec.c) | Loader or modular FKI input. Use its own Kbuild, headers and target symbol versions. |
| [loader/fki-ko/x86_64/fki_x86_module.c](loader/fki-ko/x86_64/fki_x86_module.c) | Loader or modular FKI input. Use its own Kbuild, headers and target symbol versions. |
| [loader/xnu-ko/adt.c](loader/xnu-ko/adt.c) | Construct the Apple device tree passed to XNU. |
| [loader/xnu-ko/linux64_services.c](loader/xnu-ko/linux64_services.c) | Loader or modular FKI input. Use its own Kbuild, headers and target symbol versions. |
| [loader/xnu-ko/xnu_boot.c](loader/xnu-ko/xnu_boot.c) | Prepare XNU boot data from the selected payload and boot parameters. |
| [loader/xnu-ko/xnu_loader.c](loader/xnu-ko/xnu_loader.c) | Validate the incoming image and orchestrate the xnu.ko handoff. |
| [loader/xnu-ko/xnu_machine.c](loader/xnu-ko/xnu_machine.c) | Supply x86 platform state to the loader. |
| [loader/xnu-ko/xnu_payload.c](loader/xnu-ko/xnu_payload.c) | Handle the XNU payload on the Linux module side. |

## 06 Host

| File | Purpose and result |
| --- | --- |
| [display.py](display.py) | Verify the mailbox. Owner output mode calls astra-display.py and produces the executable and both receipts. |
| [host/reference/host.c](host/reference/host.c) | Host service component. Runtime or reader tests consume these inputs before the guest starts. |
| [host/service/eight.c](host/service/eight.c) | Handle verified volume reads for the md0 service. |
| [host/service/main.c](host/service/main.c) | Start the host reader service with its chosen device backend. |
| [host/session/md0_deferred.c](host/session/md0_deferred.c) | Manage deferred md0 requests and completion. |
| [host/session/md0_session.c](host/session/md0_session.c) | Track reader start, readiness and shutdown. |
| [host/tests/fb/fake-fbdev.c](host/tests/fb/fake-fbdev.c) | Host service component. Runtime or reader tests consume these inputs before the guest starts. |
| [host/tests/fb/fb-test.c](host/tests/fb/fb-test.c) | Host service component. Runtime or reader tests consume these inputs before the guest starts. |
| [host/tests/fb/run.sh](host/tests/fb/run.sh) | Build and exercise the framebuffer backend with fake devices and sanitizer checks. |
| [host/tests/md0-ready/driver.c](host/tests/md0-ready/driver.c) | Host service component. Runtime or reader tests consume these inputs before the guest starts. |
| [host/tests/md0-ready/fake-rootd](host/tests/md0-ready/fake-rootd) | Simulate reader timing and failures in host tests only. |
| [host/tests/md0-ready/run.sh](host/tests/md0-ready/run.sh) | Run the readiness deadline test against a simulated reader and verify the exit status. |
| [host/tests/reader-identity/identity.c](host/tests/reader-identity/identity.c) | Host service component. Runtime or reader tests consume these inputs before the guest starts. |
| [host/tests/reader-identity/run.sh](host/tests/reader-identity/run.sh) | Use synthetic media to verify that the reader stays tied to the checked volume. |

## 07 Media

| File | Purpose and result |
| --- | --- |
| [fusion/boot/grub-recovery.cfg](fusion/boot/grub-recovery.cfg) | Define the seven Recovery menu entries and their Linux boot parameters. |
| [fusion/boot/grub.cfg](fusion/boot/grub.cfg) | Development menu template for the existing platform. |
| [fusion/boot/init](fusion/boot/init) | Start the platform, mount its Linux services and hand off to the selected controller. |
| [fusion/controller/console.py](fusion/controller/console.py) | XNULINUX, OpenAI Codex. |
| [fusion/controller/platform.py](fusion/controller/platform.py) | XNU Fusion platform console and Recovery media checks (Astra 1). |
| [fusion/controller/terminal.py](fusion/controller/terminal.py) | Submit one loader request and supervise the selected session. Recovery uses md0 and COW. |
| [fusion/devices/fb/build.sh](fusion/devices/fb/build.sh) | Compile the verified reader sources to one host executable. Use display.py to also get receipts. |
| [fusion/devices/fb/fbdev.c](fusion/devices/fb/fbdev.c) | Manage Linux framebuffer and input device access. |
| [fusion/devices/fb/host-fb.c](fusion/devices/fb/host-fb.c) | Present guest pixels and handle host input using the framebuffer backend. |
| [fusion/recipes/astra-display.py](fusion/recipes/astra-display.py) | Owner component build of the one Recovery md0/display/HID reader. |
| [fusion/recipes/astra-env.sh](fusion/recipes/astra-env.sh) | Clear inherited toolchain and Kbuild overrides in the calling recipe. |
| [fusion/recipes/astra-owner-build.sh](fusion/recipes/astra-owner-build.sh) | Check host tools and drive the original owner build from the pinned base, resolved configuration and parent medium. |
| [fusion/recipes/astra-xnu-module.sh](fusion/recipes/astra-xnu-module.sh) | Use the target Kbuild output and verified XNU inputs to produce xnu.ko and a pair receipt. |
| [fusion/recipes/compose-astra-source.sh](fusion/recipes/compose-astra-source.sh) | Combine the pinned zen-kernel tree with all 54 overlay members and verify the source digest. |
| [fusion/recipes/make-astra-media.py](fusion/recipes/make-astra-media.py) | XNU Fusion Astra 1 ISO from the build.100UHhXH ISO and a new bzImage. |
| [fusion/recipes/make-r112-stage.py](fusion/recipes/make-r112-stage.py) | Derive an R112 owner stage from the reviewed URET owner stage (Visv5leu). |
| [fusion/recipes/make-usb-image.py](fusion/recipes/make-usb-image.py) | Combine the approved ISO and an empty data area into a regular image file for local use. |
| [fusion/recipes/r112_guard.py](fusion/recipes/r112_guard.py) | Validate prerequisites shared by the R112 recipes and stop on inconsistencies. |
| [fusion/recipes/r112_profile.py](fusion/recipes/r112_profile.py) | Select the boot profile and stamp controller and init settings. |
| [fusion/recipes/resolve-physical-config.sh](fusion/recipes/resolve-physical-config.sh) | Merge linux-base.config with the physical options and check the resolved Kbuild configuration. |
| [fusion/recipes/tree-digest.py](fusion/recipes/tree-digest.py) | One SHA-256 for a whole source tree. |
| [fusion/recipes/verify-module-parent.py](fusion/recipes/verify-module-parent.py) | Verify the used inputs of Miko's completed Astra build, without reading media. |
| [fusion/tests/boot-chain-test.py](fusion/tests/boot-chain-test.py) | Real execution path of the owner init and controller, from launch(). |
| [fusion/tests/bridge-test.py](fusion/tests/bridge-test.py) | ttybridge.py, tty-timeline.py and receipt.py against scripted guests. |
| [fusion/tests/display-package-test.py](fusion/tests/display-package-test.py) | Display pin and ELF closure checks using existing real host ELF bytes. |
| [fusion/tests/geometry-test.py](fusion/tests/geometry-test.py) | Check synthetic media geometry and partition boundaries before any real image is used. |
| [fusion/tests/io-service-match-test.py](fusion/tests/io-service-match-test.py) | Run the candidate's actual doServiceMatch body against deterministic host doubles. |
| [fusion/tests/module-contract-test.py](fusion/tests/module-contract-test.py) | GPT-6 (OpenAI Codex), simulated table/recipe checks only. |
| [fusion/tests/monterey-layout.py](fusion/tests/monterey-layout.py) | Owner-side 21G83 inventory. |
| [fusion/tests/monterey-root.py](fusion/tests/monterey-root.py) | Private host check using the packed md0 library. |
| [fusion/tests/pair-validation-test.py](fusion/tests/pair-validation-test.py) | Tiny read_pair checks. |
| [fusion/tests/platform-test.py](fusion/tests/platform-test.py) | controller/platform.py on synthetic media in private temporary files. |
| [fusion/tests/relay-test.py](fusion/tests/relay-test.py) | console.py relay: pump() end cases and the standalone main() contract. |
| [fusion/tests/repack-test.py](fusion/tests/repack-test.py) | Preflight repack of the Visv5leu runtime archive with the prepared. |
| [fusion/tests/rtc-contract-test.py](fusion/tests/rtc-contract-test.py) | Compile the actual wait decision and platform queries with small host doubles. |
| [fusion/tests/runtime-closure-test.py](fusion/tests/runtime-closure-test.py) | The real Astra initramfs can run what init and the console need. |
| [fusion/tools/receipt.py](fusion/tools/receipt.py) | Range and first-stop receipt for one R112 candidate KVM boot. |
| [fusion/tools/tty-timeline.py](fusion/tools/tty-timeline.py) | Timeline of one bridged KVM attempt, rebuilt from RUN/tty.timed alone. |
| [fusion/tools/ttybridge.py](fusion/tools/ttybridge.py) | Host terminal bridge for the private KVM guest (development evidence). |

## 08 Debug

| File | Purpose and result |
| --- | --- |
| [diagnostics/kc/historical/branches.c](diagnostics/kc/historical/branches.c) | Native read-only branch decoder for the pinned Capstone library. Historical layout only; KC remains HOLD. |
| [diagnostics/kc/historical/branches.py](diagnostics/kc/historical/branches.py) | Classify decoded reference targets and check the marker fixture. Historical layout only; KC remains HOLD. |
| [diagnostics/kc/historical/build.sh](diagnostics/kc/historical/build.sh) | Build the historical parser against exact loader source inputs. Historical layout only; KC remains HOLD. |
| [diagnostics/kc/historical/chains.py](diagnostics/kc/historical/chains.py) | Read format 11 fixups and classify external names. Historical layout only; KC remains HOLD. |
| [diagnostics/kc/historical/compile-branches.sh](diagnostics/kc/historical/compile-branches.sh) | Build and check the pinned native decoder. Historical layout only; KC remains HOLD. |
| [diagnostics/kc/historical/integrated.sh](diagnostics/kc/historical/integrated.sh) | Repeat the historical read-only comparison with verified local prerequisites. Historical layout only; KC remains HOLD. |
| [diagnostics/kc/historical/inventory.py](diagnostics/kc/historical/inventory.py) | Inspect owner-supplied KC file structure, UUIDs and prelink metadata. Historical layout only; KC remains HOLD. |
| [diagnostics/kc/historical/kcselect.py](diagnostics/kc/historical/kcselect.py) | Select profiles and fail closed if collection admission is not proven. Historical layout only; KC remains HOLD. |
| [diagnostics/kc/historical/layout.py](diagnostics/kc/historical/layout.py) | Compare actual kernel and collection geometry. Historical layout only; KC remains HOLD. |
| [diagnostics/kc/historical/r112-branches-review.py](diagnostics/kc/historical/r112-branches-review.py) | Compare branches against the original R112 link. Historical layout only; KC remains HOLD. |
| [diagnostics/kc/historical/read-payload.c](diagnostics/kc/historical/read-payload.c) | Historical fixture for the loader payload parser. Historical layout only; KC remains HOLD. |
| [diagnostics/kc/historical/recovery-compatibility.py](diagnostics/kc/historical/recovery-compatibility.py) | Inspect original startup metadata from local verified Recovery input. Historical layout only; KC remains HOLD. |
| [diagnostics/kc/historical/tests.py](diagnostics/kc/historical/tests.py) | Historical negative KC selection and metadata tests. Historical layout only; KC remains HOLD. |
| [diagnostics/maps/maps-host-check.c](diagnostics/maps/maps-host-check.c) | Model dispatch and failed switches in userspace. The test returns fails=0 when all four cases hold. |
| [diagnostics/maps/maps-reason.patch](diagnostics/maps/maps-reason.patch) | Apply to linux-overlay with patch -p1 in a separate copy. Add a single debug refusal record without changing the return code. |
| [diagnostics/maps/media.patch](diagnostics/maps/media.patch) | Packaging delta for the diagnostic FKI. Applies to a copy of fusion with -p1. Requires matching local owner receipts. |
| [diagnostics/maps/test.sh](diagnostics/maps/test.sh) | Check the exact CPU patch in temporary storage and run four synthetic dispatch cases. |
| [diagnostics/uret/active-stack.patch](diagnostics/uret/active-stack.patch) | Separate unadmitted FKI active-stack proof and URET diagnostic proposal. Dry-run and Kbuild syntax only. |
| [diagnostics/recovery/reason-codes.patch](diagnostics/recovery/reason-codes.patch) | Read-only URET, MM commit and interval replacement rejection reasons. Unadmitted; exact-context dry-run and owner Kbuild still required. |
| [diagnostics/recovery/test-patch.sh](diagnostics/recovery/test-patch.sh) | Exact-context dry-run of the recovery predicate diagnostic patch; does not edit source or build a kernel. |

## 08 Tests

| File | Purpose and result |
| --- | --- |
| [tests/hfs.py](tests/hfs.py) | Check Finder metadata field widths and round trips against the restored HFS source. |
| [tests/sidt.py](tests/sidt.py) | Compare SIDT decoder cases and invalid operands with the restored trap handler. |

## Guide

| File | Purpose and result |
| --- | --- |
| [check-clone.py](check-clone.py) | Run the offline acceptance sequence. Expect host results and a separate list of unresolved build inputs. |
| [source-map.py](source-map.py) | Look up a path in the source tree and list its stage, role and compile consumers. |
