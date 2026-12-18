# Tasks: Experiment atomic bundles, auto-split, generator add/remove and lane replace (MG-3644)

**Input**: spec.md, plan.md, data-model.md, contracts/, research.md, quickstart.md
**Order**: lane replace (US4) first, owner decision 175; then US3, US2, US1.

## Phase 1: Setup

- [x] T001 Reproduce the current behaviour on `tests/fixtures/chart/funk-002.mgchart` (swap bundle, >512 bundle, strategy that changes note count) with the Release build and record the outcomes in specs/3644-mg-3644-experiment-atomic-bundles/research.md

## Phase 2: Foundational

- [x] T002 Declare `Result<Json> replaceChart(const Json& request)` in include/midigenesis/mgl/chart_writer.h

## Phase 3: User Story 4 - Lane replace (P2, top priority by decision 175)

**Goal**: whole-lane generator output applied, scored and accepted as one choice.
**Independent test**: tests/cli/chart_replace.cmake and the replace case of atomic_bundles_test.py.

- [x] T003 [US4] Implement `replaceChart` in src/mgl/chart_writer.cpp: schema `mg.chart.replace/1`, parent digest, "lanes (1..16)", unique lane codes, notes "start ≥ 0, duration ≥ 1, pitch 0..127, velocity 1..127", split by section with crossing notes equal to the parent's, unchanged sections skipped, final-state same-pitch overlap check naming lane, pitch and ticks, per-section writes through `writeChart` with `boundary_policy: preserve`, answer `mg.chart.replace.result/1`
- [x] T004 [US4] Add the `chart-replace REQUEST.json --base PARENT [--out NEW]` command (option table, usage line, atomic `--out` only on success) in src/cli/main.cpp
- [x] T005 [US4] Add tests/cli/chart_replace.cmake (add, remove, repitch, unchanged identical bytes, crossing refusal, overlap refusal by name, stale digest, no `--out` on refusal) and register `cli.chart_replace` in tests/cli/CMakeLists.txt
- [x] T006 [US4] Accept `{"replace": {"path","sha256"}}` morph batch entries (≤ 8 MiB, digest at read) and pass them as choices in scripts/experiments/review/experiment.py
- [x] T007 [US4] Pass `replace` edits through the job check (digest checked again) in scripts/experiments/review/review_queue.py
- [x] T008 [US4] Apply a `replace` edit through `chart-replace` in `evaluate`, build per-scope change records and row fields `replaced_lanes`, `notes_added`, `notes_removed` in scripts/experiments/review/chart_review.py
- [x] T009 [US4] Run `accept.accept` for replace rows and rows whose note count changed; store `acceptance`; eligible only on "strict pass" in scripts/experiments/review/experiment.py
- [x] T010 [US4] Add scripts/experiments/review/tests/atomic_bundles_test.py (replace entry end to end with acceptance attached; mixed batch kinds) and register `cli.experiment_atomic_bundles` in tests/cli/CMakeLists.txt

## Phase 4: User Story 3 - Generators add and remove notes (P1)

- [x] T011 [US3] Turn chart-morph strategy identity refusals into added notes and `strategy` omissions in src/mgl/chart_writer.cpp
- [x] T012 [US3] Replace the strategy-morph pitch/attack-count readback with a check against the writer's answer in scripts/experiments/review/chart_review.py
- [x] T013 [US3] Make `attack_count_changed` report-only in scripts/experiments/review/accept.py (update its docstring)
- [x] T014 [US3] Add added-notes and removed-notes generator step cases to scripts/experiments/review/tests/atomic_bundles_test.py

## Phase 5: User Story 2 - Final-state overlap (P1)

- [x] T015 [US2] Map a writer overlap reason to the bundle positions (with parts) of the edits involved in scripts/experiments/review/chart_review.py
- [x] T016 [US2] Add the swap-applies, true-overlap-names-edits and failure-leaves-no-state cases to scripts/experiments/review/tests/atomic_bundles_test.py

## Phase 6: User Story 1 - Auto-split (P1)

- [x] T017 [US1] Raise the choice cap to 4096 and record `parts` in scripts/experiments/review/experiment.py, review_queue.py and chart_review.py (groups and the expanded-bundle check)
- [x] T018 [US1] Add the 600-edit split case and the 4097 refusal to scripts/experiments/review/tests/atomic_bundles_test.py; adjust the 512-limit expectation in scripts/experiments/review/tests/chart_review_test.py if it asserts the old cap

## Phase 7: Polish

- [x] T021 [US3] Label every row, verified entry and finalist with `category` (decision 181, FR-016) in scripts/experiments/review/experiment.py and test it in scripts/experiments/review/tests/atomic_bundles_test.py
- [x] T019 Report the changed 512-edit behaviour to the lead for Music, who owns docs/lab/engineering/revise.md (no edit to that file here); note it in specs/3644-mg-3644-experiment-atomic-bundles/quickstart.md
- [x] T022 [US1] Round 6 counting fix (FR-017): gross expanded cap for every kind before writes and scoring, conflicting-write refusal, mg.mutation_cost/1 record, 511/512/513, 4096/4097 and mid-bundle refusal tests in scripts/experiments/review/chart_review.py, experiment.py, review_evidence.py and tests/atomic_bundles_test.py
- [x] T023 [US1] Process-kill interruption test: the runner process tree is killed while it writes a part-2 scope of a 600-entry bundle; no kept record, the parent unchanged, and the same workspace resumes to the clean run's result (scripts/experiments/review/tests/atomic_bundles_test.py)
- [X] T020 Build Release, run the targeted tests (feature, cli chart, experiment, lifecycle suites and `ctest --preset agent-ninja-product`, including the existing resume and replay cases of core.experiment_contract for FR-014) and record the results in specs/3644-mg-3644-experiment-atomic-bundles/quickstart.md

## Dependencies

T002 → T003 → T004 → T005; T003..T004 → T008 → T009 → T010. US3, US2 and US1 depend only on Phase 2 and touch the
same Python files as US4, so they run after it. T020 last.

## Parallel examples

T005 (CMake test) and T006/T007 (Python plan reading) can be written in parallel once T004's contract is fixed;
T013 (accept.py) is independent of everything else.

## Implementation strategy

MVP = US4 (lane replace end to end), reported to the lead as soon as it works; then US3, US2, US1.
