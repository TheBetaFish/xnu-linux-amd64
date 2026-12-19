# FKI Recovery rejection review — 2026-12-19

Static source review of the December 15 owner evidence. This is not a boot result, a kernel fix, or qualification. No active kernel source, diagnostic patch, owner artifact, or historical source manifest was changed by this review.

## Evidence boundary

The retained owner record identifies two different first failures:

- Latest diagnostic pair: `XNUURET1`, sequence 51590, `-EINVAL`, before mount-phase-1. No MAPS refusal marker was emitted.
- Earlier best-progress pair: `XNUMAPS1`, sequence 120043, `-ESTALE`, after original Monterey launchd announced data protection.

The latest URET result does not resolve the earlier MAPS failure. Keep the exact booted source, XNU, module, and Linux identities paired; do not infer that one failure replaced or fixed the other.

## URET: source-level finding

Relevant active source:

- `linux-overlay/arch/x86/kernel/fki_cpu.c`
- `linux-overlay/arch/x86/kernel/fki_interval.c`
- `linux-overlay/drivers/fki/x86_64/exec/cpu.c`

Observed control flow:

1. `fki_cpu_user_deliver()` redirects a CPL3 exception/interrupt through Monterey's `ks_dispatch_user`, sets `c->user_window = true`, and records the stack base in `c->user_kstack_base`.
2. During exit classification, the current implementation clears `user_window` only if the saved RSP is within the same recorded stack's four-page range.
3. `fki_interval_user_return()` eventually calls `fki_cpu_user_load()`. Its initial admission predicate rejects any `c->user_window` with `-EINVAL`.
4. The existing active-stack helper `irq_stack_pages()` independently checks the live XNU CPU-data/thread/stack relationship, verifies the current stack's pages and aliases, and (for kernel mode) checks the saved RSP against the active stack's usable bounds.
5. XNU may switch to another thread sharing the same pmap without issuing a MAPS hostcall. Therefore, the next hostcall can be on a valid active stack different from the stack recorded at CPL3 delivery. The old equality-to-recorded-stack test would leave `user_window` set, and URET would reject it.

This is a credible explanation for the `-EINVAL`, not a proven explanation of the owner run. The existing unadmitted `diagnostics/uret/active-stack.patch` proposes to retire the flag only after a real hostcall has landed, the MM is restored, both view TLB receipts are complete, the pair is still published, and the active stack plus saved-state pages pass validation. Its `irq_stack_pages()` call does include the saved-RSP range check; that condition must not be dropped.

### URET candidate review

The patch's positive path is deliberately narrow: HOSTCALL slice, non-revoked interval, both views present, drained pair, kernel view still the entry view, user view published, kernel mode, no pending handler/injection, event reason, expected CR3/GS/selectors/IF, a validated current thread stack, and a saved-state range that does not alias the active stack pages.

Before admission, test at least:

- **Positive, same stack:** preserve current behavior; a valid RSP in the recorded stack retires the window.
- **Positive, switched thread:** current thread/CPU-data/active-stack identities agree, RSP is in the new stack's usable range, stack pages are private and nonaliased, and the old delivery stack differs. Retire only after landing.
- **Negative, out-of-range RSP:** leave the window set.
- **Negative, stack alias or invalid ownership:** leave the window set.
- **Negative, stale/unpublished view, unlanded pair, revoke, abandoned exit, wrong CR3/GS, pending handler or injection:** leave the window set.
- **Follow-through:** only the positive cases may proceed to URET, which must still pass all saved-state, selector, RFLAGS, lower-half address, and loan-page checks.

The patch's diagnostic split of the early `fki_cpu_user_load()` -EINVAL predicates is useful. It does not instrument every earlier `fki_interval_user_return()` gate; preserve the interval's owner, sequence, phase, CPU, MM and pair checks as separate possible rejection points.

## MAPS: exact -ESTALE branches

The active `BH_BSP_MAPS_CALL` dispatcher has a direct generation check before calling `xnufusion_mm_switch_task()`. If it passes, the call enters `commit_kernel_view()`. Its `-ESTALE` possibilities include:

- Binding owner/lease/generation/epoch/interval mismatch, or a non-increasing view sequence.
- A synchronous Idle-end/root relationship mismatch.
- Missing or changed CPU ownership generation, loan identity, or dynamic-start boundary.
- A post-import race changing the binding, prior view pair, holder, generation, interval, epoch, or sequence.
- `fki_interval_replace_view()` rejecting the exact servicing slot, sequence/flush receipt, lease/MM identity, prior view pair, CPU, user-mode/window state, or CR3 identity.

The retained `maps-reason.patch` distinguishes the dispatcher's direct generation rejection from a call into the MM switch and records useful read-only interval/CPU predicates. It does **not** identify which nested `commit_kernel_view()` or `fki_interval_replace_view()` stale predicate returned `-ESTALE`. A service check that returns zero after the failure only says the service sequence remained valid; it does not prove the view commit was valid.

### Interval replacement: source-level stale predicate split

The current `fki_interval_replace_view()` implementation has two distinct ways to return `-ESTALE`:

1. **Slot/epoch admission via `owner_locked()`:** the handle does not resolve to a live slot, the slot is free, the supplied epoch is zero, or the slot generation differs. Owner mismatch and wrong-CPU execution are separate `-EPERM` and `-EXDEV` outcomes, respectively.
2. **Committed-view identity predicate:** any of the following is true: the servicing sequence differs; the flush receipt does not equal that sequence; the lease pointer, binding pointer, map generation, or task-MM pointer differs; the currently published kernel/user pair differs from the supplied old pair; the recorded view CPU differs; the CPU is in user mode or still marked in a user window; or the CPU's foreign/kernel/user CR3 fields do not describe the supplied old pair.

These should not be collapsed into one diagnostic boolean. If a follow-up owner run still reports only the nested replacement's `-ESTALE`, use a compact first-failure reason code for (a) slot/epoch resolution, (b) sequence, (c) flush receipt, (d) lease/binding/map-generation/task-MM tuple, (e) old view-pair identity, (f) view-CPU identity, (g) user-mode/window state, and (h) each CR3 relationship. Record the relevant sequence values and boolean match results, not pointer values, physical/virtual addresses, or page contents. Keep the original return code and control flow unchanged.

This is a static decomposition of the current source, not evidence that any particular predicate failed in the December 15 run. The MM-side `commit_kernel_view()` checks remain a separate earlier/later diagnostic stage and must retain their own reason codes; do not infer an interval-replacement reason from a generic `-ESTALE` returned by the enclosing operation.

Next diagnostic, if the existing receipt is insufficient: add stage-specific, failure-only reason codes at the exact `-ESTALE` exits in the MM commit and interval replacement. Keep logs address-free; do not change return values, ordering, locks, sequence handling, or admission. Re-run only with the exact owner-paired artifacts and preserve the first failure plus preceding transition.

## Decision

- Do not admit `active-stack.patch` on syntax checks alone.
- Do not change or bypass URET/MAPS admission checks.
- Do not combine the URET candidate with the MAPS diagnostic overlay unless the exact base and resulting identities are independently recorded.
- Owner-controlled Kbuild, relink, media, and guest execution remain required for runtime evidence.
- KC, DIRECT, physical Fusion, Hosted, and graphical Recovery remain HOLD.

This review is source reasoning only. No kernel build, KUnit run, module load, guest boot, or owner-media test was performed.
