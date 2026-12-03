# Implementation Plan: Argument node C12 (RP-129)

**Branch**: `research/paper` (Spec Kit dir `rp-129-c12-argument`) | **Date**: 2026-12-03 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/rp-129-c12-argument/spec.md`

## Summary
After RP-082..RP-085 are implemented, write the six-field C12 node to `docs/lab/paper/argument-nodes/C12.md` using the
block of `specs/rp-002-argument-nodes/contracts/argument-node.md`: one-sentence final wording (mechanisms make spend
and incompleteness bounded and visible; no measured predictability gain for music tools), a warrant joining R1-R4,
qualifiers, the C12 register counterargument (provider limits, availability trade-off, idempotent retry) conceded in
part and answered on scope, experiments stated as not testing C12 (no network, no spend), and edges to P3 claims,
C09, C10 and C11.

## Technical Context
**Language/Version**: Markdown; Python 3 stdlib for a word count
**Primary Dependencies**: `lit/C12.json` (after RP-082..RP-085), `claim-evidence-matrix.csv`, `counterarguments.md`,
`experiments.md`, `argument-map.md` (read only)
**Storage**: new file `docs/lab/paper/argument-nodes/C12.md`; trace audit `specs/rp-129-c12-argument/trace.md`
**Testing**: [contracts/node.md](contracts/node.md); [quickstart.md](quickstart.md)
**Target Platform**: shared checkout `C:/GIT/MidiGenesis`
**Project Type**: research documentation feature
**Performance Goals**: n/a
**Constraints**: <= ~250 words (hard 275); no measured-predictability or music-quality claim; no edit of
`argument-map.md`; no git writes; no `.specify/feature.json`; written last in Phase B
**Scale/Scope**: 1 node, 6 fields, 4 proposed edges

## Constitution Check
| Principle | Status |
|---|---|
| VI Honest claims | PASS: predictability gain stated as not measured; X results not presented as C12 evidence; exploratory costs labelled |
| V Evidence-backed | PASS (adapted): every statement traced to a link, register entry or experiments.md result |
| II/VII | PASS: no network, no product change |
| Native build gates | N/A |

Post-design re-check: PASS.

## Project Structure
```text
specs/rp-129-c12-argument/
├── spec.md  plan.md  research.md  data-model.md  quickstart.md
├── contracts/node.md
├── checklists/requirements.md  checklists/argument.md
├── trace.md   (Phase B sentence-to-source audit)
└── tasks.md
docs/lab/paper/argument-nodes/C12.md   new (the lead merges it into argument-map.md)
```
**Structure Decision**: one file per node under `argument-nodes/`, so parallel node agents never share a file.

## Complexity Tracking
None.
