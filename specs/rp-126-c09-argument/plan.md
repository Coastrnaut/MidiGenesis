# Implementation Plan: Argument node C09 (RP-126)

**Branch**: `research/paper` (Spec Kit dir `rp-126-c09-argument`) | **Date**: 2026-12-03 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/rp-126-c09-argument/spec.md`

## Summary
After RP-070..RP-073 are implemented, write the six-field C09 node to `docs/lab/paper/argument-nodes/C09.md` using the
block format of `specs/rp-002-argument-nodes/contracts/argument-node.md`: a one-to-two-sentence final wording with the
storage-stack proviso and workspace-only provenance; a warrant joining R1-R4; qualifiers (R1/R4 by analogy, R2/R3
qualitative music support, no measured fidelity); the C09 register counterargument with partial concession; the
statement that no X experiment tests recovery, with X4 and X1 as neighbouring properties; and edges to C06, C07, C19,
C20.

## Technical Context
**Language/Version**: Markdown; Python 3 stdlib for a word count
**Primary Dependencies**: `lit/C09.json` (after RP-070..RP-073), `claim-evidence-matrix.csv`, `counterarguments.md`
§C09, `experiments.md` (X1, X4), `argument-map.md` (read only)
**Storage**: new file `docs/lab/paper/argument-nodes/C09.md` (directory created if missing)
**Testing**: [contracts/node.md](contracts/node.md); [quickstart.md](quickstart.md)
**Target Platform**: shared checkout `C:/GIT/MidiGenesis`
**Project Type**: research documentation feature (no native build)
**Performance Goals**: n/a
**Constraints**: <= ~250 words (hard 275); no guaranteed-recovery or reproducibility claim; no edit of
`argument-map.md`; no git writes; no `.specify/feature.json`; written last in Phase B
**Scale/Scope**: 1 node, 6 fields, 4 proposed edges

## Constitution Check
| Principle | Status |
|---|---|
| VI Honest claims | PASS: proviso and fault-injection requirement stated; X results labelled neighbouring, not recovery evidence |
| V Evidence-backed | PASS (adapted): each statement traced to a link, register entry or X result |
| Repository experiments not literature | PASS: X1/X4 cited as system results only |
| Native build gates | N/A |

Post-design re-check: PASS.

## Project Structure
```text
specs/rp-126-c09-argument/
├── spec.md  plan.md  research.md  data-model.md  quickstart.md
├── contracts/node.md
├── checklists/requirements.md
└── tasks.md
docs/lab/paper/argument-nodes/C09.md   new node file (lead merges into argument-map.md)
```

## Complexity Tracking
None.
