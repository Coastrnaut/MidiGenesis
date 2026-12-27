# Tasks: A merge brings every change it can, and names every change it leaves out (MG-4159)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/merge-report.md, quickstart.md

**Tests**: required (each AC has a test on the user's way with its planted fault, SC-005).

## Phase 1: Setup

- [X] T001 Read the change.commit request shape (`midigenesis_ws command DIR --request`) and how a chord, a section's energy and a metadata entry are carried in the score JSON, for the test fixture in tests/cli/studio/branch/merge_drops.cmake

## Phase 2: Foundational (tests first)

- [X] T002 Write tests/cli/studio/branch/merge_drops.cmake with helpers: import main-01.mgl, create branch `alt`, export the alt score, change one chord (`bass` = root+7), one section's `energy` (0.11) and one setting (remove `pad_bass_guard`), commit with change.commit, run `studio branch merge --json` (dry run and apply)
- [X] T003 Register backlog.mg4159.ac01..ac04 in tests/cli/CMakeLists.txt (same guard and environment as backlog.mg4158.*), and check tests/governance/gate_core_step/core-step-dropped-tests.tsv needs no row

## Phase 3: User Story 1 - whole-song merge brings or names (P1)

**Independent test**: backlog.mg4159.ac01

- [X] T004 [US1] ac01 in tests/cli/studio/branch/merge_drops.cmake: whole-branch dry run lists `chord:<tick>`, `section:<bar>`, `setting:pad_bass_guard` in taken (or each in left_out with a reason); apply; main's exported score has the chord, the energy and the setting change; preview and apply reports agree (FR-004); planted: an empty report (taken without the three, left_out empty) fails the same check
- [X] T005 [US1] Whole-song scope takes chords and sections in src/workspace/selective_merge.cpp stageMerge step 3 (`wholeSong = scope.tracks.empty() && !scope.begin && !scope.end`)
- [X] T006 [US1] Settings as song-wide parts in src/workspace/selective_merge.cpp: keys of the three metadata maps minus `engines.bars.*`, `preview.sound.*`, `locks.regions`, `merge.numbers`, `mgl.plan`, `workspace.projectId`; MG-3563 change rule; whole song: takeWhole as `setting:<key>`; else left_out `outside_scope` / `both_changed` / `locked`
- [X] T007 [US1] Comment of MergeScope in include/midigenesis/workspace/selective_merge.h states the whole-song rule

## Phase 4: User Story 2 - partial merge names what lies outside (P1)

**Independent test**: backlog.mg4159.ac02, backlog.mg4159.ac02_window

- [X] T008 [US2] ac02 in tests/cli/studio/branch/merge_drops.cmake: `--bars` covering the chord: chord taken, section and setting left_out `outside_scope`; `--track 2`: chord, section, setting each `outside_scope`; planted: an empty left_out fails
- [X] T009 [US2] Name out-of-scope chords, sections and constraints in src/workspace/selective_merge.cpp (`chord:<start>`, `section:<startBar>`, `constraint:<id>`, reason `outside_scope`)
- [X] T010 [US2] Window case `wholeSongBringsChordsAndNames` in tests/gui/test_studio_merge.cpp and test backlog.mg4159.ac02_window in tests/qt/CMakeLists.txt: whole song takes the chord and section; active track names them in the left-out list; bar range likewise; planted: the old scope (chords and sections only with bars) leaves the whole-song staged merge without the chord
- [X] T011 [US2] Whole-song label in src/gui/merge_dialog.cpp names chords, sections and settings

## Phase 5: User Story 3 - changed on both sides (P2)

**Independent test**: backlog.mg4159.ac03

- [X] T012 [US3] ac03 in tests/cli/studio/branch/merge_drops.cmake: main changes the same chord and section differently and the same setting: dry run exit 7 with conflicts `chord:<tick>` and `section:<bar>`; setting in left_out `both_changed`; main unchanged; planted: without main's change the chord is taken, not a conflict

## Phase 6: User Story 4 - merge that takes nothing (P2)

**Independent test**: backlog.mg4159.ac04

- [X] T013 [US4] ac04 in tests/cli/studio/branch/merge_drops.cmake: a track scope with no change: exit 7, error `ws.merge.nothing_taken`, message names left_out and "nothing was written", report `nothing_taken: true`; main unchanged; planted: a scope with a change exits 0 and `nothing_taken: false`
- [X] T014 [US4] `ws.merge.nothing_taken` in src/workspace/merge_action.cpp runMergeAction (merges only; conflicts keep `ws.merge.conflicts`), report field `nothing_taken` in mergeActionReport
- [X] T015 [US4] Exit mapping of `ws.merge.nothing_taken` to kExitRefused in src/cli/studio/studio_core.cpp, and the report beside the error in src/cli/studio/studio_branch.cpp

## Phase 7: Polish

- [X] T016 docs/cli/README.md: one sentence on the merge row (whole song brings chords, sections and settings; nothing taken is refused)
- [X] T017 Build `--target mg_core_tests midigenesis_ws midigenesis_studio_core mg_studio_tests`; check program times; regenerate command-catalog.md, cli-reference.md and interface-index.json if the output changed
- [X] T018 Run `^(backlog\.mg4159\.|gui\.merge\.|backlog\.mg4158\.)` plus the touched-area merge tests (`merge|branch` under cli and workspace) and governance.gate_core_step_dropped_list, governance.interface_index

## Dependencies

T001 → T002 → T003; tests (T004, T008, T010, T012, T013) before their code (T005-T006, T009, T011, T014-T015); T017 after all code; T018 last. US1 and US2 share selective_merge.cpp (sequential).

## Parallel

T010/T011 (window) can run beside T014/T015 (merge action, exit mapping): different files.

## Strategy

MVP is US1 (the silent loss on a whole merge). US2-US4 follow in the same build.
