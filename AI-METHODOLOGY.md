# AI-assisted development

This project uses parallel AI-assisted research and implementation with human oversight. Agents work on bounded technical questions; results are judged by evidence, not by the confidence of generated explanations.

Intel and AMD Ryzen development uses separate working environments and a shared source, evidence review and integration history. One maintainer-controlled integrator handles public publication. A build on an AMD host, an AMD-model TCG guest, nested KVM and bare-metal AMD Linux execution are distinct evidence classes.

The broader engineering task is a PC compatibility platform, not just a successful boot. Independent builds, cross-vendor tests, negative controls and physical hardware qualification must preserve their distinct scope. See [platform scope](docs/platform-scope.md).

The [AI kernel engineering cookbook](WORKING_FOLDER/README.md) is the practical companion to this document. The maintainer uses paid Pro-level services from OpenAI (ChatGPT/GPT), Anthropic (Claude), and xAI (Grok). GPT and Claude contribute to assigned engineering and review; Grok is consulted occasionally for independent comparative analysis. The maintainer controls assignments, builds, integration and publication. Use of these services does not imply sponsorship or endorsement, and the method does not require a particular paid subscription. Record the actual model identifier and role when verified, rather than inferring a model from a product or subscription name.

## A distributed engineering laboratory

One human maintainer directs the project. Three paid AI services contribute different perspectives; the laboratory connects them to real source trees, compilers, test environments and preserved evidence. The subscriptions are a resource, not an engineering result.

| Participant or resource | Role in the laboratory |
| --- | --- |
| Human maintainer | Architecture decisions, task assignment, permissions, spending, acceptance, owner-run Linux builds and public Git pushes. |
| OpenAI ChatGPT/GPT | Assigned implementation, analysis, independent review, central integration, documentation and publication preparation. |
| Anthropic Claude | Assigned implementation and independent technical review; separate work packages and attributable handoffs. |
| xAI Grok | Occasional comparative research and an independent opinion when the maintainer asks. |
| Local Intel and AMD systems | Separate Linux development and compute environments, native toolchains, incremental builds and isolated runtime tests. |
| Network and remote infrastructure | Authorized remote tools, workspace-scoped MCP services, read-only analysis and cross-host coordination; restricted connections and separately controlled remote administration. |
| Borg and remote backup storage | Retained private source, build and evidence history, with backup receipts, independent recovery checks and controlled retention. |
| GitHub and the public web server | Reviewed public source and engineering reports, and the separately generated project portal. |

These are roles, not a claim that every service participates in every result. For Build15, Claude prepared the implementation package, GPT independently reviewed and integrated it, and the maintainer built the Linux image and ran the isolated TCG test batch. The recorded runtime, not agreement between models, established the checked bootstrap return. [Build15 research report](research/2026-12/dp361-interim/reports/2026-12-08-xnu-fusion-the-first-bootstrap-return.md).

The network is part of the laboratory, not an invitation to expose it. Use the authorized workspace interfaces, independent work reservations and a single central integration history. Keep private machine addresses, credentials, backup paths, billing details and raw private artifacts out of public reports. GitHub is the reviewed public record; Borg is the private recovery record. Verify backup and restore evidence rather than assuming that a successful upload is a complete recovery.

This is a human-directed engineering experiment, not a claim of an autonomous team or a measured replacement for a given number of engineers. The method is portable to other tools and budgets. No service provider sponsors or endorses the project merely because its service is used.

## Interactive review during implementation

On December 11 the maintainer directed two connected Monterey implementation packages using the OpenAI Codex/Astra role and parallel agents. Review questions arrived while implementation was still in progress: preserve vendor-neutral discovery, check every alias of late-constant pages, and prevent late service completion from crossing an instance generation. The recorded implementation and tests addressed those questions before handoff. A separate GPT-6.2 review checked artifact identity, scope and the unresolved export policy. This was not autonomous development or independent confirmation of every model-generated assertion. Six participating agents are recorded in the implementation handoff; no claim about internal model architecture or productivity equivalence follows. A reproduced negative MODPOST is as much part of the engineering record as a successful link. [Case study](research/2026-12/dp361-interim/reports/2026-12-11-monterey-bsp-clock-and-vm-integration.md).

## A small correction about 250 million tokens

On December 15, I told everyone in [the AFK thread](https://github.com/AFK-surf/xnulinux/issues/10#issuecomment-7729965731) that I’d used 250 million tokens. I even wrote it out in words, just in case anybody thought it was a typo.

Then I checked the counter.

![My account statistics on December 15, 2026, showing 2.7 billion lifetime tokens and 1.2 billion peak tokens](docs/assets/ai-lifetime-tokens-2026-12-15.webp)

I should probably have done that in the other order. :)

That’s **2.7 billion lifetime tokens** on this account. I have no separate count for XNULINUX. Then there’s all the work I’ve done with Claude and Grok. Millions and millions more tokens.

Meanwhile, Clang couldn’t find `kext-config.h`. Our packaging script had put it in `i0` and told Clang to look in `i1`.

## A personal thank-you

My thanks to Sam Altman, CEO of OpenAI, and the team behind ChatGPT. Sam strikes me as a good guy, and I have a lot of respect for what they have made possible for independent developers working on ordinary PCs. ChatGPT has made a real difference to this project. The machine still gets the last word, of course.

This is a personal acknowledgment, not a claim of affiliation, sponsorship or endorsement.

## Workflow

1. Read the durable project decisions and the latest verified research checkpoint.
2. Inspect actual source revisions and relevant evidence before changing code.
3. Keep parallel tasks in separate working trees or branches when modifying the repository.
4. Record the command, configuration, exit status, relevant output and artifact hashes.
5. Distinguish guest failures from verification-harness failures.
6. Review and integrate logically complete changes; retain failed experiments and their explanations.

## A case study in independent integration

The December 10 shared Monterey build is an example of why implementation and verification are separate assignments. Claude delivered the adapted candidate and recorded the limitations of its cloud build. GPT verified the transferred files, reproduced the relevant local build inputs and checked the actual target artifacts. The maintainer selected the architecture and controlled the allowed scope. A manifest established the integrity of the recorded transfer, not the completeness of the original cloud workspace.

The first local compiler error was a header absent from a reduced historical build stage, not a missing upstream file. Subsequent compiler failures exposed actual Monterey compatibility differences. Those were corrected in a separate integration stage, with unsuccessful attempts retained and the original warning policy intact. Dependency records, rather than edited filenames alone, determined the recompilation scope. Actual link, module metadata and a separate standalone control were checked independently.

The result is an incremental build with retained, hash-verified inputs, not a clean-environment source reconstruction. Both target modules compiled, but neither was loaded. Their signatures, execution-provider qualification and licensing remain open. Agent confidence, matching model opinions and a green compiler exit cannot authorize activation. The durable handoff and evidence receipts, rather than a chat transcript or a particular model's memory, carry the work across sessions.

[Technical report](research/2026-12/dp361-interim/reports/2026-12-10-first-complete-shared-monterey-build.md) | [Engineering narrative](research/monograph/dp361-first-complete-shared-monterey-build.md).

## An ordinary test with a physical limit

The December 11 integration on the central Linux development host used separate assignments for the loader, filesystem, open userspace and packaging checks. The HFS fix changed the shared kernel bytes. The integrator used that exact new kernel for the loan-plan reader and for all three public firmware builds. A reviewer could repeat the link, compare the package members and inspect the rejected inputs without loading a module.

One result remained negative even though the new plan passed. The actual early CPU mappings still reached outside the proposed loans. The test kept those results side by side. No agreement between reviewers could turn the accepted data structure into a physical mapping. [December 11 component verification](research/2026-12/dp361-interim/reports/2026-12-11-shared-monterey-component-verification.md)

## Tooling interruptions and historical record

AI tooling interruptions are documented separately from kernel and test failures. The [November 26 support escalation](research/2026-11/history/ai-assisted-tooling-incident-2026-11-26.md) records the maintainer-reported disruption and subsequent observation without asserting a confirmed internal cause or resolution. Preserve authorization, isolation and host-ownership requirements. The [engineering history through CP612](research/2026-11/history/engineering-history-through-612.md) records the wider research progression.

## Evidence policy

A successful object compilation is not a kernel boot. A relocatable link is not a complete kernel link. A standalone QEMU boot is not a Linux-hosted boot. An observed mount does not prove user-mode execution.

Public documentation is prepared incrementally in English. Reports state what each experiment demonstrates and what remains unverified. Publication requires provenance, license and privacy review. No automatic publication is implied by a successful experiment.


Technical integration reviews occur every 20 significant research checkpoints. During DP361, reviewed significant development outcomes are published in batches of ten verified results, independently of the technical integration reviews; earlier publication is possible for a significant milestone. Keep the current [project state](PROJECT-STATE.json), README and qualification documents aligned. No report automatically qualifies source, closes a technical review or triggers an unreviewed push.

## Multi-version evidence and ordinary boot

Record target identity separately from CPU model and physical host. CP621-627 illustrate why a missing completion observation must remain HOLD until a separate valid fixture and actual completion establish the narrower result. CP628 source similarity does not establish ABI compatibility; CP629 offline identity validation is not build or runtime qualification. Keep per-target regression and source evidence distinct.

## Writing for humans

Public guides start with the practical question, explain abbreviations on first use and link to the exact evidence. Readers may come from macOS, Hackintosh or Linux. Keep the navigation approachable, the engineering record exact and the humor restrained. Do not turn research measurements or security and licensing rules into jokes. A confident AI paragraph is not a test result; neither is a particularly entertaining one.

## Editorial standard

Write public documentation for human readers from macOS, Hackintosh and Linux communities. Put the current scope and practical entry points before the research history; use precise technical English and restrained dry humor in introductory prose. Preserve the exact wording and meaning of evidence, historical records, license notices and safety boundaries. Personal acknowledgments are not contributor attribution or endorsements. The human maintainer owns editorial decisions; AI-assisted drafting must not invent authorship or results.

The public reader-facing layout uses concise navigation, scoped status text, an intended-architecture diagram with a plain-text alternative and a separate evidence index. Detailed history remains accessible. Do not manufacture visual evidence, popularity claims or unsupported badges.

## December 12: from a kernel to visible userspace

The maintainer assigned parallel OpenAI Codex implementation areas for provider, startup, userspace, terminal and display. GPT-6.2 independently reproduced the archived terminal and pixel verification and checked the owner builds. The maintainer opened the resulting desktop locally. Separate negative R93 ENTRY results remain part of the record; no agreement or screenshot qualifies the shared provider. [Report](research/2026-12/dp361-interim/reports/2026-12-12-darwin-terminal-and-two-window-desktop.md).

## December 13 Fusion continuation

The maintainer ran the six private attempts and directed implementation. OpenAI Astra Ultra developed candidates and GPT-6.2 reconciled the retained evidence and result ledger. Separate independent review from actual runtime, and do not convert repeated offline cases into progress credit. [Engineering report](research/2026-12/dp361-interim/reports/2026-12-13-fusion-late-monterey-startup.md).

## December 14: two kernels reach Darwin root

The maintainer directed the builds, Anthropic Claude supplied integration and CPL3 candidates, and OpenAI GPT-6.2 independently checked artifacts, reviewed the changes and reconciled the owner boot evidence. The earlier Astra Ultra timer component was retained. Component checks and review are separate from actual runtime. The owner controls assignment and usage planning; technical work follows concrete dependencies. [Report](research/2026-12/dp361-interim/reports/2026-12-14-fusion-darwin-root-and-init-loader.md).

## R112: the first functional Fusion terminal

The maintainer ran the owner builds and interactive boot. Anthropic Claude implemented focused changes, OpenAI GPT-6.2 independently reviewed actual sources, linked objects, candidate manifests and runtime receipts, and Astra analyzed the timer and future optimization work. A completed guest terminal is not a clean-room build or a release. [R112 report](research/2026-12/dp361-interim/reports/2026-12-14-fusion-first-darwin-terminal-r112.md).

## R112 optimization: three revisions

The maintainer reports three implementation revisions, with Astra and Claude working alternately. Claude Opus supplied the implementation revisions; Astra prepared and reviewed the task, and GPT performed integration and independent evidence review. Miko ran the image build and KVM test. The measured result follows independent review and owner execution, not agreement between models. [Report](research/2026-12/dp361-interim/reports/2026-12-14-fusion-optimized-terminal-r112.md).
