# Implementation Plan: Stop rules and anytime-quality curve

**Branch**: `feat/mg-758-764-auto-loop` | **Date**: 2026-12-06 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/761-mg-761-stop-rules-and-anytime-quality-curve/spec.md`

## Summary

A `RuleStopPolicy` (orchestration, Qt-free) implements the MG-758 `StopPolicy` interface with the fixed rule order
satisfied, budget (requests, seconds, cost, evaluations), patience, max_iterations, cancelled. The MG-758 loop gains
an anytime record per iteration (0 included) and a final state check; both are part of the run record (`anytime`,
`state_check`) and of its JSON. The best-so-far curve is the draft song's evaluation after each iteration (the greedy
or archive selector never stages a worse song), so it is monotone by construction and checked by the tests.

## Technical Context

**Language/Version**: C++20 (MSVC, Windows x64)

**Primary Dependencies**: mg_core: orchestration (AutonomyLoop, StopPolicy, LoopProgress, AutonomousMode::usage for
the session's elapsed seconds, request count and counted cost), analysis (`chebyshevScore` of R6-010 / MG-647)

**Storage**: none beyond the loop's draft writes; records are in the run value (MG-762 persists them)

**Testing**: CTest `core.r6_auto_stop_rules`, `core.r6_auto_anytime_curve` (mg_core_tests programs; every preset)

**Target Platform**: Windows x64 | **Project Type**: library + tests

**Performance Goals**: each test under 120 s in Release

**Constraints**: Qt-free, offline, deterministic (only the session's injected clock), no credentials or transcripts

**Scale/Scope**: 8 rule names, one record per iteration (at most 65)

## Constitution Check

I toolchain PASS; II offline deterministic (session clock only) PASS; III loop and engines unchanged apart from the
recorded fields PASS; IV n/a (no MIDI change) PASS; V test-first PASS; VI honest records (every stop named, cost 0
for mock labelled) PASS; VII no private data in records PASS. Post-design: PASS.

## Project Structure

```text
include/midigenesis/orchestration/autonomy_stop.h    (new: StopRules, RuleStopPolicy, LoopObjective, checkLoopState)
src/orchestration/autonomy_stop.cpp                  (new)
include/midigenesis/orchestration/autonomy_loop.h    (AnytimeRecord, StateCheck, LoopRun.anytime/stateCheck, LoopProgress fields)
src/orchestration/autonomy_loop.cpp                  (records appended each iteration; state check at the end)
tests/r6/autonomy/stop/auto_stop_rules_check.cpp     (core.r6_auto_stop_rules)
tests/r6/autonomy/stop/auto_anytime_curve_check.cpp  (core.r6_auto_anytime_curve)
tests/core/CMakeLists.txt
```

## Design

Contract: [contracts/stop-rules.md](contracts/stop-rules.md). Data model: [data-model.md](data-model.md).

1. `StopRules{patience=2, margin=0.01, maxIterations=8, evaluationBudget (optional, >=1), sessionBudget=true,
   cancel (atomic flag pointer)}`; `validateStopRules` (orch.auto.loop.options reasons).
2. `LoopObjective{satisfied, guardViolations, chebyshev}` from an evaluation: chebyshev = chebyshevScore of the hard
   checks' values (satisfied 1, else 1/(1+distance)), equal weights; no hard check -> 0. `improves(new, old, m)`:
   more satisfied, or equal and fewer guard violations, or both equal and chebyshev lower by at least m.
3. `RuleStopPolicy(rules)` (name `rules`; one policy object per run): on each call (before iteration i) in order:
   `satisfied` (best satisfies every hard check); budget from the session usage the loop read for the previous anytime record and passes in `LoopProgress` (journal requests + the run's
   mock requests >= maxRequests and the run asks the provider for repairs -> `budget_requests`; elapsed >= maxSeconds
   -> `budget_seconds`; counted cost > maxCost -> `budget_cost`), evaluations >= budget -> `budget_evaluations`;
   patience: the objective of the best after iteration i-1 against the stored best objective; improvement resets the
   counter; (i-1) - lastImprovement >= patience -> `patience`; i > maxIterations -> `max_iterations`; cancel set ->
   `cancelled`.
4. Loop (MG-758 file): `LoopProgress` gains `providerRepairs`; the loop appends `AnytimeRecord{iteration,
   evaluations, providerCalls, inputTokens, outputTokens, costMicros 0, elapsedSeconds (AutonomousMode::usage),
   bestSatisfied, hardTotal, families {brief, chord_fit, located: satisfied/total}, bestRevision, objective}` after
   iteration 0 is staged and after every iteration's select (or refusal); at the end `checkLoopState` re-reads the
   draft head, re-evaluates it and records `StateCheck{status ok|mismatch|not_applicable, selected, stored,
   recordedSatisfied, recheckedSatisfied}`. The rule order of the loop is: stop policy first, then the loop's fallback
   (no failed hard check -> `satisfied`).
5. `checkLoopState(song, branch, run)` is public so a later re-check (the planted mismatch) can repeat it.

## Assumptions

- The budget rules read the same usage as `AutonomousMode::admit` (journal attempts, the session clock, counted
  cost); the run's mock requests are added like admit's `pendingRequests`.
- `budget_requests` applies only when the run still needs provider requests (provider repairs); an offline run is
  never stopped by the request limit.
- The curve's quality axis is the satisfied hard-check count; the full objective is recorded beside it.

## Known issues

- Wall time is the session clock's elapsed whole seconds; sub-second compute is not resolved.
- `budget_cost` cannot be reached by an offline or mock run (cost 0, limit >= 0), so its loop-level stop is shown on
  scripted progress only (part A of core.r6_auto_stop_rules); the other seven rules stop real loop runs.
- Analyze round 1 (2026-12-06): 0 critical, 0 high, 3 low (FR-009 structural, T001 bind already done, scenario 3 vs FR-001 consistent); no change needed.

## Complexity Tracking

None.
