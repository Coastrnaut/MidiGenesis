# Implementation Plan: Argument node C13 (symbolic metrics are diagnostics)

**Branch**: none (research ledger task RP-130; Spec Kit dir `rp-130-c13-argument`; lead commits on `main`) |
**Date**: 2026-12-03 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/rp-130-c13-argument/spec.md`; umbrella plan
`specs/rp-002-argument-nodes/plan.md` and contract `specs/rp-002-argument-nodes/contracts/argument-node.md`.

## Summary
After RP-086..RP-089 are implemented, write the C13 node to `docs/lab/paper/argument-nodes/C13.md`: a six-field block
(final wording, warrant, qualifiers, strongest counterargument with concession and rebuttal, bearing experiments X6
and X7, edges to C05, C06, C14 and C19) of about 250 words, every statement traced in `trace.md` to a counted link,
a `counterarguments.md` entry or an `experiments.md` result. No product code, no native build.

## Technical Context
**Language/Version**: Markdown; Python 3 stdlib (`python -I`) one-liners for word counts and matrix lookups
**Primary Dependencies**: `docs/lab/paper/evidence/literature/C13.json` (reasons, revised claim), `claim-evidence-matrix.csv`
(`counted = True` rows), `counterarguments.md` § C13, `experiments.md` X1-X7, `argument-map.md` (read only),
`lit/C05.json`, `lit/C06.json`, `lit/C14.json`, `lit/C19.json` (edge checks, read only)
**Storage**: `docs/lab/paper/argument-nodes/C13.md` (new), `specs/rp-130-c13-argument/trace.md` (new)
**Testing**: quickstart checks (six fields, word count, trace coverage, write scope) and
`ctest --preset windows-msvc-release -R "^(governance|docs)\."`
**Target Platform**: shared checkout `C:/GIT/MidiGenesis` (no git writes; lead commits)
**Project Type**: research documentation (argument node)
**Performance Goals**: none (no network use)
**Constraints**: only counted links as support; no edit to `argument-map.md`, `lit/*.json` or the manuscript;
implementation after the lead's "proceed" and after RP-086..RP-089
**Scale/Scope**: 1 node (~250 words), 1 trace table, 4-5 edges

All Technical Context items are known; no NEEDS CLARIFICATION remains (see research.md).

## Constitution Check
| Principle | Status |
|---|---|
| Offline default / privacy | PASS: no network use |
| Evidence-backed delivery | PASS: every statement traced to counted links, register entries or experiment results |
| Honest claims | PASS: counterargument conceded in part; own experiments framed as construct checks, not quality evidence; no claim of better music |
| License / provenance | PASS: no quotes beyond 15 words; no copied text |
| Research does not implement | PASS: no src/, CMake, presets, tests or MG IDs |
| Native build gates | N/A: doc/research-only |

Post-design re-check: PASS, no violations.

## Project Structure
### Documentation (this feature)
```text
specs/rp-130-c13-argument/
├── spec.md  plan.md  research.md  data-model.md  quickstart.md
├── contracts/node-c13.md
├── checklists/requirements.md  checklists/argument.md
├── trace.md            (Phase B)
└── tasks.md
```
### Research artifacts touched in Phase B
```text
docs/lab/paper/argument-nodes/C13.md   new node file (the lead merges it into argument-map.md)
```
**Structure Decision**: one node file per claim under `argument-nodes/` (lead decision); trace kept in the feature
directory.

## Complexity Tracking
None.
