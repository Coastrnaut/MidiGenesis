# Implementation Plan: Metric-falsification residue (RP-211)

**Branch**: research/paper (no feature branch) | **Date**: 2026-12-10 | **Spec**: [spec.md](spec.md)

## Summary

One research record, `docs/lab/research-review-audit/rp211-metric-falsification-residue.md`: (1) sources; (2) the
residue rule and list (19 metrics, 2 excluded named metrics, 103 out of scope); (3) one planted case per metric
(base, edit, construct change, expected direction, independent check, side effects, rev12 blind spot); (4) scoring
rule and command (seed 1, twice, same binary); (5) fixture table (empty until fixtures are written and hashed); (6)
result table (empty until after T6); (7) verdict. Engineering asks in `handoff.md`.

## Technical Context

**Language/Version**: Markdown; MGL dev fixtures written later under `docs/lab/research-review-audit/rp211-fixtures/`
(task blocked until the released binary can validate them)
**Primary Dependencies**: rev12-metric-validity.md §5, §8.2, §8.6, §8.7 (781f6bced); E64 expected movers
(`tools/evidence/entries/e64.cpp:57-69`); steer12-opp-01-09.md OPP-08; steer12-6-research-input.md row 10;
`studio analyze` (catalog); MG-1047 oracle methods where one exists
**Storage**: Markdown in the repository; fixtures as small MGL text files (hashes in the record)
**Testing**: hand counts of the planted change; repeat scoring identity (FR-011)
**Constraints**: outcome-blind; holdout pruned; no build, binary, token, ctest or provider call now; no frozen,
registered, product or test file edited; 0 USD run after T6 on released binaries; no commit
**Scale/Scope**: 19 metrics, 38 fixture files

## Constitution Check

| Principle | Check |
|---|---|
| I, II | Offline, 0 USD, released binaries only, no build. Pass |
| IV | Fixtures validated by the released binary before scoring. Pass |
| V | List and directions hashed before the run; repeat identity required. Pass |
| VI | "Holds/falsified on this case", never "valid"; no quality claim; blind spots stated in advance. Pass |
| VII | New research-written fixtures; no copied music, no RC1 or sealed material. Pass |

Re-check after design: pass.

## Project Structure

```text
specs/rp-211-metric-falsification-residue/   spec, plan, research, data-model, quickstart, tasks, handoff, status, checklists/
docs/lab/research-review-audit/rp211-metric-falsification-residue.md   # deliverable
docs/lab/research-review-audit/rp211-fixtures/                         # later: 38 MGL fixtures (A and B per metric)
```

**Structure Decision**: one record beside the rev12 register it extends; fixtures in one flat folder named by metric.

## Complexity Tracking

None.
