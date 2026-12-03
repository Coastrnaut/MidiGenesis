# Implementation Plan: Argument node C18

**Branch**: none (research ledger task RP-135; Spec Kit dir `rp-135-c18-argument`; lead commits on `main`) |
**Date**: 2026-12-03 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/rp-135-c18-argument/spec.md`; umbrella plan
`specs/rp-002-argument-nodes/plan.md` and contract `specs/rp-002-argument-nodes/contracts/argument-node.md`.

## Summary
After RP-106..RP-109 are implemented, write one six-field node for C18 to `docs/lab/paper/argument-nodes/C18.md`
(new file in the existing directory): final wording distilled from the revised claim ("encode and check" measurable
cross-track constraints; perceived coherence not claimed), a "because R1..R4" warrant, qualifiers (audio-only palette
evidence, playlist/audio order evidence, corpus-to-output duplication, no album layer in the product), the
production-imprint and weak-order-effects counterargument with a concession, the experiments field (no X run tests an
album plan; RQ18 blocked; X6 within-piece motif recurrence only), and edges to C01, C15, C19 and C13 (C14 only if it
holds). A trace table goes to `specs/rp-135-c18-argument/trace.md`. The lead merges the node into `argument-map.md`,
runs the adversarial check and aligns the manuscript.

Later rounds (checklist review 2026-12-03): review rounds 3-6 (`lit/review-round3..6-C18.json`) rewrote the node; the
spec's Clarifications record the changes (275-word hard limit, now counted by the RP-002 rule of FR-007/SC-003: six field lines, bold labels included;
heading, bullet markers and Check excluded; dated note 2026-12-03, T050: was `wc -w` including heading and Check line; strongest
counterargument from red team RP-155; edges C01, C03, C17, C19 proposed, C16 sibling, with C15 and C13 dropped as not
reciprocated; RQ18 offline arms runnable, not run, after the unevaluated album layer MG-629/630).

## Technical Context
**Language/Version**: Markdown; Python 3 stdlib (`python -I`) for word counts and trace checks
**Primary Dependencies**: `lit/C18.json` (final reasons and notes), `claim-evidence-matrix.csv` (counted links),
`counterarguments.md` § C18, `experiments.md` (§1 blocked arms, X6 table), `preregistration.json` (RQ18 reason),
`argument-map.md` (pillars, provisional edges), `lit/C01.json`, `lit/C13.json`, `lit/C14.json`, `lit/C15.json`,
`lit/C19.json` (revised claims for edge checks)
**Storage**: `docs/lab/paper/argument-nodes/C18.md`; `specs/rp-135-c18-argument/trace.md`
**Testing**: quickstart checks (six fields, <= 275 words by the RP-002 rule (six field lines, bold labels included;
heading, bullet markers and Check excluded; amended 2026-12-03, T047, was `wc -w` of the whole block), target 250,
trace audit, write scope);
`ctest --preset windows-msvc-release -R "^(governance|docs)\."`
**Target Platform**: written in the shared checkout `C:/GIT/MidiGenesis`; since the owner rule of 2026-12-03 research files live in the research worktree `.claude/worktrees/research-paper` (branch research/paper); no git writes, the lead commits
**Project Type**: research documentation (argument node)
**Performance Goals**: n/a
**Constraints**: only counted links as support; no music-quality or perceived-coherence claim; no edits to
`argument-map.md`, manuscript, adversarial review, `lit/C18.json` or the ledger; written only after the evidence
features (Phase B order)
**Scale/Scope**: 1 node, about 250 words, 4-5 edges

No NEEDS CLARIFICATION remains (see research.md).

## Constitution Check
| Principle | Status |
|---|---|
| Evidence-backed delivery | PASS: every statement traced to a counted link, a counterargument entry or an X result |
| Honest claims | PASS: perceived coherence not claimed; the product's missing album layer stated; RQ18 blocked stated |
| Research does not implement | PASS: no src/, CMake, presets, tests or MG IDs |
| Offline / spend | PASS: no network, no provider calls |
| Native build gates | N/A: doc/research-only |

Post-design re-check: PASS, no violations.

## Project Structure
```text
specs/rp-135-c18-argument/
├── spec.md  plan.md  research.md  data-model.md  quickstart.md  trace.md (Phase B)
├── contracts/node-c18.md
├── checklists/requirements.md  checklists/argumentation.md
└── tasks.md
docs/lab/paper/argument-nodes/C18.md   (Phase B, new file)
```
**Structure Decision**: one node file per claim, as for C01-C07; the lead merges nodes into `argument-map.md`.

## Complexity Tracking
None.
