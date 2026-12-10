# Implementation Plan: MG-1125 Retire and merge waves (F43-F)

**Branch**: `round8/specs-wave5` (design); implementation on a Round 8 branch after X06, MG-1100, MG-1113 | **Date**: 2026-12-10 | **Spec**: [spec.md](spec.md)

## Summary

1. `mg_repo_check wave-rows` (`tools/repo_check/checks/wave_rows.cpp`):
   - Reads `tests/fixtures/r8_waves/wave-NN.tsv`, `approvals.tsv` and the current count record's disposition list.
   - Checks each path in the wave list:
     - it is a retire or merge row of that record (or a new row of the next record);
     - it is absent at the head;
     - its approval entry exists, with research confirmation for research rows;
     - for a merge, the target file exists at the head and contains the named heading.
   - `--record` mode checks that every counted path at the head has a row in the latest record.
   - `--self-test` plants four bad rows: not a row, no approval, a missing target heading, and a research row without
     confirmation.
2. CTest `governance.r8_wave_rows` in `tests/repo_check/batches/mg-1125-waves.cmake`.
3. Wave order:
   1. R19 closed-round history (274 rows, about 6 waves by area).
   2. R21 and R22 engineering records.
   3. Merges into MG-1100 volumes: reference, composer guide, engineering guide, research guide.
   4. R23 runbooks into CLAUDE.md, as engineering-section commits that touch CLAUDE.md alone.
   5. R23 and R27 research history, after research confirms.
   6. Rows for the 17 cited-untracked paths and any later documents, written in the next record.
   7. `steer.md`, once its rules are merged into CLAUDE.md and its citing items are recorded, then `inventory-review.md`.
4. Each wave follows the same steps:
   1. Write the list and the approvals.
   2. Migrate the readers. `governance.r8_fold_readers` must pass.
   3. Apply the merges into their targets.
   4. `git rm` the wave's files.
   5. Run `governance.r8_wave_rows`.
   6. Pass the batch gate.
   7. Write a new count record (`docs-count --record`).
   8. If anything fails, revert the wave commit.

## Technical Context

**Language/Version**: C++20 (`mg_repo_check`), CMake 3.25
**Testing**: `governance.r8_wave_rows` (with self-test), `governance.r8_fold_readers`, MG-1126's count check, and the
`^(governance|docs)\.` tests
**Target Platform**: Windows x64 record; Linux and macOS CI
**Constraints**: no archive folders; CLAUDE.md section ownership; research confirmation for research rows; holdout rule
**Scale/Scope**: the check takes about 3 h; waves are paced by owner approval (388 rows plus 2)

## Constitution Check

| Principle | Status |
|-----------|--------|
| I Native toolchains | PASS |
| V Evidence (planted rows, count records) | PASS |
| VII Provenance (history in git; record per wave) | PASS |
| Governance (CLAUDE.md sections by owner) | PASS |

Post-design: PASS.

## Project Structure

```text
tools/repo_check/checks/wave_rows.cpp (new)
tests/repo_check/batches/mg-1125-waves.cmake (new)
tests/fixtures/r8_waves/wave-NN.tsv, approvals.tsv (per wave)
```

## Complexity Tracking

| Item | Why | Simpler alternative rejected |
|------|-----|------------------------------|
| feature over 3 h | owner-paced waves | split at allocation: check (steps 1-2) as one id; waves recorded under this id |
