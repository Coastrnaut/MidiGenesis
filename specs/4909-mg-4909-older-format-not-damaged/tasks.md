---
description: "Task list for MG-4909: a healthy song of an older format is not called damaged"
---

# Tasks: A healthy song of an older format is not called damaged

**Input**: `specs/4909-mg-4909-older-format-not-damaged/` (spec.md, plan.md, research.md, data-model.md, contracts/older-format.md, quickstart.md)

**Tests**: required, one CTest entry per acceptance point group. Plants are patch files outside the repository (quickstart.md); each
is applied, built, seen red and reverted, never committed.

**Rule**: the code was written before this list. A task is ticked only from a build or test log, which its line then names.

**Beside a tick**: "gate 32" is run 20261230T231236Z at cd0451833d, C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log, sha256 a8c23d45e4: backlog.mg_4909.ac01 to ac09 no. 4280 to 4288 and ac10 no. 2899 Passed. "g34d" is the independent reader's yes in C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, block 2 (kept as reads-g34d-block2.md, sha256 577f85c8a9), read at cd0451833d. Ticked by hand on 2026-12-30.

## Phase 1: Setup

- [x] T001 (gate 32; g34d) Register `test_mg4909_older_format` with the entries `backlog.mg_4909.ac01` to `ac09` in `tests/cli/CMakeLists.txt`, and `ac10` in `tests/qt/CMakeLists.txt`

## Phase 2: Foundational

- [x] T002 (gate 32; g34d) Add the older-format check in `include/midigenesis/workspace_qt/sqlite_store.h` and `src/workspace_qt/sqlite_store.cpp`: pages, links, stored objects, exactly one song record, recorded steps equal to the program's own up to the file's format (FR-004)
- [x] T003 (gate 32; g34d) [P] Add the text, the checked-what sentence and the `olderFormat` JSON object in `include/midigenesis/workspace/migration_safety.h` and `src/workspace/migration_safety.cpp` (FR-002)

## Phase 3: User Story 1 - A person checks an older song and keeps it (P1, MVP)

**Goal**: exit 0 and the older-format answer. **Independent test**: `ctest -R "mg_4909.ac0[12]"`

- [ ] T004 [US1] Test `olderFormatIsNotDamaged` in `tests/cli/ws_provider/test_mg4909_older_format.cpp`: every older format, both commands, text and `--json`; exit 0, the wording, the sentence that names what was not checked, unchanged folder. Plants p1 and p2 turn it red
- [x] T005 (gate 32; g34d) [US1] Test `upgradedWhenOpened` in `tests/cli/ws_provider/test_mg4909_older_format.cpp`: the next writing command upgrades after one safety copy, `validate` then finds no problem
- [x] T006 (gate 32; g34d) [P] [US1] Cover the older format in the report check `tests/core_standalone/workspace_health_check.cpp`
- [x] T007 (gate 32; g34d) [US1] Add `olderSchema`, the issue `ws.health.older_format` and the JSON object (only when nothing is damaged) in `include/midigenesis/workspace/health.h` and `src/workspace/health.cpp` (FR-001, FR-002)
- [x] T008 (gate 32; g34d) [US1] Answer the older format in cmdHealth and cmdValidate through a second, read-only integrity-check open in `src/cli_ws/ws_cli.cpp` (FR-001, FR-003)

## Phase 4: User Story 2 - Real damage is still named (P1)

**Goal**: exit 5 for every planted damage. **Independent test**: `ctest -R "mg_4909.ac03"`

- [ ] T009 [US2] Test `damagedStillExitsFive` in `tests/cli/ws_provider/test_mg4909_older_format.cpp`: lost object bytes in this and an older format, altered upgrade steps, a cut-off file. Plant p3 turns it red
- [x] T010 (gate 32; g34d) [US2] Name each finding of an older file as damage in both commands in `src/cli_ws/ws_cli.cpp` (FR-004)

## Phase 5: User Story 3 - A newer song is refused, not called damaged (P2)

**Goal**: `ws.schema.newer`, exit 7. **Independent test**: `ctest -R "mg_4909.ac04"`

- [ ] T011 [US3] Test `newerFormatIsRefused` in `tests/cli/ws_provider/test_mg4909_older_format.cpp`. Plant p4 turns it red
- [x] T012 (gate 32; g34d) [US3] Refuse a newer format in cmdHealth in `src/cli_ws/ws_cli.cpp` (FR-005)

## Phase 6: Polish

- [x] T013 (text: docs/cli/README.md:5195 and docs/architecture/README.md:911; g34d; the owner's answer of 12-30 21:08, closeout/owner-answers-gate-17.txt) [P] Describe the third answer and its exit code in `docs/cli/README.md` and `docs/architecture/README.md` (FR-006)
- [x] T014 (gate 32; g34d) Build `mg_qt_tests`, `mg_core_tests`, `mg_studio_tests`, `midigenesis_ws` and run `mg_4909|mg4049|workspace_health|workspace_migration|test_ws_cli|mg_4050|mg_4114` green (quickstart.md)
- [ ] T015 Run the eleven plants of `quickstart.md` and record the red test of each (SC-004)
- [ ] T016 [US1] Return the answer of the unchangeable retry when it is an older or newer format in `src/workspace_qt/sqlite_store.cpp`; test `protectedFolder` in `tests/cli/ws_provider/test_mg4909_older_format.cpp` with `tests/support/protected_folder.h`. Plant p5 turns it red (FR-001, FR-005)
- [ ] T017 [US1] Check in one read transaction and repeat once in `src/workspace_qt/sqlite_store.cpp` and `src/cli_ws/ws_cli.cpp`; tests `upgradedMeanwhile` and `couldNotBeChecked`. Plants p6, p7 and p9 turn them red (FR-007)
- [ ] T018 [US2] Run the record checks whose columns exist, and name only a restore for a damaged older song, in `src/workspace_qt/sqlite_store.cpp`, `src/workspace/health.cpp` and `src/cli_ws/ws_cli.cpp`; test `recordsAreChecked`. Plant p8 turns it red (FR-004, FR-008)
- [x] T019 (gate 32; g34d) [US1] Test `openElsewhere` in `tests/cli/ws_provider/test_mg4909_older_format.cpp`: exit 7 with `olderFormat` (FR-001)
- [ ] T021 [US2] Keep the findings when damage stops a check in `src/workspace_qt/sqlite_store.cpp`; a destroyed page in `damagedStillExitsFive`. Plant p10 turns it red (FR-004, FR-008)
- [ ] T022 [US1] Refuse a busy or unreadable song in the studio without calling it damaged in `src/gui/document.cpp`; test `oldAndBusyNotDamaged` in `tests/gui/test_mg4049_damaged_song_guard.cpp`. Plant p11 turns it red (FR-007)
- [x] T020 (gate 32; g34d) Renew the generated lists for the new tests and the changed guides in a separate last commit

## Dependencies

T002 and T003 before every story. US1 before US2 (same commands); US3 is independent. T016 to T019, T021 and T022 before T014, T014 before T015, T020 last.
Parallel: T003 with T002; T006 with T004; T013 at any time.

## Implementation strategy

US1 with US2 is the smallest useful step: "no damage found" may not ship without the damage check.
