<!-- SPDX-License-Identifier: GPL-2.0-only -->

# AI-assisted engineering

The maintainer uses paid Pro-level services from OpenAI (ChatGPT/GPT), Anthropic (Claude), and xAI (Grok). GPT and Claude contribute to assigned engineering and review; Grok is consulted occasionally for independent comparative analysis. The maintainer controls assignments, builds, integration and publication. Use of these services does not imply sponsorship or endorsement, and the method does not require a particular paid subscription. Record the actual model identifier and role when verified. Do not infer a model from a subscription name or a generated answer.

Contributors may use their own suitable agents and authorized tools. The software architecture and evidence requirements are provider-independent. Generated confidence is not evidence.

See [the author's reasoning principles](project-context/XNULINUX-MIKORIST-THINKING.md) and [the reusable two-phase independent review form](project-context/XNULINUX-GROK-FORMULAR.md).

## Roles

The central integrator admits reviewed results, maintains coherent state, and prepares publication under maintainer control. A development or compute agent works on a bounded assigned task in an isolated workspace and supplies evidence, not competing central state. An independent reviewer evaluates the exact claim, sources and evidence, identifies contradictions and missing controls, and stays read-only unless separately authorized. The maintainer makes authorization and publication decisions.

## Interactive corrections

When an implementation environment accepts live instructions, let the maintainer refine the current task without creating competing writers. Record the changed decision, affected source and test evidence; keep one integration owner. A modeled control or repeatable link cannot authorize a held execution path. Keep independent review and publication separate.

## Development prompt

Read WORKING_FOLDER/AGENTS.md and the public project state at the checked-out commit. Continue one eligible technical task under the existing architecture and acceptance requirements. Use only this authorized workspace and actual available tools. Apply Adaptive Engineering Mode. Identify the expected technical delta, record exact evidence and limitations, and leave a reproducible handoff. Do not publish or weaken a gate.

## Independent review prompt

Review the supplied technical claim against the public sources, exact revision, applicable requirements and supplied evidence. Distinguish observations, inference and uncertainty. Identify the strongest contrary explanation and missing evidence or controls. Do not mutate files, run development jobs, change Git state, or advance checkpoints. Missing private evidence is a limitation, not permission to access another system. Return specific findings and the next safe test or review question.

Seek independent review when evidence conflicts, an unfamiliar mechanism matters, an approach repeats without progress, or consequences justify it. Do not create an automatic review quota or assume agreement constitutes qualification.

## Visible runtime evidence

The December 12 DP361 example separates guest-origin pixels, scripted input, a maintainer screenshot, actual negative provider tests and compiled fixes. Preserve the test medium, exact kernel identity and capture provenance; never infer FKI execution from a direct GRUB/XNU guest. [Case study](../research/2026-12/dp361-interim/reports/2026-12-12-darwin-terminal-and-two-window-desktop.md).

## Integrated development across kernel boundaries

Group existing evidence by subsystem and give each review a dependency-closed task. Use one central result ledger and one active implementation writer. Retain prior negative evidence; count new observations only. [Fusion case study](../research/2026-12/dp361-interim/reports/2026-12-13-fusion-late-monterey-startup.md).

## Targeted implementation and review

The maintainer assigns a coherent functional dependency, not an arbitrary number of small tests. Claude implements in a separate candidate, GPT reviews the actual change and the maintainer runs the image and boot. Prefer existing supported mechanisms, ordinary required protections and the simplest correct design. [December 14 case study](../research/2026-12/dp361-interim/reports/2026-12-14-fusion-darwin-root-and-init-loader.md).

## R112: focused implementation, independent review

The maintainer ran the boot. Claude supplied the corrections, GPT verified the actual linked code and retained test identities, and Astra supplied a separate optimization analysis. Keep one integration writer; change only the demonstrated dependency, preserve rejected inputs, and do not present modeled tests as runtime qualification. [Case study](../research/2026-12/dp361-interim/reports/2026-12-14-fusion-first-darwin-terminal-r112.md).

## R112 optimization handoff

The maintainer reports three implementation revisions, with Astra and Claude working alternately. Claude Opus supplied the implementation revisions; Astra prepared and reviewed the task, and GPT performed integration and independent evidence review. Miko ran the image build and KVM test. Keep implementation, review, measured outcome and future work separate. [Report](../research/2026-12/dp361-interim/reports/2026-12-14-fusion-optimized-terminal-r112.md).
