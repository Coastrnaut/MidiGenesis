# Tasks: The plan and the project of a change are saved together

**Input**: [spec.md](spec.md), [plan.md](plan.md), [research.md](research.md), [data-model.md](data-model.md), [contracts](contracts/plan-project-pair.md)

**Boxes**: left open by the author; the lead has them ticked from outside. What was done stands at the end of a line once it is there.

## Phase 1: Tests that need no new module

- [x] T001 [US1] (gate 30, run 20261230T205951Z at 1071ab1513, C:/GIT/MidiGenesis-tmp/evidence-backup-g30/test-product.log, sha256 cd67b8a57e: cli.mg5271.project, plan, same, whole no. 5306 to 5309 Passed) tests/cli/mgl/mg5271_failed_save.cmake and its registration in tests/mgl/CMakeLists.txt: the project, then the plan, can't be replaced; patch and fill; no plan there before; the same command again; the same file for both (FR-001, FR-002, FR-010)
- [x] T002 [US2] (the same log: core.mg5271_killed_command no. 5311 Passed) tests/core_standalone/mg5271_killed_check.cpp: the real `mgl patch` is stopped as soon as the plan is new, many times; then `mgl revision` (SC-002)
- [x] T003 (red log beside this file, red-f1f396e88e.txt; independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34c.md, sha256 81016a0246, read at cd0451833d) Red: T001 and T002 on the unchanged program, output kept beside this file (SC-001). Done: project, plan, same and the stopped command red, 20 of 20 pairs split; `whole` guards today's behaviour; [red-f1f396e88e.txt](red-f1f396e88e.txt)

## Phase 2: Repair

- [x] T004 [US1] [US2] (the log of T001, gate 30: core.mg5271_pair no. 5310 Passed) include/midigenesis/core/plan_project_pair.h and src/core/plan_project_pair.cpp (FR-001 to FR-008, FR-010)
- [x] T005 [US1] (the same log: cli.mg5271.project, plan, same, whole Passed) `mgl patch` and `mgl fill` save through it, src/cli/mgl_cli.cpp (FR-001, FR-002, FR-009)
- [x] T006 [US2] (the same log: core.mg5271_killed_command no. 5311 Passed) `mgl patch`, `mgl fill` and `mgl revision` look for an unfinished save, src/cli/mgl_cli.cpp (FR-004, FR-005)
- [x] T007 (a text; independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34c.md, sha256 81016a0246, read at cd0451833d; the owner's answer of 12-30 21:08, closeout/owner-answers-gate-17.txt) docs/mgl/README.md: what holds after a failure and after a stop

## Phase 3: Proof

- [x] T008 [US2] (the same log: core.mg5271_pair no. 5310 Passed) tests/core_standalone/mg5271_pair_check.cpp: a child program ends itself after each step; every row of the table in data-model.md; another plan; a damaged note; a moved folder; two programs (FR-003 to FR-008)
- [x] T012 (the same log: cli.locks_before_saving_writers no. 4067, cli.locks_before_saving_commands no. 4066 Passed) The list of song writers (MG-3936) knows the new way to save: tests/core_standalone/locks_before_saving_check.cpp, tests/cli/song_writers.tsv
- [x] T009 [US3] (gate 32, run 20261230T231236Z at cd0451833d, C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log, sha256 a8c23d45e4: cli.mg5271.* no. 5309 to 5312, core.mg5271_pair no. 5313, core.mg5271_killed_command no. 5314, cli.mg4160.* no. 5305 to 5308, mcp.mg4160.rest no. 5315, cli.mgl_patch_flow no. 5144, cli.locks_before_saving_* no. 4068 to 4070 Passed; independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34c.md, sha256 81016a0246, read at cd0451833d) Green: T001, T002, T008 and the existing tests of the commands, unchanged (FR-009, SC-003, SC-004). Done on macOS: 15 of 15; [green-macos.txt](green-macos.txt)
- [x] T010 (ticked 2026-12-31 from C:/GIT/MidiGenesis-tmp/closeout/reads-low-6.fixed-705ae3b724.md, sha256 705ae3b724, independent reader, part 1 MG-5271 T010, read at 04fea56c46; macos-ci jobs 163865473355, 163927491346 and 163971979154) Core and full suites on macOS. Done: core 3278 of 3278, full 5820 of 5822, both red ones explained; [green-suites-9f0ef3330f.txt](green-suites-9f0ef3330f.txt)
  Facts for the reader (2026-12-31): after the mend of the pair test (249c6c8946) macos-ci ran twice with it. Core suite: run 52925483357 at e11602c2f6, 3433 of 3433, and run 52944965663 at 12aea8e0ab, 3436 of 3436 Passed; there cli.mg5271.* are no. 2412 to 2415, core.mg5271_pair no. 2416 and core.mg5271_killed_command no. 2417. Full suite: run 52925483357, 3030 of 3043 in three parts; the 13 red ones are tests of other subjects (the changed-branch windows of MG-5308, 5350 and 5370, private routes, the studio chain, a kept unsaved answer, MG-4167). The six tests of this feature run in the core job only. A later run, 52946003374 at 9106d3ae71, has a red core job (163971979154): 3435 of 3436; the one red test is evidence.temporary_worktree_songs, a test of another subject. The six tests of this feature passed there (no. 2412 to 2417). Its full suite: parts 1/3 and 3/3 are red with 11 tests, all among the 13 known ones; part 2/3 was still running at 07:59 EST. So the core suite did not pass whole in the newest run; this feature's tests did.
- [x] T011 (Windows: gate 37, run 20261231T091106Z at 68740bde79, C:/GIT/MidiGenesis-tmp/evidence-backup-g37/test-product.log, sha256 78a706ac24: 6155 of 6155 Passed, cli.mg5271.* no. 5325 to 5328, core.mg5271_pair no. 5329, core.mg5271_killed_command no. 5330; Linux: linux-ci run 52946003357 at 9106d3ae71: cli.mg5271.* no. 5289 to 5292, core.mg5271_pair no. 5293, core.mg5271_killed_command no. 5294 Passed, one red test of another subject, test_offline_journey_window no. 2020; independent reader: met, C:/GIT/MidiGenesis-tmp/closeout/reads-low-1-fixed-1231.md, section MG-5271, sha256 7a7634b9c5, read at 8bac560fe5) Windows and Linux: the lead's gate (not possible on the Mac)

## Order

T001 and T002 before T003, all before T004. T005 to T007 after T004. T008 after T004. T001 and T002 can be written side by side.
The smallest useful part is US1 (T001, T004, T005).

## Phase 4: Convergence

- [x] T013 (the log of T001, gate 30: core.mg5271_killed_command no. 5311 Passed) Check what the real commands say after a stop, and that `mgl revision` and the dry run change no file, in tests/core_standalone/mg5271_killed_check.cpp per FR-004, FR-005 (partial). Done: 20 of 20 stopped between the two files; [green-macos.txt](green-macos.txt)

## Phase 5: After the outside reading of dbbe452e71 (docs/lab/macos.md, 2026-12-28 13:56 EST)

- [x] T014 (the same log: core.mg5271_killed_command no. 5311 Passed; it is red without a stop between the two files) F4: count only real stops, demand one between the two files, in tests/core_standalone/mg5271_killed_check.cpp. Done: 20 of 20 really stopped, all between the two files
- [x] T015 (the same log: core.mg5271_pair no. 5310 Passed; on Windows a held file stands for the one that can't be read, case held_after_stop) F1: a note or a file that can't be read stops the command, a damaged note is named, in src/core/plan_project_pair.cpp and src/cli/mgl_cli.cpp; cases noAccess and damagedNotes. Done
- [x] T016 (the same log: core.mg5271_pair no. 5310 Passed) F3: the project of the stopped save is kept under a name of its own, in src/core/plan_project_pair.cpp; case changedSince. Done
- [x] T017 (the same log: core.mg5271_killed_command no. 5311 Passed) F2: the lock is held from the reading to the saving, in src/cli/mgl_cli.cpp; case waitsWithReading in tests/core_standalone/mg5271_killed_check.cpp. Done; shown red in T023
- [x] T018 (the same log: core.mg5271_pair no. 5310 Passed) S2, S3, S5: the save's own names refused before the reading, news also when a save fails, "isn't finished"; cases capitals and stops. Done
- [x] T019 (a text; independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34c.md, sha256 81016a0246, read at cd0451833d; the owner's answer of 12-30 21:08, closeout/owner-answers-gate-17.txt) Texts: S1, S4, S6, Limits and the reader's sentences for the checklists, in spec.md, docs/mgl/README.md, contracts. Done
- [x] T020 (the same log, on Windows: core.mg5271_pair no. 5310 Passed) Windows: case heldFiles in tests/core_standalone/mg5271_pair_check.cpp (project, plan, between the two, after a stop, read-only). Written on the Mac, where it does nothing; the lead runs it on Windows

## Phase 6: After the second reading (docs/lab/macos.md, 2026-12-28 14:32 EST)

- [x] T021 (the same log, on Windows with held_note: core.mg5271_pair no. 5310 Passed) N1, N2, N5, N6: the note is deleted like a held file, one song is kept once and never written over another file, the words, in src/core/plan_project_pair.cpp; cases note_again, held_note (Windows), changedSince, damagedNotes. Done; held_note waits for Windows
- [x] T022 (the same log: core.mg5271_pair no. 5310 Passed) N4: the note's name in capitals; case capitals_note. Done
- [x] T023 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d, resting on reads-g34c.md:40-49 and reads-g31.md:55-56; red log beside this file, red-lock-dbbe452e71.txt; green in gate 32, C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: core.mg5271_killed_command no. 5314 Passed) F2 shown red: waitsWithReading takes only the lock that the old program has, too, and waits for the start of the fill, in tests/core_standalone/mg5271_killed_check.cpp; run on dbbe452e71. Done: red there, green now; [red-lock-dbbe452e71.txt](red-lock-dbbe452e71.txt)
- [x] T024 (a text; independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g31.md, sha256 236ff62cc7, read at 786db0593f; the owner's answer of 12-30 21:08, closeout/owner-answers-gate-17.txt) N3, N7, N8: docs/mgl/README.md, data-model.md, spec.md. Done
- [x] T025 (the same log, built and run on Windows: core.mg5271_pair no. 5310 Passed) For Windows compilers: `if constexpr` and the check of the holder in heldFiles. Done

## Phase 7: At the join with MG-4759 (2026-12-29)

- [x] T026 (the same log: core.mg5271_pair no. 5310 Passed) Reader's point M1: on a disk without an exclusive rename the kept project is created by `platform::writeFileIfNew`, never by a replacing write, in src/core/plan_project_pair.cpp; cases kept_simple_disk and kept_name_taken in tests/core_standalone/mg5271_pair_check.cpp
