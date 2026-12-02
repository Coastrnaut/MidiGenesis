# Tasks: MG-553 New user workflow

**Input**: [spec.md](spec.md), [plan.md](plan.md), [data-model.md](data-model.md), [contracts/acceptance-records.md](contracts/acceptance-records.md)
**Tests**: required (constitution V, test-first).

## Phase 1: Setup

- [X] T001 Register source S932 (Kleppmann et al., Local-first software, Onward! 2019) in docs/research/sources.json and docs/research/source-register.md; notes in docs/round3/research/new-user-workflow.md

## Phase 2: Foundational (tests first)

- [X] T002 Extend scripts/task_success_check.py with the acceptance rules ("status in met | not_met | gap"; "not_met => run outcome failed"; "gap => at least one gap step in the run"; "the same condition appears at most once per run"; "every run of a journey lists the same conditions") and `--require-acceptance`; add negative fixtures tests/fixtures/usability/task_success_accept_notmet.json and task_success_accept_gap.json; update the selftest count in tests/usability.cmake (12 -> 14)
- [X] T003 Harness: `Journey::launch` (Workspace, Legacy, Timed), `Harness::openStudio(bool withWorkspace)`, counting credential store (reads, writes per run), `Harness::acceptance(condition, status, evidence)` and the report field in tests/tools/task_harness/harness.{h,cpp} and main.cpp
- [X] T004 Red phase: checker selftest with the new negative fixtures before the rules exist; smoke requiring new_user,new_user_workspace before the journeys exist; .autonomy/evidence/MG-553/red-phase.log

## Phase 3: User Story 1 - first launch to a saved song (P1)

- [X] T005 [US1] Journey `new_user` (Legacy launch) in tests/tools/task_harness/journeys_new_user.cpp: describe (no click when the description has first-run focus), create, listen, gap create_song_workspace (owner MG-448), save_cancel_probe (refused_expected), save to a project file; oracles: notes, saved file loads with the same song, credential writes 0, no network; acceptance no_credentials met, workspace_before_compose gap

## Phase 4: User Story 2 - workspace before composing (P1)

- [X] T006 [US2] Journey `new_user_workspace` (Timed launch): launch step, pre-compose oracle (attached, writable, workspace.sqlite exists, committed token non-empty), describe, create, listen, Ctrl+S; oracles: history +1, second reader, credentials, no network; acceptance both met
- [X] T007 [US2] Register both journeys in main.cpp; add their ids to the smoke REQUIRE list and add usability.new_user_record in tests/usability.cmake

## Phase 5: Polish

- [X] T008 Timed Release record (3 runs, benchmark check first): .autonomy/evidence/MG-553/new-user.json + log; checker --record --require-acceptance
- [X] T009 docs/round3/evaluation/task-success.md MG-553 section (table, acceptance, gap MG-448, limitations)
- [X] T010 Release build -j 16, ctest usability.* and governance/docs, research_check; .autonomy/evidence/MG-553/verification.log (core unchanged: Qt-free core Release build reused from MG-552 unless core sources changed)

## Dependencies

T002-T004 before T005-T006; T007 before T008. MVP: US1 + US2 (both P1).

## Phase 6: Convergence

- [X] T011 Record in the verification log that the Release build ran with -j 6 (lead instruction after host memory exhaustion) instead of -j 16, and that the Qt-free core was not rebuilt because MG-553 changes only the test tool, the checker, fixtures and documents per T010 (partial)
- [X] T012 State in docs/round3/evaluation/task-success.md that the pre-compose oracle checks for a non-empty SQLite database file in the song folder (the database file name is the adapter's choice) rather than the literal name workspace.sqlite named in T006 (partial)
