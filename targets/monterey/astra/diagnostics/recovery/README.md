# Recovery predicate diagnostics (unadmitted)

This patch is the next owner-test aid for the Monterey Recovery handoff. It does not attempt to fix URET or MAPS. It makes existing rejection points distinguishable without relaxing any admission condition or changing the returned error.

## What it reports

- `XNUURET1 -EINVAL`: identifies the first failed early URET predicate: pair, mode, window, CR3, kernel CS, GS, saved-state range, current-thread state, or saved-state identity.
- `commit_kernel_view -ESTALE`: reports a bitmask at both the pre-import lease/epoch/interval/sequence gate and the post-import race recheck.
- `fki_interval_replace_view -ESTALE`: distinguishes owner/epoch admission from sequence, flush receipt, MM/lease, old kernel/user views, view CPU, user-mode/window, and CR3 identity.

All diagnostics contain reason names or predicate bits only. They do not print pointers, virtual/physical addresses, page contents, register frames, or Apple payload data. Existing error codes, locks, ordering, view publication, flush receipts, URET checks, and admission behavior are preserved.

## Bit assignments

### MM commit

| Stage | Bit | Predicate |
|---|---:|---|
| pre-import | 0 | active lease identity |
| pre-import | 1 | binding generation |
| pre-import | 2 | CPU epoch |
| pre-import | 3 | interval identity |
| pre-import | 4 | sequence is not newer |
| post-import | 0 | active lease identity |
| post-import | 1 | kernel view identity |
| post-import | 2 | user view identity |
| post-import | 3 | holder identity |
| post-import | 4 | binding generation |
| post-import | 5 | interval identity |
| post-import | 6 | CPU epoch |
| post-import | 7 | sequence is not newer |

### Interval replacement

| Bit | Predicate |
|---:|---|
| 0 | servicing sequence |
| 1 | flush receipt sequence |
| 2 | lease/MM tuple |
| 3 | previous kernel view |
| 4 | previous user view |
| 5 | view CPU |
| 6 | CPU is in user mode |
| 7 | user delivery window is still open |
| 8 | foreign CR3 is not the old kernel root |
| 9 | kernel CR3 is not the old kernel root |
| 10 | user CR3 does not match the old user root |

## Apply and test

From `targets/monterey/astra`, inspect the patch and run:

```sh
patch --dry-run --batch --fuzz=0 -p1 -d linux-overlay < diagnostics/recovery/reason-codes.patch
```

The patch is intentionally separate from the existing MAPS and active-stack candidates. Do not combine it with `active-stack.patch`: that candidate changes behavior and still needs independent review. First apply only this read-only diagnostic patch to the exact owner source baseline, rebuild with the matching toolchain and FKI identity, then run under QEMU/KVM. Preserve the first refusal and the immediately preceding transition. Never test an unreviewed module on the host's only machine.

## Qualification

Not runtime-qualified. The patch has not been applied to an owner checkout, compiled, loaded, or run. It is not an admitted production change and does not establish the cause of the December 15 URET refusal or the earlier MAPS refusal.
