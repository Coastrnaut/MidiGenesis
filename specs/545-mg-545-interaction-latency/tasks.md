# Tasks: MG-545 Interaction latency

**Input**: [spec.md](spec.md), [plan.md](plan.md), [data-model.md](data-model.md), [contracts/latency-report.md](contracts/latency-report.md)
**Tests**: required (constitution V, test-first).

## Phase 1: Setup

- [X] T001 Register sources S756 (Nielsen, response time limits) and S757 (Qt QCoreApplication::sendEvent) in docs/research/sources.json, docs/research/source-register.md, docs/round3/research/research-review.md; notes in docs/round3/research/interaction-latency.md

## Phase 2: Foundational (tests first)

- [X] T002 Write scripts/interaction_latency_check.py per contracts/latency-report.md ("target_applies (true only for click_select, drag_preview, commit)", "meets_100 (present iff target_applies; equals p95_median_ms <= 100)", "effects_verified (== samples x runs)", runs "exactly metadata.runs") with --selftest
- [X] T003 [P] Fixtures tests/fixtures/perf/interaction_latency_valid.json and negatives interaction_latency_missing_row.json, interaction_latency_bad_label.json, interaction_latency_label_on_core.json, interaction_latency_unverified.json
- [X] T004 Register perf.interaction_latency_checker and perf.interaction_latency_record in tests/performance.cmake; red-phase log .autonomy/evidence/MG-545/red-phase.log

## Phase 3: User Story 1 - how fast the roll answers (P1) MVP

- [X] T005 [US1] tests/tools/interaction_latency_bench.cpp: per case a temporary workspace, roll with active track 3, points from drawnNotes of the active track; core hit test, click select, drag preview, commit, durable flush timed per plan.md; three runs; JSON report; exit codes 0/1/2/3
- [X] T006 [US1] CTest perf.interaction_latency_smoke (song160, small counts, offscreen) + checker --smoke via tests/perf/interaction_latency_smoke.cmake

## Phase 4: User Story 2 - real path, not a fake (P1)

- [X] T007 [US2] Effect checks in interaction_latency_bench.cpp: selection equals the clicked note; dragging during moves; song bytes changed after release; revision sequence +1 after the flush; undo restores the pre-drag bytes; any failure fails the run

## Phase 5: User Story 3 - hardware and variance (P2)

- [X] T008 [US3] Metadata (CPU, processors, memory, OS, compiler, Qt, build, platform, time, load before/after) and per-row spread

## Phase 6: Polish

- [X] T009 Native run: .autonomy/evidence/MG-545/latency.json + log; summary with notes100k labels and limits in docs/round3/research/interaction-latency.md
- [X] T010 Release build -j 16, targeted ctest (perf.interaction_latency*, roll and workspace regressions), Qt-free core build + core ctest; .autonomy/evidence/MG-545/verification.log

## Dependencies

T002-T004 before T005; T005/T007 before T009. MVP: US1 + US2 (effect checks are part of measuring honestly).

## Real-validation (owner)

End-to-end latency with OS input and display (e.g. a high-speed camera) is outside this feature; reference host owner-pending.

## Phase 7: Convergence

- [X] T011 Document the effect checks as implemented (the dragged note's start before/after instead of whole-song bytes, a paint-event counter with QWidget::render ending each sample instead of repaint()) in docs/round3/research/interaction-latency.md and contracts/latency-report.md per US2 and plan: input path (partial)
