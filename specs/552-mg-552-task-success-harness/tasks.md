# Tasks: MG-552 Task success harness

**Input**: [spec.md](spec.md), [plan.md](plan.md), [data-model.md](data-model.md), [contracts/task-success-report.md](contracts/task-success-report.md)
**Tests**: required (constitution V, test-first).

## Phase 1: Setup

- [X] T001 Register sources S930 (Sauro, 10 Things To Know About Task Times) and S931 (Nielsen and Budiu, Success Rate) in docs/research/sources.json and docs/research/source-register.md; notes in docs/round3/research/task-success-harness.md

## Phase 2: Foundational (tests first)

- [X] T002 Write scripts/task_success_check.py per contracts/task-success-report.md ("scripted" and "not a usability result" in label; stats recomputed; "counts identical across runs"; gap owner `MG-\d{3}`; timing null iff counts_only; no user-profile path or e-mail; --record needs Release, runs >= 3, completion_rate == 1) with --selftest
- [X] T003 [P] Fixtures tests/fixtures/usability/task_success_valid.json and negatives task_success_{nolabel,claim,stats,unstable,gap_owner,timing,path,outcome,missing}.json (missing = --require of an absent journey)
- [X] T004 Harness framework tests/tools/task_harness/harness.h, harness.cpp, main.cpp (window lifecycle, input counters, modal poll, steps, oracles, report, host load, concurrency guard, timeout, exit codes) with an empty journey registry; register usability.task_success_checker, usability.task_success_smoke and usability.task_success_record in tests/usability.cmake (included from tests/CMakeLists.txt)
- [X] T005 Red phase: checker selftest before the checker exists and the smoke with no journeys (fails: required journeys missing); .autonomy/evidence/MG-552/red-phase.log

## Phase 3: User Story 1 - six base journeys (P1)

- [X] T006 [US1] first_song journey in tests/tools/task_harness/journeys_base.cpp (Compose page prompt, Create, wait, Listen; oracle notes, committed token, history)
- [X] T007 [US1] edit journey (Ctrl+2, roll focus, Ctrl+Right, Ctrl+Space, Up; oracle one version, only active track, pitch +1)
- [X] T008 [US1] arrangement journey (Ctrl+3, View > Section inspector, Duplicate after itself, Preview, Commit; oracle one version, sections +1)
- [X] T009 [US1] compare journey (untimed plan setup; workbench via menu, Proposals tab, Generate, select, Compare, Approve; oracle compare text, one version; gap MG-511)
- [X] T010 [US1] restore journey (cancel probe refused_expected; restore oldest; oracle content equals chosen version, history +1)
- [X] T011 [US1] resume journey (Ctrl+Q, reopen the same folder; oracle same token and song, no network object)

## Phase 4: User Story 2 - measurements (P1)

- [X] T012 [US2] Per-journey statistics (completion rate, step error rate, refused_expected, gap steps, counts_stable, time median/min/max) and host record in harness.cpp; native counts-only smoke passes
- [X] T013 [US2] Timed Release record with 3 runs after checking no other benchmark process runs: .autonomy/evidence/MG-552/task-success.json + log with host load

## Phase 5: User Story 3 - labelling (P1)

- [X] T014 [US3] docs/round3/evaluation/task-success.md: method, label, per-journey table from the record, gaps, limitations (scripted, offscreen, synthetic input, host load)

## Phase 6: User Story 4 - gaps and extension (P2)

- [X] T015 [US4] Gap steps recorded for unreachable composer/comparison panels with owners; `--journeys` selection; journey registry documented in harness.h for MG-553..557

## Phase 7: Polish

- [X] T016 Release build -j 16, targeted ctest (usability.*, perf.*checker, governance/docs), Qt-free core Release build and core ctest; research_check; .autonomy/evidence/MG-552/verification.log

## Dependencies

T002-T005 before T006; T006-T011 before T012-T013; T013 before T014. MVP: US1 + US2.

## Optional real validation

An owner walkthrough of the same journeys on a visible desktop would be separate human evidence; not required and not
claimed.

## Phase 8: Convergence

- [X] T017 Record in docs/round3/evaluation/task-success.md that the edit journey selects by clicking a visible note of the active track (after X fit and Alt+Down only when none is visible) and transposes with Up, instead of the Ctrl+Right/Ctrl+Space path named in T007, and that restore picks the first song version (the oldest entry is the empty workspace version) per plan: Base journeys (partial)
- [X] T018 Justify the LayeredRollEditor rebind fix and tests/gui/test_roll_commit_rebind.cpp (outside the planned file list; found by the edit journey, F1) in the evaluation document and the final report per Constitution V (unrequested)
- [X] T019 Extend tests/usability/task_success_smoke.cmake with the usage refusal (missing --out, exit 2) next to the existing-report refusal (exit 3) per FR-011 (partial)
- [X] T020 Write .autonomy/evidence/MG-552/verification.log (Release build, targeted ctest counts, Qt-free core Release build and core ctest, research_check) per T016 (partial)
