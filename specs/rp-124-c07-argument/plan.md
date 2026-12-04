# Implementation Plan: Argument node C07 (revision-aware edit contracts preserve accepted state)

**Branch**: `research/paper` (Spec Kit dir `rp-124-c07-argument`) | **Date**: 2026-12-03 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/rp-124-c07-argument/spec.md`

## Summary
After RP-062..RP-065 implement, write `docs/lab/paper/argument-nodes/C07.md`: a six-field node (final wording,
warrant, qualifiers, strongest counterargument with concession and rebuttal, X4 with its limits, edges to C05, C06,
C09, C20) of at most 275 words, built only from counted or newly merged C07 links, `counterarguments.md` C07 and
`experiments.md` X4. Research documentation only.

## Technical Context
**Language/Version**: Markdown; Python 3 stdlib (`-I`) for word and field checks
**Primary Dependencies**: `lit/C07.json` (post Phase B), `claim-evidence-matrix.csv`, `counterarguments.md`, `experiments.md` (X4), `argument-map.md`, `lit/redteam-C07.json` and `lit/review-round3..5-C07.json` (all read only)
**Storage**: new file `docs/lab/paper/argument-nodes/C07.md`
**Testing**: Python -I check: 6 bold field labels present in order; word count <= 275; every cited author name appears as a counted or revision-3 work in `lit/C07.json`; "X4" present with >= 3 limits; >= 3 claim IDs in edges
**Target Platform**: research worktree `.claude/worktrees/research-paper` (branch research/paper; the shared checkout `C:/GIT/MidiGenesis` was used before the owner moved research there on 2026-12-03; no git writes)
**Project Type**: research documentation (no native build, no ctest)
**Performance Goals**: n/a
**Constraints**: do not edit `argument-map.md`, `counterarguments.md`, `lit/C07.json` or the manuscript; quotes < 15 words; written only after the four evidence features (Phase B)
**Scale/Scope**: 1 node, about 250 words

## Constitution Check
| Principle | Status |
|---|---|
| V Evidence-backed delivery | PASS (adapted): every statement traces to a counted link, a counterargument entry or X4 |
| VI Honest claims | PASS: preservation only; refusal cost and X4 limits stated; unreviewed works marked |
| VII License/provenance | PASS: no quotes over 15 words |
| Native build gates | N/A |

Post-design re-check: PASS, no violations.

## Project Structure
### Documentation (this feature)
```text
specs/rp-124-c07-argument/
├── spec.md  plan.md  research.md  data-model.md  quickstart.md
├── contracts/node.md
├── checklists/
└── tasks.md
```
### Research artifacts touched
```text
docs/lab/paper/argument-nodes/C07.md   new node file (directory created if absent)
```
**Structure Decision**: one standalone file per node; the lead pastes it into `argument-map.md`.

## Complexity Tracking
None.
