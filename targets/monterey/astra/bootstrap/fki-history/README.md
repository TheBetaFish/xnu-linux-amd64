# FKI and loader source history

Run these commands from targets/monterey/astra. Python 3.11 and GNU patch suffice.

```sh
python3 -IB bootstrap/fki-history/replay.py
python3 -IB bootstrap/fki-history/replay.py --stage Visv5leu --out "$HOME/astra-terminal-source"
```

The first command checks every step in temporary storage. The second also saves the chosen source in a new directory once all steps pass. Compare its linux-overlay and loader directories with the current versions to review a change.

Each patch goes from the previous row to the named row. The script walks backward from the checked-in R112 files with zero fuzz. [history.json](history.json) lists the 52 Linux overlay files, 44 loader files and one binding template. Each digest covers sorted SHA-256 lines with two spaces before the relative path and a final newline. The NVRAM patch matches the separate loader repack after adjusting its directory prefix. Early rows use the common pre-repack loader sources. The recorded per-build loader lists resume at UQFNb8Sa.

These are historical sources for review. Some stages stopped during boot. Equal digests apply only to this source set. XNU, generated headers and media can still differ. The template preserves changes in validation code with linked values removed. Never mix these snapshots with a current kernel or reuse another image's generated headers. Use the [current recipes](../../STAGES.md) for development. DIRECT and KC remain on hold.

| Stage | Forward patch | Change |
| --- | --- | --- |
| pair | None | Built-in loader contract before the DIRECT worker changes. Source baseline only. |
| direct | [01-direct.patch](01-direct.patch) | Worker ownership, service lifetime and stop receipts. |
| kaby | [02-kaby.patch](02-kaby.patch) | Kaby Lake CPU state and admission diagnostics. |
| LmkeBzZP | None | Serial parity parent. Same public files as kaby. |
| 05vHgiWk | [04-05vHgiWk.patch](04-05vHgiWk.patch) | Keep the first failed interval and its event context. |
| 4aAdygHg | [05-4aAdygHg.patch](05-4aAdygHg.patch) | Locate the early debugger stop in the pinned view. |
| iQxHhMuU | [06-iQxHhMuU.patch](06-iQxHhMuU.patch) | Account for the typed allocation sections. |
| iBaeU7z4 | None | Zone lifetime update. No change in this source set. |
| DxeQkYxO | None | Startup lifetime and sysctl update. Same source set. |
| glgjAkKe | [09-glgjAkKe.patch](09-glgjAkKe.patch) | Trace static page ownership using loan-relative indices. |
| Og6GwoE2 | [10-Og6GwoE2.patch](10-Og6GwoE2.patch) | Linux owns the live descriptor tables. |
| nvram | [11-nvram.patch](11-nvram.patch) | Loader only. Omit the empty /options node without an NVRAM backend. |
| UQFNb8Sa | [12-UQFNb8Sa.patch](12-UQFNb8Sa.patch) | Record the predicate that rejected a mapping. |
| Wt6NSljs | None | Commpage work. Same source set. |
| M6Gn84zB | None | Timer work. Same source set. |
| gzKWHya1 | [15-gzKWHya1.patch](15-gzKWHya1.patch) | Separate user and kernel views for CPL3 transitions. |
| S5inon9h | [16-S5inon9h.patch](16-S5inon9h.patch) | Localize page map and view copy failures. |
| ecKZAjlb | [17-ecKZAjlb.patch](17-ecKZAjlb.patch) | Handle nested shared-region page tables. |
| Visv5leu | [18-Visv5leu.patch](18-Visv5leu.patch) | Match Monterey user return flags. First terminal milestone in this sequence. |
| 100UHhXH | [19-100UHhXH.patch](19-100UHhXH.patch) | R112 console cleanup and wait changes. Current source baseline. |
