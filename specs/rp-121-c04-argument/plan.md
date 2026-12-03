# Implementation Plan: Argument node C04

**Branch**: none (research ledger task RP-121; Spec Kit dir `rp-121-c04-argument`; lead commits on `main`) |
**Date**: 2026-12-03 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/rp-121-c04-argument/spec.md`; umbrella plan
`specs/rp-002-argument-nodes/plan.md` and contract `specs/rp-002-argument-nodes/contracts/argument-node.md`.

## Summary
After RP-050..RP-053 are implemented, write one six-field node for C04 to `docs/lab/paper/argument-nodes/C04.md`
(new file and directory): final wording distilled from the revised claim, a "because R1..R4" warrant, qualifiers,
budget-matched single-agent parity as the strongest counterargument with a concession, the experiments field (no X
run includes a language model; RQ04 blocked; X4 sequential-only scope as a limit), and edges to C05, C07, C12 and C13.
The lead merges it into `argument-map.md`, runs the adversarial check and aligns the manuscript.

## Technical Context
**Language/Version**: Markdown; Python 3 stdlib (`python -I`) for word counts and trace checks
**Primary Dependencies**: `lit/C04.json` (final reasons and notes), `claim-evidence-matrix.csv` (counted links),
`counterarguments.md` § C04, `experiments.md` (X1-X7, §1 blocked arms), `argument-map.md` (pillars, provisional edges)
**Storage**: `docs/lab/paper/argument-nodes/C04.md`
**Testing**: quickstart checks (six fields, <= ~250 words, trace audit, write scope);
`ctest --preset windows-msvc-release -R "^(governance|docs)\."`
**Target Platform**: shared checkout `C:/GIT/MidiGenesis` (no git writes)
**Project Type**: research documentation (argument node)
**Performance Goals**: n/a
**Constraints**: only counted links as support; no music-quality claim; no edits to `argument-map.md`, manuscript or
adversarial review; written only after the evidence features (Phase B order)
**Scale/Scope**: 1 node, about 250 words, 4 edges

No NEEDS CLARIFICATION remains (see research.md).

## Constitution Check
| Principle | Status |
|---|---|
| Honest claims | PASS: claim stays a hypothesis; budget-matched contrary evidence conceded; experiments not read as quality |
| Evidence-backed delivery | PASS: every sentence traced to matrix row, counterargument entry or X result |
| Research does not implement | PASS: docs only; no MG IDs; no provider spend |
| Native build gates | N/A: research-only |

Post-design re-check: PASS.

## Project Structure
```text
specs/rp-121-c04-argument/  spec.md plan.md research.md data-model.md quickstart.md contracts/node-c04.md
                            checklists/ tasks.md
docs/lab/paper/argument-nodes/C04.md   (created in Phase B)
```
**Structure Decision**: node file per claim, merged by the lead (brief); block format from the umbrella contract.

## Complexity Tracking
None.
