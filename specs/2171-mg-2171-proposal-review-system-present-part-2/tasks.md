# Tasks: Performance curve proposals (MG-2171)

**Input**: spec.md, plan.md, research.md, data-model.md, quickstart.md. Tests first (ledger test name).

## Phase 1: Setup and tests

- [x] T001 Write tests/core_standalone/performance_curves_check.cpp (inline MGL fixture, PPQ 96, 100 BPM, 4/4, sections A 4 bars and B 4 bars, a pad and a drum track) covering SC-001..SC-004, the last-section, drum, locked-track and bad-request cases, and two identical runs giving equal candidates (FR-008); register `backlog.cap_0535b.ac01_propose_tempo_pedal_cc_curves` (pass on "performance_curves_check: OK") in tests/core/CMakeLists.txt

## Phase 2: Foundational

- [x] T002 Declare `PerfCurve` (ritardando | sustain_pedal | expression_swell), `perfCurveName`, `PerfCurveRequest` (track, section, curve, slowdownPercent 5..50 default 20, bars 1..8 default 2), `PerfCurveCandidate` (id, curve, track, tempos [(tick, bpm)], controls, plan, seed, rationale), `PerfCurveResult` (candidates, dropped, error, provenance, ok()), `proposePerformanceCurves` and `performanceCurveProposal` in include/midigenesis/orchestration/expression_specialist.h
- [x] T003 Request validation in src/orchestration/specialists/performance_curves.cpp: unknown curve/track/section, bounds, bars > section length -> orch.expr.bad_request; locked track or section -> orch.expr.locked; drum/percussion track for pedal or swell -> orch.expr.bad_request naming the track (FR-006)

## Phase 3: User Story 1 - ritardando (P1)

- [x] T004 [US1] Ritardando candidate in src/orchestration/specialists/performance_curves.cpp: per beat of the last N bars, bpm_k = round(base x (1 - P/100 x k/K)), repeats skipped; base restored at the next section's start when not last; appended as TEMPO points (FR-002)

## Phase 4: User Story 2 - pedal and controller curves (P1)

- [x] T005 [US2] Sustain pedal and expression swell candidates in src/orchestration/specialists/performance_curves.cpp: one PATCH over the section bars with cc 64 127 at each bar's beat 1 and cc 64 0 at beat numerator + 1/2; cc 11 per beat from 64 to 127 linear (FR-003, FR-004)
- [x] T006 [US2] Dry run of every candidate (detail::planDryRun with the score's seed): dropped with a reason unless every note equals the current score's and the intended tempo points / controller events are present (FR-005); `performanceCurveProposal` returns a PlanRevision ChangeRequest by `expression_specialist` (FR-007)

## Phase 5: Polish

- [x] T007 Build Release through the build token; run `^backlog\.cap_0535b\.` and the expression specialist tests (FR-009); record results here

## Dependencies

T001 -> T002 -> T003 -> T004/T005 (same file, sequential) -> T006 -> T007.

## Results (2026-12-19)

Built targets `mg_core_tests` and `mg_gui` (agent-ninja-release, build token). Ran `ctest -R "^backlog\.cap_0[25][0-9][0-9]b?\."` through the test pool: 32 of 32 passed, including this feature's own tests. Under the coordinator's minimal-build rule (owner, 2026-12-18: own tests only) the wider suites named above are left to the batch gate.
