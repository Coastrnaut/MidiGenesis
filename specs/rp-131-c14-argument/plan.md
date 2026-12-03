# Implementation Plan: Argument node C14 (Pareto retention versus an unqualified single score)

**Branch**: `research/paper` (Spec Kit dir `rp-131-c14-argument`) | **Date**: 2026-12-03 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/rp-131-c14-argument/spec.md`

## Summary
After RP-090..RP-093 implement, write `docs/lab/paper/argument-nodes/C14.md`: a six-field node (final wording,
warrant, qualifiers, counterargument, experiments, edges) of about 250 words or fewer. The wording is conditional (few,
genuinely conflicting objectives; against one fixed weighted sum; retention of trade-offs only) and says that the
paper's own X7 did not meet the condition. The counterargument is the `counterarguments.md` C14 entry, conceded on
many objectives and X7, answered on scope. Only X7 bears. Edges to C13, C06, C05 (and P5). Research text only.

## Technical Context
**Language/Version**: Markdown; Python 3 stdlib (`-I`) for word count and citation checks
**Primary Dependencies**: `lit/C14.json` (after Phase B of RP-090..RP-093), `claim-evidence-matrix.csv`, `counterarguments.md`, `experiments.md` (X7), `argument-map.md` (pillar P5, dependencies), existing nodes C01/C03/C05 (format)
**Storage**: new file `docs/lab/paper/argument-nodes/C14.md`
**Testing**: word count <= 275; six bold field labels in order; every cited author is a counted or revision-3 C14 link (the latter marked "(unreviewed)"); X7 numbers present
**Target Platform**: Windows shared checkout (no git writes)
**Project Type**: research documentation (doc-only: no native build)
**Performance Goals**: n/a
**Constraints**: do not edit `argument-map.md`, `counterarguments.md`, `lit/C14.json` or the manuscript; quotes < 15 words; Phase B waits for "proceed" and for the four evidence features
**Scale/Scope**: 1 node, 6 fields, about 250 words

## Constitution Check
| Principle | Status |
|---|---|
| VI Honest claims | PASS: X7 non-findings stated; conditional wording; unreviewed links marked |
| V Evidence-backed delivery | PASS (adapted): every statement traceable to a link, counterargument entry or X7 |
| VII License/provenance | PASS: paraphrase only |
| Native build gates | N/A |

Post-design re-check: PASS, no violations.

## Project Structure
### Documentation (this feature)
```text
specs/rp-131-c14-argument/
├── spec.md  plan.md  research.md  data-model.md  quickstart.md
├── contracts/node.md
├── checklists/
└── tasks.md
```
### Research artifact created (Phase B)
```text
docs/lab/paper/argument-nodes/C14.md   new node file; the lead merges it into argument-map.md
```
**Structure Decision**: one new node file in the existing `argument-nodes/` folder, matching C01/C03/C05 format.

## Complexity Tracking
None.
