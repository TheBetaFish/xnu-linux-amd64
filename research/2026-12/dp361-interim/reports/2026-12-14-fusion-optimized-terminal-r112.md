# R112: A working Fusion Darwin terminal in 12.787 seconds

December 14, 2026. A continuation of the same R112 functional milestone, not a new numbered result.

**XNU for the PC.** Adapt XNU to the PC, not the PC to the Mac.

This morning we reached our first interactive Darwin terminal through Linux and FKI. We were delighted to get the prompt. We were less delighted by the two thirty-second pauses on the way there. Both pauses are now absent in the observed startup path. The next owner-built development image reached a complete prompt 12.448396 seconds after GRUB selection, returned the exact result of an actual command and displayed the next prompt at 12.787253 seconds.

This is one private Intel QEMU/KVM run, measured on the host receive clock. Not a physical power-on-to-desktop benchmark, not Apple launchd, not a public release.

## One continuous boot

GNU GRUB loads Liquorix Linux and its initramfs. Linux stays alive, owns hardware and supplies resources through FKI. Monterey XNU completes startup and memory publication, mounts the HFS+ root, executes the project-owned signed PID 1, exchanges Mach messages and starts a PTY. The child executes the Darwin shell. Real Darwin child processes execute commands and read files. No second bootloader or separate conventional VM is intended as part of the product architecture. KVM is the present isolated test environment. R94 standalone graphics are independent evidence, not a Fusion GUI result.

## Measurements

| Event | Host seconds after GRUB Enter |
| --- | ---: |
| Hardware initialization marker | 3.499786 |
| Preparing FKI | 4.414868 |
| Starting XNU (loader line) | 4.651890 |
| Beringia CPU 0 | 10.548395 |
| mcache | 10.612602 |
| Last network initialization marker | 11.770814 |
| Positive IOBSD match | 11.773717 |
| md0 root | 11.779415 |
| HFS mount | 11.835708 |
| Starting Darwin | 11.973408 |
| PID 1 Mach IPC | 12.168030 |
| Complete first prompt | 12.448396 |
| External test sends command | 12.448610 |
| Exact response and next prompt | **12.787253** |

The first R112 shell banner was observed at 69.284564 seconds from Linux start. Two earlier intervals accounted for 60.053535 seconds. November standalone measurements accounted for roughly ninety seconds across calendar and BSD root waits. The clock domains and start/finish boundaries differ, so there is no exact speedup ratio. The new run includes real command execution. Both nominal thirty-second waits did not recur. The 8-15 second physical target remains to be tested on real PCs.

## Removing the causes, not shortening the deadlines

Monterey IOKitInitializeTime waits for RTC and NVRAM resources before initializing the calendar. The owned Beringia platform already publishes the actual RTC and obtains wall time through the Linux host service. Its particular loader and platform contract intentionally lacks an NVRAM backend; no fabricated controller or empty options node is supplied. The correction retains the real RTC match and its platform identity and omits only the optional, impossible NVRAM match in the verified combination. Unknown, conflicting or NVRAM-capable configurations retain the original wait. The observed boot records the IORTC match, explicit no-backend decision and actual calendar consistent with the boot time. CPU-to-mcache took 64.208 ms. Future Recovery and installer consumers may need genuine NVRAM support; this development exception is not a general policy.

IOKitBSDInit publishes IOBSD; IOFindBSDRoot waits for a matching-completion property, not mere existence. The old producer recorded the resource-key snapshot only with a nonempty candidate set. A valid completed empty match could leave the property absent. The correction records the keys after a valid stable eligible IOResources pass, including an empty successful set, without confusing allocation failure, incomplete work, catalogue changes, inactive services or module stalls with success. Other resource services and normal driver matching retain their contracts. The actual boot records a completed empty pass with IOBSD and then a positive IOFindBSDRoot match. Last network marker to positive match took 2.902 ms. No !BSD timeout, then md0 and HFS mount. Original required waits remain intact.

## Console and build continuity

The first terminal duplicated bytes through kernel logging and interactive output, splitting prompts and commands. The combined development change separates the Linux diagnostic stream and interactive console. Early messages and actual failures are retained; after SEAL the interactive stream uses the existing chan0. Refused bytes are not treated as successfully delivered. The controller keeps reader and relay ready before submitting start. The generator has explicit development and production profiles, and refuses production packaging without compatible root, init, console and shell. Physical display/input, complete production diagnostic separation and release remain open.

Six original XNU compilation units were reproduced, then changed: BSD init, IOKit time, platform expert, BSD root discovery, service matching and Beringia platform integration. 1,112 of 1,118 link inputs remain unchanged. No undefined symbols; segment protections and 52 ASSYM definitions preserved. Actual final image and binding were regenerated, not inferred from old offsets. Linux configuration is unchanged. Owner image build, matching module and MODPOST passed; six FKI imports; four retained objtool warnings with empty delta. BIOS and UEFI El Torito entries and five payloads were read back. The runtime archive retained 90 members, owner archive three. Rollback manifests were checked without restoration.

## A bug in our measuring tool

The automatic timeline initially rejected the probe: a private host PTY inserted CR before every LF. We retained that failed record. The entire 4,713-byte serial stream maps to the 4,788-byte timed output by exactly 75 such insertions. A separate read-only replay reuses the recorded monotonic timestamps and original command recognizer over the real serial bytes. It proves the exact nonce response followed by the complete next prompt. The independently repeated replay gives the same 12.787253294 seconds. This is evidence for this run, not retroactive alteration of the failed original test.

The new host bridge disables that private PTY output processing before fork. Its retained isolated test went from 37/39 to 39/39, with 476/476 final output bytes. This correction is prepared for a successor, not already live-qualified. The development shell exited status zero, but Darwin PID 1 intentionally remained alive. QEMU then exited on SIGINT with rc0. No Ctrl-] request or provider drain/grant return was observed. A clean shell exit and successful outer process exit are not a proof of controlled kernel withdrawal.

## Independent component evidence

| Check | Recorded result and scope |
| --- | --- |
| RTC/NVRAM decision | 2 x 25 simulated registry/controller/RTC/calendar scenarios |
| IOResources match | 24 simulated host scenarios, actual candidate function body |
| Linux worker | Parent reproduced, changed objects checked, 69 RX identities |
| XNU link | Six changed slots, 1,112 unchanged, zero undefined symbols |
| Cloud relay / boot chain / bridge | 13/13, 39/39, 36/36 in isolated fixtures |
| Packaged component replay | 39/39 against retained archive members and init |
| Successor host PTY | 39/39 isolated, not a new runtime result |
| Actual owner KVM receipt | 15/15 hash entries and independent replay |
| Loader placement | LOADER_RANGE_VERIFIED |
| Actual runtime | PID1, Mach IPC, PTY, distinct command response, HFS commands, session exit 0 |

No test above qualifies SMP, physical hardware, independent Hosted execution, Recovery, production DIRECT or distribution. Earlier synthetic PMAP, nested mapping and user-return tests retain their original scope. No new numbering or protection/qualification closure.

## Reproduction and identities

Linux 7.3.5-lqx2-p01-dev (upstream 093781a37fe2de7f455949068c46dfa4105c9222); Monterey XNU 8020.140.41 (27b03b360a988dfd3dfdf34262bb0042026747cc); FKI ABI 5, wire ABI 9. Private development KVM: host CPU, two Linux vCPUs, one XNU BSP, 1216 MiB and 256 MiB loan. The actual combined stage includes cleanup and both wait fixes. It is not a clean-source rebuild kit. The retained internal Cookbook records parent, build inputs, generated artifacts, exact commands, independent tests, negative receipts and rollback. No old build recipe should be repeated on the new active output. A fresh independent clean-source build remains open.

| Artifact | SHA-256 |
| --- | --- |
| Linux image | fe4c4cf53a57b1f43f829634964e7c2ebaae3df18b746093c8ec464e74581b2e |
| Linux config | e9d690b710703e4c4739350f18ebe0a226da3e2e4de528cb06cb9282c6a5260f |
| XNU Mach-O | b841a0205a1da8cf94722611857ecca766141186e0d65a7668624d4b2b6f6d90 |
| Loader object | 3c846675e6e92643f839529856902b91920fea48b7c46a8eb429d72e5bc62219 |
| XNU module | a9892d091e46510224fd25aca36e35d1b466f1cdd29ba0f3b1e112cb3ffd6e28 |
| Binding | 2bb1028be323b8ccdb1ff27b835c7586e5bd00d81e5cd6eace26d50a8374548f |
| HFS root | 0de76801b53ab815a9d381e6c9e2c7cfd8f1bb4f9a5b397808951237ac34a7c2 |
| ISO | 5c6e54baadb90fe1accd2c495ca64efc94f85d415bde7a4a5aecc25439f09adb |
| Boot manifest | 9a873092e9933ce026a188745c517463d9fe0e53c417fc19e51efa10f1d6de2e |

Linux build ID 4935f738ac0eb2d220c87887c777463668e6ab2b; module build ID e16905bdc56a50b20b537753ca088cee67c7b527. All corresponding input and runtime identities remain separate from the earlier successful image.

## Next: XNU Fusion Astra 1

Preserve the optimized Nova baseline. Finish the live console stop/drain and test actual physical display, keyboard and timing. The next owner-approved generation targets the original Monterey Recovery userspace. One ISO, multiple modes: with missing or invalid external Recovery media, the local diagnostic console explains the issue and allows a new choice; with valid compatible user-provided media, prepare the actual reader before XNU starts. Development raw root is retained as a private regression, not a product. Recovery preparation, mount, actual Apple PID 1, real display/input, Terminal, Disk Utility and network are distinct evidence gates. The reader may need substantially longer than a small raw test root; a maximum readiness deadline is not a fixed delay. Metal acceleration is a separate qualification after usable graphics.

The later installer must let the actual user choose a specific target disk and explicitly approve writes. Test on disposable images, keep other disks and boot media safe, preserve ordinary GNU GRUB, and prove automatic continuation across legitimate installer reboots and independent cold boot without USB. UEFI and Legacy/Libreboot are distinct qualification routes. Version compatibility, original Apple userspace and storage services are open engineering dependencies, not promised working features.

Finish the ISO builder and publish a coherent legally redistributable source package, patches, configurations, recipes, reproducible instructions and corresponding source when distributing binaries. Proprietary Apple inputs remain independently supplied; no proprietary payloads are included in the public project. No release date or native acceleration claim.

The maintainer reports three implementation revisions, with Astra and Claude working alternately. Claude Opus supplied the implementation revisions; Astra prepared and reviewed the task, and GPT performed integration and independent evidence review. Miko ran the image build and KVM test. The maintainer Miko executed the owner build and test. Claude Opus supplied the implementation revisions, OpenAI Codex GPT-6 completed independent integration and evidence reconciliation, GPT-6.2 repeated the read-only review. Astra prepared the optimization and subsequent Recovery specification. Credit AFK-surf/xnulinux, Beringia, the external x86_64 port, Apple XNU, Linux/Liquorix and GNU GRUB. See the [original R112 terminal report](2026-12-14-fusion-first-darwin-terminal-r112.md). All original evidence, including negative observations, remains preserved.
