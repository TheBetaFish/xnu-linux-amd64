# Recovery handoff

One accepted source change and one short record per experiment. Keep the working baseline intact. Save the commit, command, input identity, result and next decision locally before the next run. Review publication separately. Keep raw serial logs, media, owner identities, machine details and private build outputs outside Git.

| Step | Action and evidence | What follows |
| --- | --- | --- |
| 15 Dec 2026, SIDT | The trap decoder preserves UMIP. The host model checks 1,137 completions and 38 refusals. A stale embedded FKI rejected the first image. | Regenerate and validate the matching built-in FKI whenever the kernel changes. |
| HFS 1065 | The owner boot with the Finder metadata change mounted md0, ran Apple launchd and reached the data-protection notice. XNUMAPS1 stopped at sequence 120043. | Separate the direct generation test from a refusal below the task switch. |
| MAPS instrumentation | Claude supplied a debug-only patch. The owner replayed the FKI worker. The matching pair reader accepted d6426aa9 and refused the earlier image. The marker was verified in the object, vmlinux and decompressed boot payload. | Owner boot reached SIP but failed in XNUURET1 dispatch at 51590 with -22. The earlier MAPS failure is not resolved. |
| URET candidate | [Active-stack proposal](diagnostics/uret/README.md), exact patch dry-run and syntax checks of both changed Kbuild units passed. | Review ownership and negative cases; no runtime evidence or active source change. |
| KC analysis | [Historical read-only tools](diagnostics/kc/README.md), archived sources and syntax checks. | Compatibility and admission remain HOLD; no Apple binaries shipped. |
| Offline recovery | Run the [clean checkout procedure](STAGES.md) to validate the open source, metadata and host models. | Preserve all three IIG holds. Qualify the generated binding inputs and remove dependencies on historical physical layout before claiming an end-to-end rebuild. |

The expanded source check restores five kernel profiles plus the Hosted comparison and verifies 20 FKI stages. The pinned compiler resolved all 1,115 eligible translation units with the recorded layout. The sampled objects were slots 0, 26, 39, 444, 461, 485, 578, 682, 723, 794, 797, 811, 833, 1065, 1084, 1087, 1114 and 1117. All 18 matched. Both original owner links regenerated their four bound headers. The six IPC object hashes matched as well. These are component results. Full builds and graphical boot remain unqualified.

For each new result add one row with the exact command or a link to its recipe, observed output and the first open condition. Record the Git ID in the local run receipt after committing. Recheck changed inputs and consumers. Never infer a working driver from a compiled object.
