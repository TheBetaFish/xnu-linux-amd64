# Which GRUB path produced the screen?

Run `python3 -IB bootstrap/console/check.py` from Astra. It checks source hashes, GRUB changes, member digests and the actual seven menu labels offline. No VM or media is needed. The [desktop report](../../../../../research/2026-12/dp361-interim/reports/2026-12-12-darwin-terminal-and-two-window-desktop.md) shows guest output. The [R112 report](../../../../../research/2026-12/dp361-interim/reports/2026-12-14-fusion-optimized-terminal-r112.md) measures the later Fusion shell.

## Standalone development

1. november/hfs-file-read-01/prepare-fixture.sh records the host-only xpwn build at commit 20c32e5c and the first 39-byte file read. first-user-01 builds a freestanding PID 1 with XNU_BUILD_ROOT set to the historical build root. The sysctl fixture checks read-only HFS behavior. These earlier experiments need their own base HFS files. The names root-reproduced.hfs and root-xpwn.hfs refer to different build records.
2. executable-root/init.S exercises Mach IPC using [the IPC inputs](../parent/README.md). entry.command.json records assembly. run-models.py was a TCG observer. Its GRUB seed loads XNU directly. boot-inputs records 304 external GRUB files, including the two freestanding non-PIE EFI emulation objects. @ROOT@ denotes the build root. The DP083 recipe predates the DP361 kernel.
3. tty/build.py adds serial=3 to that seed, yielding standalone/grub.cfg. GRUB loads /kernel and /root.hfs. session.c runs as /sbin/launchd, opens a PTY and starts dsh. tool.c provides the five child programs. run.py drives the serial test and verify.py checks its receipts.
4. graphics/prepare.py derives fbserial from display/fbterm.c and transport.c. build-desktop.py adds Files and the two desktop transports. The original ten root members survive both additions. The serial path carries guest pixels and input. deskfb and fbterm use /dev/xnu-display. Neither path establishes Apple graphics. The font comes from Ka-Ping Yee via XNU.
5. In a clean scratch copy, graphics/host/build.sh runs from its own directory and builds libscreen.so with GCC, pthreads and XCB. host/check.py tests tiles and events on private Xvfb. live.py and wire.py handle the interactive view. desktop-test.py uses actions.py on private Xvfb. verify-desktop.py checks captures. The display and userspace sources also preserve the earlier combined XCB and root reader.

Historical launchers require their pinned images and bridge. Their lock root is Astra here. Host comments and the screen.py source pin were updated together. The font reader uses the checkout. Guest builds still require the original topology, SDK, tools, kernel, GRUB modules and HFS inputs. Keep local recordings and state files private.

## Linux and FKI

foundation contains Linux-only menus. Three [development packers](../media) share the original FKI entry. The [R112 parent](../parent) separates ttyS0 and ttyS1. r112/tools retains the timed bridge, timeline and receipt reader. tests/bridge-test.py uses a simulated guest. The .in files preserve owner recipes with host, volume or log identifiers unresolved. Do not run them as installers.

The [Astra menu](../../fusion/boot/grub-recovery.cfg) selects Recovery, the development console with darwin.cpio.gz, or maintenance. Install, continue and installed desktop are disabled. About shows credits. Only Recovery uses the separate local Apple environment.
