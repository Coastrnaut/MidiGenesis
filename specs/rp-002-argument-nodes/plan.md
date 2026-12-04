# Implementation Plan: Argument nodes and combined thesis (RP-WP2)

**Branch**: `research/paper` (Spec Kit dir `rp-002-argument-nodes`) | **Date**: 2026-12-03 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/rp-002-argument-nodes/spec.md`

## Summary
For each claim C01..C20 (ledger RP-118..RP-137), once its four WP1 evidence tasks close, write a six-field argument node
in `docs/lab/paper/argument-map.md`, have it adversarially checked, then align the manuscript. Finish with the combined
thesis and confirmed pillar dependencies. Writing only; no product code.

## Technical Context
**Language/Version**: Markdown (argument map, manuscript, review); Python 3 stdlib for an optional consistency check
**Primary Dependencies**: assertionoutline.md, claim-evidence-matrix.csv, counterarguments.md, experiments.md /
handoff.md (X1-X7 results), WP1 per-reason `argument_note`
**Storage**: docs/lab/paper/argument-map.md, adversarial-review.md (round-2 section), manuscript.md, ledger.json
**Testing**: trace audit (node statement → matrix row / counterargument / X result); edge symmetry; ledger closure
**Target Platform**: research worktree
**Project Type**: research documentation package
**Performance Goals**: node written within the same session its claim's evidence closes
**Constraints**: no claim of better music; X1-X7 include no LLM and are not quality evidence; no new literature in WP2
**Scale/Scope**: 20 nodes, 1 thesis, 5 pillars, ~20 adversarial records

## Constitution Check
| Principle | Status |
|---|---|
| VI Honest, measurable quality, no unsupported claims | PASS: FR-003 traceability, FR-005 adverse results stated, FR-006 no music-quality claim |
| VII Provenance | PASS: every statement traced to a source or experiment |
| V Evidence-backed delivery | PASS (adapted): adversarial record + ledger evidence per node |
| II/VII privacy, offline | PASS: no network use in WP2 |
| Native build gates | N/A: no C++/CMake change |

Post-design re-check: PASS.

## Project Structure
### Documentation (this feature)
```text
specs/rp-002-argument-nodes/
├── plan.md  research.md  data-model.md  quickstart.md
├── contracts/argument-node.md
├── checklists/
└── tasks.md
```
### Research artifacts touched
```text
docs/lab/paper/argument-nodes/C##.md  one node per claim (2026-12-03: replaces inline blocks)
docs/lab/paper/argument-map.md        thesis, pillars, edges, status table linking the nodes
docs/lab/paper/adversarial-review.md  round-2 per-node records
docs/lab/paper/manuscript.md          claim sentences aligned (lead only)
docs/lab/paper/ledger.json            RP-118..RP-137 closure
```
**Structure Decision**: extend the existing argument-map skeleton in place; no new paper files except this spec dir.

**Update (checklist review 2026-12-03)**: node blocks live in `docs/lab/paper/argument-nodes/C##.md`, one file per
claim with heading `### C## (RP-1xx) - <short title>` and the contract's bullet fields, linked from the argument-map.md
status table (spec.md Clarifications, Checklist review 2026-12-03; status.md T044). argument-map.md keeps the thesis,
pillars, dependency structure, Edges tables and status table. Word rule: six field lines <= 275 tokens (target 250),
heading, bullet markers and Check line excluded.

## Complexity Tracking
None.
