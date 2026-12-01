# Tasks: MG-544 Frame budget

**Input**: [spec.md](spec.md), [plan.md](plan.md), [data-model.md](data-model.md), [contracts/frame-budget-report.md](contracts/frame-budget-report.md)
**Tests**: required (constitution V, test-first).

## Phase 1: Setup

- [X] T001 Register sources S754 (web.dev RAIL) and S755 (Microsoft Learn high-resolution time stamps) in docs/research/sources.json, docs/research/source-register.md, docs/round3/research/research-review.md; notes in docs/round3/research/frame-budget.md

## Phase 2: Foundational (tests first)

- [X] T002 Write scripts/frame_budget_check.py per contracts/frame-budget-report.md (rows "3 cases x 3 gestures x 2 paths" for --record; runs "exactly metadata.runs entries when measured"; "0 <= p50 <= p95 <= max per run"; labels = p95_median_ms <= 16.7 / 33.0; "not_available rows carry no runs and no labels"; overlay rows need overlay_batches > 0; personal paths rejected) with --selftest
- [X] T003 [P] Fixtures tests/fixtures/perf/frame_budget_valid.json and negatives frame_budget_missing_row.json, frame_budget_bad_label.json, frame_budget_bad_runs.json, frame_budget_no_overlay.json
- [X] T004 Register perf.frame_budget_checker and perf.frame_budget_record in tests/performance.cmake; red-phase log .autonomy/evidence/MG-544/red-phase.log

## Phase 3: User Story 1 - frame cost of real gestures (P1) MVP

- [X] T005 [US1] tests/tools/frame_budget_bench.cpp: roll set-up per case (StudioDocument + LayeredRollEditor + LayeredRollWidget 1200x600, active track 3), gestures scroll/zoom/overlay per plan.md, raster timing (setViewport [+ setPlayhead] + QWidget::render), accelerated timing (setViewport + currentDrawList + paintRollFrame into an FBO + glFinish) when an OpenGL context exists, warm-up + 3 runs, nearest-rank stats, median-of-runs labels, JSON report, exit codes 0/1/2/3
- [X] T006 [US1] CTest perf.frame_budget_smoke (song160, 12 frames, offscreen) + checker --smoke

## Phase 4: User Story 2 - hardware, build and variance (P1)

- [X] T007 [US2] Metadata in frame_budget_bench.cpp: CPU, processors, memory, OS, compiler, Qt, build config, platform, UTC time, load before/after, GL renderer/vendor/version, software_gl (isSoftwareRenderer), remote_session

## Phase 5: User Story 3 - same picture (P2)

- [X] T008 [US3] Per row: overlay batches and digest of frame 0; the accelerated path paints exactly that list; overlay rows must contain overlay batches (bench fails otherwise)

## Phase 6: Polish

- [X] T009 Native run (windows platform): .autonomy/evidence/MG-544/frame-budget.json + console log; summarize rows, targets met/missed, hardware, load, limits in docs/round3/research/frame-budget.md
- [X] T010 Release build -j 16, targeted ctest (perf.frame_budget*, roll regressions), Qt-free core build + core ctest; .autonomy/evidence/MG-544/verification.log

## Dependencies

T002-T004 before T005; T005 before T006-T009. MVP: US1.

## Real-validation (owner)

Hardware-GPU console run and a designated reference host are owner-pending; this feature records this host only.

## Phase 7: Convergence

- [X] T011 Document the per-row `frames` field (notes1m 24, others 240) in data-model.md and contracts/frame-budget-report.md to match the bench and checker per spec Clarifications amendment (partial)
