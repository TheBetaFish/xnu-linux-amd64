# Fusion reaches late Monterey startup

December 13, 2026. DP361 research, R105-R110. Six verified development observations; not a release.

Yesterday the standalone Darwin kernel could run a terminal and open two windows. Today the work is on the other side of the project: taking the same operating-system family through Linux and FKI instead of booting XNU directly from GRUB. The window on the screen is still the regression target, not the result of today's Fusion tests.

The useful change is that the failures now occur inside late XNU initialization. Six owner-run, isolated GRUB/KVM attempts give a much more concrete picture of what the two kernels still need to agree on.

## How we reached this point

R96-R98 separated recovery-related component work, standalone userspace tests and synthetic ENTRY tests from ordinary Monterey execution. R97 demonstrated the active synthetic ENTRY path in a private KVM guest, with later log-cleanliness review still open. R99 actually linked the loader against the selected development Linux provider, resolved its six imports and submitted the first XNU interval, but that interval failed. R100 subsequently reached accepted Idle and original pmap and VM page bootstrap. R101-R104 completed VM bootstrap, confirmed a typed allocator panic and advanced to the late-read-only zone initialization faults. These are distinct earlier observations, not new result credit.

The [December 12 desktop report](2026-12-12-darwin-terminal-and-two-window-desktop.md) remains the evidence for the real standalone shell, Mach IPC, PTYs and two-window display. None of those observations is promoted to Fusion by this report.

## Today's six observations

| Result | XNU SHA-256 prefix | Linux image prefix | ISO prefix | Observed boundary |
| --- | --- | --- | --- | --- |
| R105 | `cbd16ccb` | `5f050f10` | `c0672675` | Late-startup changes reach MIG initialization. PAGE service rejects a request before seal. Its precise original request is not established. |
| R106 | `d61f3015` | `5882dc69` | `01fb8133` | Static-page retirement retains 233 pages and returns zero; the previous first stop is absent. A new general-protection fault occurs at the LDT initialization boundary. |
| R107 | `d61f3015` | `8e89da5e` | `3a427ee8` | The development image boots Linux, but its contiguous 256 MiB low-memory request fails with ENOMEM in a 1024 MiB guest. XNU does not enter. |
| R108 | `d61f3015` | `8e89da5e` | `3a427ee8` | The same image obtains its grant in a 1216 MiB guest and passes the previous LDT stop. IODTNVRAM panics when starting without a usable backing format. |
| R109 | `d61f3015` | `8e89da5e` | `437994f2` | A loader-only repack no longer advertises the unbacked NVRAM node. The earlier panic is absent; the next recorded failure is a PMAP publication refusal before seal. |
| R110 | `d61f3015` | `e9eb6eba` | `d777b7a9` | The diagnostic provider build identifies the exact failed import check, idle-rights. The rejected view remains unpublished. The producer of the requested mapping is still unknown. |

The hashes above are prefixes, not Git revisions. The two R107/R108 runs used the exact same ISO. R109 changed the loader packaging without rebuilding Linux or the Monterey Mach-O. R110 retained that Monterey image and loader module while changing the provider's rejection diagnostics. No clean full Linux rebuild was required. No QEMU exit code alone is counted as a working operating system.

## Memory lifetime, CPU state and the platform description

The retirement correction distinguishes permanently reserved bootstrap pages from memory that may actually be returned to the allocator. The R106 runtime record confirms the retained-page path, not the lifetime of every possible page type.

The CPU-state correction addresses the missing system LDT description and its lifecycle. R108 proceeds beyond the previous fault; that is narrower than full selector, task-switch or SMP qualification.

The low-memory incident matters in its own right. A private 1024 MiB test can fail to provide the current contiguous bootstrap grant even though the image was built correctly. The 1216 MiB comparison permitted this test to proceed. Neither number is a product RAM specification. Reliable reservations and the general memory-region design remain platform work.

An empty NVRAM description is not an implementation of NVRAM. R109 stops advertising the unbacked service. It does not claim persistent variables, EFI compatibility or Apple Recovery boot.

## A protection check doing its job

The most recent attempt reached a disagreement between XNU's proposed memory mapping and the provider's original non-executable memory contract. The provider rejected the import rather than publishing the proposed view. The first recorded failure is now localized to the import stage instead of an ambiguous PMAP return.

The available log does not identify the actual producer or the effective rights of the complete mapping. A bounded offline comparison produced 384 identical rejection receipts across distinct inputs, and all 384 failed copies were cleared. The corresponding NX controls passed in private copies. These are offline regression observations, not 384 guest boots. They establish that the old diagnostic information is insufficient to identify the producer.

The Monterey commpage initialization is a plausible source of the permission request, not an observed attribution. The next task is to establish its actual provenance and lifetime, or rule it out, without relaxing the existing protections. No speculative repair was admitted and no new owner image is ready after R110. The existing NX, W^X, ownership and seal contracts remain in force.

## What is left

The functional sequence is still GRUB, Linux, FKI, XNU startup, memory-map publication and seal, Darwin root, PID 1, Mach IPC, PTY, shell and desktop. The earlier stages have increasingly specific runtime evidence; the latter stages still need a real Fusion observation. The standalone R94 desktop provides a useful workload rather than proof of a second deployment.

The experimental tests use isolated KVM guests. KVM is a development environment here, not a decision to ship a conventional VM as the product. Hosted and physical Fusion remain separate qualification targets. No Apple launchd, WindowServer, physical XNU execution, production DIRECT admission or installable release is claimed.

## Evidence identities

The owner runs the image builds and boots. OpenAI Astra Ultra performed the candidate engineering recorded in the handoff; GPT-6.2 independently reconciled actual artifact identities, saved run manifests and test scopes. The private logs and executable artifacts remain private. These digests identify the retained evidence; they are not a claim that the underlying artifacts are available in the public checkout.

| R result | Central review receipt SHA-256 | Owner serial SHA-256 |
| --- | --- | --- |
| R105 | `ace2e79a436dae8524134cc9376f34f16ef4eb89a4ef2d9a5e0a423bd7e23d31` | `918691fc768a7f179336c66db064c08e76952d7d0fcc4d6caf133115f11ce585` |
| R106 | `2a1988de523f5760f03bac1fe099014e28103befa06987636772d7b168b29456` | `40f214f1d45e81d651c34c7470926fdabaaf05e03e070a981fb0aec21727b1f4` |
| R107 | `5982a32a35d156376a33f827e18c65a72a32d167eafbfd22409d61a16fab5c7b` | `5eecc612e967687304ecff81177452c1a3d52edbe77565204d4c703dc855ccfa` |
| R108 | `8169c4c5d91abdfecb1cca400f17628735197c8f0843f2fd997d5f55e1c17d25` | `0c5d6e3f5c3bf8f2b2fe87b48668b229bb6269c689d72770fa937fe3ae537fd8` |
| R109 | `a788eda58b94009b6fb9ecfc71cf661cebb717ebb810eabaada1c42931e709b7` | `edaa144a6dccef26585f6344a7dd030459c7bc321ee8232d73ae14d0528766d4` |
| R110 | `a8ee3c4db9ed327d335ab5c588cb226a9d04c33e384c26c9a6e514fb4f03250e` | `a375491830ce16732cbedadc96a63759aca36d4aecf4b341e837d0a4c9f5dc14` |

Latest observed private configuration:

- Monterey Mach-O: `d61f3015493f3c9d08f85308986092c7b8557e579efc9b2ffd9ee51a0f422084`
- Linux image: `e9eb6eba09ff016a8215887f1614ab6710b320803b7305f70ebdccc85f39ae8e`
- FKI source-overlay manifest: `9fc0234410523387e3fc1632b192755c4facbf3c9421a3aacaf6a8b25e869c36`
- Loader module: `11930968fb06245b2fedf5877591dfd24124c0a24dde7a6c7f2c0287fe00b9b0`
- Boot ISO: `d777b7a982b51286185e3ba681502d98ecaa5c084ca1166a9d3c93f594e5bfff`

The development references remain [AFK-surf/xnulinux](https://github.com/AFK-surf/xnulinux/tree/583b9a1e08b3af0f697031c3c7078c930d71162a), [Beringia](https://github.com/cxgreat2014/Beringia/tree/39980d4b397360cd65b0adeff35b8fd8b68dacc5), the [x86_64 reference port](https://github.com/surprizeattackxx-dotcom/xnulinux/tree/4ba77c84f90dbe7273de22fe2e470df07664a34c) and [Apple XNU](https://github.com/apple-oss-distributions/xnu/tree/27b03b360a988dfd3dfdf34262bb0042026747cc). These are the project's previously reviewed reference pins, not a claim of new upstream review in this report. Component licenses and original authorship remain unchanged.

[Previous desktop report](2026-12-12-darwin-terminal-and-two-window-desktop.md) · [Qualification matrix](../../../../docs/qualification-matrix.md) · [Roadmap](../../../../docs/roadmap.md).
