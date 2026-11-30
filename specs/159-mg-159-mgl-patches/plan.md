# Implementation Plan: MG-159 MGL patches

**Branch**: `worktree-agent-a9d2d4b6b5aacb7bc` | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

Add `include/midigenesis/mgl/transaction.h` + `src/mgl/transaction.cpp`: `Project{plan, score}`, `revisionOf`,
typed `TxOp` (replace_motif, revise_chord, regenerate_phrase, adjust_track), `Transaction{baseRevision, ops}`,
`loadTransactionJson`/`transactionToJson`, `applyTransaction(Project&, tx)` (all-or-nothing on copies, optimistic revision
check, lock checks, re-validation) returning a `TxReceipt{before, after revisions, ScoreDiff, undo snapshot}`, `undoTransaction`,
and `diffProjects(before, after)` (reused by MG-160/161).

## Technical Context

**Language/Version**: C++20 / MSVC x64, /W4 /WX

**Primary Dependencies**: `mg_core` only — `mgl/compiler.h` (fresh compile of the edited plan, source map to find cell
notes), `mgl/harmony.h` (`realizeHarmony`, `toChordEvents`, `applyHarmony`), `mgl/semantic.h`, `mgl/timeline.h`,
`mgl/ast.h` (`toJson`, `fromJson`, `dumpCanonical`, `Duration::parse`), `core/project.h` (`sha256Hex`), `core/json.h`.

**Testing**: `tests/unit/test_mgl_transaction.cpp` (QtTest, out-of-line slots): fixture project from
`tests/fixtures/mgl/transaction/project.mgl` compiled with seed 3; hand-computed expectations for each op (re-tiled theme notes,
revised chord events, transposed/velocity-shifted notes); regenerate determinism and seed dependence; atomicity with the failing op
in every position; stale revision and stale undo; every lock kind × op kind; diff expectations; undo byte equality; JSON loader
negative manifest `tests/fixtures/mgl/transaction/cases.json`; seeded random transaction fuzz. Qt-free step in mgl_check.

**Target Platform**: Windows x64 (Debug, Release, core-only)

**Project Type**: library module (`src/mgl`)

**Performance Goals**: a 4-op transaction on the 24-bar fixture < 1 s Debug

**Constraints**: no Qt/I/O/network; existing modules unchanged

**Scale/Scope**: 1 header/source pair, tests, fixtures, contract §9.8

## Constitution Check

Qt-free and offline (PASS); deterministic with explicit seeds (PASS); locks honoured, transactional with typed refusals
(PASS, hard rule); test-first with hand-computed oracles (PASS). Post-design: PASS.

## Project Structure

```text
include/midigenesis/mgl/transaction.h   # NEW
src/mgl/transaction.cpp                 # NEW
tests/unit/test_mgl_transaction.cpp     # NEW
tests/fixtures/mgl/transaction/         # project.mgl, cases.json
tests/core_standalone/mgl_check.cpp     # + MG-159 step
specs/147-.../contracts/mgl-ast-v1.md    # + §9.8
```

## Design Notes

- `applyTransaction`: check `revisionOf(p) == tx.baseRevision`; `work = p`; for each op: apply to `work` or return failure with
  path `/ops/i`; after all ops `validateSemantics(work.plan)`; build receipt; `p = work`.
- Cell replacement helper: `replaceRegion(score, trackName, [start,end), freshNotes)` — refuse locked track / locked section
  overlap; remove unlocked notes starting in region; insert fresh notes starting in region (ends clipped to region end) except
  same-pitch overlaps with retained locked notes; new ids from `score.nextId`.
- Fresh compile: `compile(work.plan, {seed})` (no base), cell notes from the source map (`origin`, `section`).
- Diff: notes keyed by id; chord list compared by index (count + changed indices); track/section property comparison;
  plan JSON pointer diff via recursive `Json` comparison.

## Complexity Tracking

No violations.
