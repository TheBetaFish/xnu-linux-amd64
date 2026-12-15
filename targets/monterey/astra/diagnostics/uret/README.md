# Unadmitted active-stack candidate

The MAPS diagnostic owner run of December 15 reached the original Apple launchd, then failed in XNUURET1 dispatch with -EINVAL, sequence 51590. No MAPS refusal was reported. This does not establish that the earlier XNUMAPS1 problem is resolved.

[active-stack.patch](active-stack.patch) is a proposed correction and more precise refusal diagnostic, not a runtime-qualified fix. XNU can switch between threads sharing a pmap without a new MAPS call. An outstanding delivery window might then belong to a different thread. The proposed code requires both landed views, restored MM, a real kernel hostcall, matching CR3, valid current thread state, a guarded nonaliasing private stack and absence of pending injection before retiring the old window. The direct MAPS and URET admission tests remain intact. The extra URET diagnostic identifies the first failed predicate without dumping addresses.

The two modified translation units passed syntax checks under the original Kbuild compiler flags with the revised header. No object, link, image or guest run was produced for this candidate. Runtime ownership, sequencing, false-positive retirement, recall and fault regressions remain open. Review the exact caller predicates and prove the hypothesized lifetime error before admission. The active overlay is unchanged.

The following command checks the patch against the published base without changing it. Run from the Astra directory.

```sh
patch --dry-run --batch --fuzz=0 -p1 -d linux-overlay < diagnostics/uret/active-stack.patch
```

The patch is against the HFS baseline, before the separate MAPS diagnostic overlay. Do not mix its output with old binding identities. This is not an owner build instruction.
