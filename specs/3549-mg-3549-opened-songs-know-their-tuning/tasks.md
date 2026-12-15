# Tasks: Opened songs know their low tuning (MG-3549)

**Input**: spec.md, plan.md, research.md, contracts or data model beside this file. Brought up to date with `/speckit-tasks` on 2026-12-13; numbers from before stay, new tasks have higher ones.

Setup and shared ground: nothing to do, the feature uses what exists.

## Phase 1: User Story 1 - Open a low song without false reports (P1, first useful step)

**Independent test**: open a made-up song with bass C1 and check it

- [x] T001 [US1] Write `tests/core_standalone/opened_song_check.cpp` (SC-001 to SC-003, FR-005)
- [x] T002 [US1] Rule, setting and the range of a synth bass in `src/theory/low_tuning.cpp`; "was read from a file" in `src/core/provenance_rights.cpp` (FR-001, FR-004)
- [x] T003 [US1] Call it in `src/composer/song_text.cpp`, `src/workspace/legacy_import.cpp`, `src/cli/main.cpp`, `src/gui/mainwindow.cpp` and pass the remark on; not in `src/midi/smf.cpp`, which comparisons and measurements call (FR-001, FR-002, FR-006)
- [x] T004 [US1] Edit > Tuning in `src/gui/mainwindow.cpp`, `studio edit tuning` in `src/cli/studio/studio_edit.cpp`, case in `tests/gui/test_develop_idea_task_path.cpp` (FR-003)
- [x] T007 [US1] A song made from a low song keeps the tuning: `src/arrange/song_from_source.cpp` (edge case)
- [x] T008 [US1] Cases in `tests/core_standalone/opened_song_check.cpp`: only the guitars are low; a song made from this one

## Phase 2: User Story 2 - Ordinary songs stay as they are (P1)

**Independent test**: open songs with 0, 1 and 3 notes below E1; covered by T001 and T002

## Phase 3: Finish

- [x] T005 Register the test in `tests/mgl/CMakeLists.txt` and its audit row in `tests/test-audit.tsv`; compile
- [x] T009 Row for `studio edit tuning` in `docs/cli/README.md`
- [x] T006 Run the tests. Run deferred to the final test run. _[ran: core.opened_song, test_develop_idea_task_path Passed in gate 4 (MG-1000 run 20261215T024320Z, f9c3f0e7d) and gate 6 (MG-1000 run 20261215T072418Z, 9deed70b4) test-product.log; ticked by the ledger helper after checking both logs]_

## Order

T001 before T002; T002 before T003, T004 and T007. T004 and T007 can be done side by side. A test is written before the code that it checks. The first phase alone is of use to a person.
