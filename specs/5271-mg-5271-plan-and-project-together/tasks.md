# Tasks: The plan and the project of a change are saved together

**Input**: [spec.md](spec.md), [plan.md](plan.md), [research.md](research.md), [data-model.md](data-model.md), [contracts](contracts/plan-project-pair.md)

**Boxes**: left open by the author; the lead has them ticked from outside. What was done stands at the end of a line once it is there.

## Phase 1: Tests that need no new module

- [ ] T001 [US1] tests/cli/mgl/mg5271_failed_save.cmake and its registration in tests/mgl/CMakeLists.txt: the project, then the plan, can't be replaced; patch and fill; no plan there before; the same command again; the same file for both (FR-001, FR-002, FR-010)
- [ ] T002 [US2] tests/core_standalone/mg5271_killed_check.cpp: the real `mgl patch` is stopped as soon as the plan is new, many times; then `mgl revision` (SC-002)
- [ ] T003 Red: T001 and T002 on the unchanged program, output kept beside this file (SC-001). Done: project, plan, same and the stopped command red, 20 of 20 pairs split; `whole` guards today's behaviour; [red-f1f396e88e.txt](red-f1f396e88e.txt)

## Phase 2: Repair

- [ ] T004 [US1] [US2] include/midigenesis/core/plan_project_pair.h and src/core/plan_project_pair.cpp (FR-001 to FR-008, FR-010)
- [ ] T005 [US1] `mgl patch` and `mgl fill` save through it, src/cli/mgl_cli.cpp (FR-001, FR-002, FR-009)
- [ ] T006 [US2] `mgl patch`, `mgl fill` and `mgl revision` look for an unfinished save, src/cli/mgl_cli.cpp (FR-004, FR-005)
- [ ] T007 docs/mgl/README.md: what holds after a failure and after a stop

## Phase 3: Proof

- [ ] T008 [US2] tests/core_standalone/mg5271_pair_check.cpp: a child program ends itself after each step; every row of the table in data-model.md; another plan; a damaged note; a moved folder; two programs (FR-003 to FR-008)
- [ ] T012 The list of song writers (MG-3936) knows the new way to save: tests/core_standalone/locks_before_saving_check.cpp, tests/cli/song_writers.tsv
- [ ] T009 [US3] Green: T001, T002, T008 and the existing tests of the commands, unchanged (FR-009, SC-003, SC-004). Done on macOS: 15 of 15; [green-macos.txt](green-macos.txt)
- [ ] T010 Core and full suites on macOS. Done: core 3278 of 3278, full 5820 of 5822, both red ones explained; [green-suites-9f0ef3330f.txt](green-suites-9f0ef3330f.txt)
- [ ] T011 Windows and Linux: the lead's gate (not possible on the Mac)

## Order

T001 and T002 before T003, all before T004. T005 to T007 after T004. T008 after T004. T001 and T002 can be written side by side.
The smallest useful part is US1 (T001, T004, T005).

## Phase 4: Convergence

- [ ] T013 Check what the real commands say after a stop, and that `mgl revision` and the dry run change no file, in tests/core_standalone/mg5271_killed_check.cpp per FR-004, FR-005 (partial). Done: 20 of 20 stopped between the two files; [green-macos.txt](green-macos.txt)

## Phase 5: After the outside reading of dbbe452e71 (docs/lab/macos.md, 2026-12-28 13:56 EST)

- [ ] T014 F4: count only real stops, demand one between the two files, in tests/core_standalone/mg5271_killed_check.cpp. Done: 20 of 20 really stopped, all between the two files
- [ ] T015 F1: a note or a file that can't be read stops the command, a damaged note is named, in src/core/plan_project_pair.cpp and src/cli/mgl_cli.cpp; cases noAccess and damagedNotes. Done
- [ ] T016 F3: the project of the stopped save is kept under a name of its own, in src/core/plan_project_pair.cpp; case changedSince. Done
- [ ] T017 F2: the lock is held from the reading to the saving, in src/cli/mgl_cli.cpp; case waitsWithReading in tests/core_standalone/mg5271_killed_check.cpp. Done; shown red in T023
- [ ] T018 S2, S3, S5: the save's own names refused before the reading, news also when a save fails, "isn't finished"; cases capitals and stops. Done
- [ ] T019 Texts: S1, S4, S6, Limits and the reader's sentences for the checklists, in spec.md, docs/mgl/README.md, contracts. Done; the boxes stay open
- [ ] T020 Windows: case heldFiles in tests/core_standalone/mg5271_pair_check.cpp (project, plan, between the two, after a stop, read-only). Written on the Mac, where it does nothing; the lead runs it on Windows

## Phase 6: After the second reading (docs/lab/macos.md, 2026-12-28 14:32 EST)

- [ ] T021 N1, N2, N5, N6: the note is deleted like a held file, one song is kept once and never written over another file, the words, in src/core/plan_project_pair.cpp; cases note_again, held_note (Windows), changedSince, damagedNotes. Done; held_note waits for Windows
- [ ] T022 N4: the note's name in capitals; case capitals_note. Done
- [ ] T023 F2 shown red: waitsWithReading takes only the lock that the old program has, too, and waits for the start of the fill, in tests/core_standalone/mg5271_killed_check.cpp; run on dbbe452e71. Done: red there, green now; [red-lock-dbbe452e71.txt](red-lock-dbbe452e71.txt)
- [ ] T024 N3, N7, N8: docs/mgl/README.md, data-model.md, spec.md. Done
- [ ] T025 For Windows compilers: `if constexpr` and the check of the holder in heldFiles. Done

## Phase 7: At the join with MG-4759 (2026-12-29)

- [ ] T026 Reader's point M1: on a disk without an exclusive rename the kept project is created by `platform::writeFileIfNew`, never by a replacing write, in src/core/plan_project_pair.cpp; cases kept_simple_disk and kept_name_taken in tests/core_standalone/mg5271_pair_check.cpp
