# Implementation Plan: MG-374 Critique revision loop

**Branch**: worktree branch (spec dir `374-mg-374-critique-revision-loop`) | **Date**: 2026-12-01 | **Spec**: [spec.md](spec.md)

## Summary

Qt-free core module `include/midigenesis/orchestration/durable_critique.h` + `src/orchestration/durable_critique.cpp`
(mg_core), reusing MG-219 (`iterateCritique` with `maxRounds = 1` per step), MG-216 `critique`, MG-363 candidate store
and MG-272 `analysis::localizeMetric` / `analysis::computeSymbolicMetrics`:

- `CritiqueLoopConfig{loop (plan-key-like id), task, base ws::Snapshot, plan mgl::Document (optional), IterationOptions
  (rounds, margin, patience, critic, revision, seed)}`.
- `DurableCritiqueLoop(service, ids)`:
  - `run(config, maxNewRounds = all)`: reads the loop's records (events of kind `critique.round` / `critique.stopped`
    with subject = task and matching loop id); refuses `orch.critique.base` when a record names another base token;
    returns at once when stopped; refuses `orch.critique.stale` when the base's branch head moved; otherwise rebuilds
    the current version (last kept candidate, hash verified, else the base) and runs round n = last + 1 ... with seed =
    base seed + n: one MG-219 round on an `orch::Snapshot` of the current version; the round's MG-202 transaction is
    applied to a copy (`mgl::applyTransaction`); a kept round stores the cumulative version (`envelopeWithScore` + MG-329 `saveCandidate`
    on branch `critique/<loop>/r<n>`, reused when already stored with the same hash) BEFORE its round record; the record (and the patch
    blob) is appended in one store transaction. Stops (MG-219 stop reasons, recomputed patience from records) write the
    stop record once.
  - `records(task, loop)`: parsed rounds and stop, in order.
- Citations: each round's target finding is cited with the MG-216 finding values (metric, kind, track, bar, bars,
  value, typical, deviation); `verifyFindingCitation(score, citation)` recomputes `critique()` on the version and
  requires an identical finding; tool citations are verified with `verifyToolCitation` against `localizeMetric`.
- Tools: `critiqueClientTools(const CritiqueToolContext&)` returns three strict MG-174 client tools
  (`evaluate_metrics {family?}`, `evaluate_diagnose {metric, max_flagged?}`, `evaluate_compare {metric?}`) bound to the
  context's `current` and `previous` scores; JSON results include `"aesthetic_judgement": false`; read-only.
- Every record carries `basis` (fixed statement: symbolic measurements, not judgements of quality or taste) and
  `aesthetic_judgement: false`.

Interfaces: [contracts/durable-critique.md](contracts/durable-critique.md).

## Technical Context

C++20 MSVC /W4 /WX; dependencies MG-216/217/219, MG-202 transactions, MG-272 localization, MG-362/363, MG-373 shared
budget (tool turns). Storage: events + blobs + candidate versions; no migration. Single writer: the caller's thread.
Tests: Qt-free `core.durable_critique_standalone` (`tests/core_standalone/durable_critique_check.cpp`): fixture from
an inline MGL plan (two sections, lead + bass); three-round run records; rolled-back round has no candidate;
interrupted (1 round) + resume (to 3) equals uninterrupted on every field and candidate count; crash between candidate
store and record (simulated by storing the candidate then not writing the record) does not duplicate; stopped loop
does nothing; stale base and foreign base refused; citations verified (and a fabricated one refused); tool loop with a
scripted mock calling the three tools under a SharedBudget (3 calls charged); basis present and no aesthetic score;
main unchanged.

## Constitution Check

II pass (Qt-free); V test-first; VI honest: scores are symbolic measurements, no taste claims; Studio 2.0: every
validated candidate persisted before display, no main writes. Post-design pass.

## Project Structure

```text
include/midigenesis/orchestration/durable_critique.h, src/orchestration/durable_critique.cpp
tests/core_standalone/durable_critique_check.cpp
docs/round3/research/mg-374-critique-revision-loop.md   source S744
.autonomy/evidence/MG-374/
```
