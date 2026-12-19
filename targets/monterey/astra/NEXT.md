# Resume the Monterey Recovery work

Start in `targets/monterey/astra`. Keep the existing R112 kernel line. Read [STAGES.md](STAGES.md) for the paired identifiers and [EXPERIMENTS.md](EXPERIMENTS.md) for evidence. Use [HISTORY.md](HISTORY.md) to recover a missing input. Run `python3 -IB check-clone.py` after restoring a clone or changing the inputs it checks.

## First unfinished transition

The latest matching MAPS diagnostic owner boot ran original Apple launchd and reported SIP engaged. It then stopped before the mount phase in XNUURET1 dispatch, -EINVAL at sequence 51590. No MAPS reason marker was emitted. The previous data-protection milestone is still the best observed progress. The [separate URET patch](diagnostics/uret/README.md) is syntax-checked, not admitted. Determine which URET predicate failed and review the shared-pmap active-stack hypothesis. Prove positive and negative window-lifetime cases before any owner relink. Do not weaken or suppress the rejection.

### Next diagnostic-only candidate

PR [#3](https://github.com/TheBetaFish/xnu-linux-amd64/pull/3) adds an unadmitted read-only reason-code patch at `diagnostics/recovery/reason-codes.patch`. It distinguishes the early URET -EINVAL predicates and the pre-import, post-import and interval-replacement -ESTALE gates. It does not fix the failure or change admission. Review the patch, then run `bash diagnostics/recovery/test-patch.sh` from this directory before applying it to a separate owner source copy. Build and test only with the matching Linux/XNU/module identities under QEMU/KVM. Keep the prior working pair intact. No owner build or guest result exists for this candidate.

### Previous MAPS failure (retained evidence)

Original 21G83 launchd reached the mount task and announced data protection. The HFS-corrected owner run stopped in FKI dispatch, grant 1, epoch 2, sequence 120043, opcode XNUMAPS1, error -116. The earlier shared-region message did not stop launchd. Neither message establishes the cause of the rejection.

The owner already relinked the diagnostic worker. Confirm that the instrumented Linux ID starts with `d6426aa9`, the XNU hash starts with `e6ef6207` and the module hash starts with `bc3aeda3`. Review [the patch and its inputs](diagnostics/maps). The original goal of that diagnostic was the first `maps rejected` record. The latest owner boot instead produced the URET refusal described above. Preserve the first failure and the immediately preceding transition. Compare the origin of the failure with the predicates in the source. Avoid rerunning earlier unchanged tests.

* Inspect the XNUMAPS1 switch in [cpu.c](linux-overlay/drivers/fki/x86_64/exec/cpu.c). A direct generation mismatch and a rejection inside commit require different fixes.
* Follow [xnufusion_mm.c](linux-overlay/arch/x86/mm/xnufusion_mm.c) and [fki_interval.c](linux-overlay/arch/x86/kernel/fki_interval.c). Compare the XNU sources for slots 662 and 667 in the restored tree. The retained user-window explanation is still a hypothesis.
* Keep checks, ABI 9, UMIP, memory ownership, signing, UUID constraints and SIP intact. Keep KC and DIRECT on hold. The owner handles builds, media, guest runs and publication. Preserve the working terminal build and the last booted pair.

## Record each change

For each experiment record the parent source revision, changed files and hashes, exact commands, tool identities, expected output, observed result and first unresolved action. Save the tested source and recipe together. Update the file index and affected checks. Keep raw logs, private headers, sessions, signing material, Apple payloads, media and binaries outside Git. Test a new local Git bundle in a fresh checkout before retiring an older copy. Keep an independently stored copy so that losing the development machine does not lose the repository.
