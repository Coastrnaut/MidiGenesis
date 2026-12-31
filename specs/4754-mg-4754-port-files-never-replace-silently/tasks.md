---
description: "Task list for MG-4754: port files never replace a file silently"
---

# Tasks: An export split by port never replaces a file without saying so

**Input**: `specs/4754-mg-4754-port-files-never-replace-silently/` (spec.md, plan.md, research.md, data-model.md, contracts/output-files.md)

**Tests**: required. Each story has a plant that puts today's behaviour back and must turn its test red. Plants are patches in
`C:/GIT/MidiGenesis-tmp/w-4754/` and are never committed.

**Beside a tick**: "gate 32" is run 20261230T231236Z at cd0451833d, C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log, sha256 a8c23d45e4: core.output_files no. 598, cli.export_ports_keep no. 4411 and test_planned_midi_export no. 2029 Passed. "g34d" is the independent reader's yes in C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, block 2 (kept as reads-g34d-block2.md, sha256 577f85c8a9), read at cd0451833d. Ticked by hand on 2026-12-30.

## Phase 1: Setup

- [x] T001 (gate 32; g34d) Add `include/midigenesis/core/output_files.h` and `src/core/output_files.cpp` (Qt-free) with the three functions of contracts/output-files.md

## Phase 2: Foundational (blocks every story)

- [x] T002 (gate 32; g34d) Implement `outputClash` and `existingFiles` in `src/core/output_files.cpp` with `isSameFile` (FR-001, FR-002)
- [x] T003 (gate 32; g34d) Implement `writeFilesTogether` in `src/core/output_files.cpp`: prepare all, replace in order, put back on failure, name what is new and what is as before (FR-005)
- [x] T004 (gate 32; g34d) Core check `tests/core/util/output_files_check.cpp`, registered as `core.output_files`: other letter case, relative path, short name, hard link, symbolic link where the system allows one, two unrelated files; a failure at the first, second and last file; a failed putting back; `.bak`; no working file left

## Phase 3: User Story 1 - the song is never replaced by its own port files (P1, MVP)

**Goal**: FR-001, FR-002, FR-003, FR-006. **Independent test**: `ctest -R cli.export_ports_keep`

- [x] T005 (gate 32; g34d) [US1] Real-binary test `tests/cli/export_ports_keep.cmake`: the input as `song-port1.mid`; the routing file as a port name; other spellings of the output (other spellings of the input: `tests/core/util/output_files_check.cpp`); exit 2, bytes unchanged, no other file; an unrelated older port file is replaced, named and exits 0
- [x] T006 (gate 32; g34d) [US1] In `src/cli/main.cpp` `cmdExportPlanned`, compare every planned name with the input and the routing file before the first write; name replaced port files on standard error

## Phase 4: User Story 2 - the studio asks once (P1)

**Goal**: FR-004. **Independent test**: `ctest -R planned_midi_export`

- [x] T007 (gate 32; g34d) [US2] Offscreen test in `tests/gui/test_planned_midi_export.cpp`: one question that names both existing files; "no" writes nothing; "yes" writes all; no question when none exists or for a single file
- [x] T008 (gate 32; g34d) [US2] In `src/gui/mainwindow.cpp` `exportPlannedMidiTo`, ask once about the existing names other than the chosen one, default "no"

## Phase 5: User Story 3 - a set is written whole or the person is told (P2)

**Goal**: FR-005. **Independent test**: `ctest -R "core.output_files|cli.export_ports_keep"`

- [x] T009 (gate 32; g34d) [US3] Extend `tests/cli/export_ports_keep.cmake`: the second port name is a folder; the first keeps its bytes, the routing file is absent, the message says that no file was changed
- [x] T010 (gate 32; g34d) [US3] Write the files of `src/cli/main.cpp` `cmdExportPlanned` and `src/gui/mainwindow.cpp` `exportPlannedMidiTo` through `writeFilesTogether`

- [x] T013 (gate 32; g34d) [US3] In `src/gui/mainwindow.cpp` `exportPlannedMidiTo`, show the message of the set writer after a failure, and "The files are written" when only the disk's confirmation failed (FR-007); check the status bar in `tests/gui/test_planned_midi_export.cpp`

## Phase 6: Polish

- [x] T011 (text: docs/cli/README.md:2927; g34d; the owner's answer of 12-30 21:08, closeout/owner-answers-gate-17.txt) [P] Update the existing-files paragraph and the `--ports` line in `docs/cli/README.md`
- [ ] T012 Run the plants `C:/GIT/MidiGenesis-tmp/w-4754/P4754-*.patch`: no name check (US1 red), no question (US2 red), one-by-one writing (US3 red); then the export, CLI and studio area tests

## Dependencies

T001 → T002, T003 → T004. T006 needs T002; T008 needs T002; T010 needs T003. US1 and US2 are independent of each other.

## Parallel example

T005 and T007 are in different files and can be written side by side.

## Implementation strategy

US1 alone removes the loss of the input (MVP). US2 and US3 follow.
