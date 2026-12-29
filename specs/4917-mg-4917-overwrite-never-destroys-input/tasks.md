---
description: "Task list for MG-4917: --overwrite never destroys what is being read"
---

# Tasks: --overwrite never destroys what is being read

**Input**: `specs/4917-mg-4917-overwrite-never-destroys-input/` (spec.md, plan.md, research.md, data-model.md, contracts/refusal.md)

**Tests**: required. Plants are patches in `C:/GIT/MidiGenesis-tmp/w-4754/` and are never committed.

## Phase 1: Setup

- [ ] T001 Start from the branch of MG-4876 (it holds `outputClash` and `writeFilesTogether` in `include/midigenesis/core/output_files.h`)

## Phase 2: Foundational

- [ ] T002 Add `Invocation::keepInputs` and `alsoReads` to `src/cli/studio/studio_core.h` and `src/cli/studio/studio_core.cpp` and ask it in the shared writer: every row of the first table of data-model.md (FR-001, FR-002, FR-005, FR-009)

## Phase 3: User Story 1 - the file a studio command reads survives (P1, MVP)

**Goal**: FR-001..FR-005, FR-010. **Independent test**: `cli.output_never_input`, `studio_core_check core_host`, `chart_calibrate`

- [ ] T003 [P] [US1] Add section 5 to `tests/cli/output_never_input.cmake`: the song, an option, a file of a list, the second output, a hard link, a script line, an unrelated older file
- [ ] T004 [P] [US1] Add the rule itself, with `--append` and `NAME=FILE,FILE`, to `tests/cli/studio/core/studio_core_check.cpp`
- [ ] T005 [P] [US1] Add a chart of the list under the name of an output to `tests/cli/chart_calibrate.cmake`
- [ ] T006 [US1] Pass the script and transcript on in `src/cli/studio/studio_script.cpp` (FR-004)
- [ ] T007 [US1] Add the files of the lists and ask before the long step in `src/cli/studio/studio_metrics_batch.cpp` and `src/cli/studio/studio_chart.cpp` (FR-003)
- [ ] T008 [US1] Ask before the first output, or before saving and sending, in `src/cli/studio/studio_lab.cpp`, `studio_song.cpp`, `studio_corpus.cpp`, `studio_validity_sets.cpp`, `studio_critique_s5a.cpp`, `studio_album_export.cpp` (FR-003)

## Phase 4: User Story 2 - notes in the listening results survive (P1)

**Goal**: FR-006. **Independent test**: `tests/cli/studio/listen/listen_cli.cmake`

- [ ] T009 [US2] Add the repeated run, edited results, `--overwrite` and the sheet under the name of the results to `tests/cli/studio/listen/listen_cli.cmake`
- [ ] T010 [US2] Compare, refuse and write both files together in `src/cli/studio/studio_listen_sheet.cpp`; add `overwrite` to `src/cli/studio/studio_listen.cpp`

## Phase 5: User Story 3 - my files in a job folder or a variant folder survive (P2)

**Goal**: FR-007, FR-008. **Independent test**: `cli.audibility`, `cli.range`

- [ ] T011 [P] [US3] Add the same plan again and other content under each of four names to `tests/cli/audibility.cmake`
- [ ] T012 [P] [US3] Add an edited variant and a source under the name of its variant to `tests/cli/range_cli.cmake`
- [ ] T013 [US3] Check every job file before the first write in `src/cli/studio/studio_audibility.cpp`
- [ ] T014 [US3] Check every variant before the first write in `src/cli/studio/studio_range.cpp`

## Phase 6: Polish

- [ ] T015 [P] Say it in `docs/cli/README.md` and close the four rows in `specs/4755-mg-4755-output-never-replaces-input/contracts/command-table.md` (SC-002)
- [ ] T016 Run the plants: `P4917-1` (no check) and `P4917-5` (lists ignored) turn `output_never_input` red, `P4917-2` the range script, `P4917-3` and `P4917-7` (the earlier plan is not kept) the audibility script, `P4917-8` (only two files of a list) `core_host`, `P4917-9` (a new permit counts as an edit) the audibility script, `P4917-4` the listening script, `P4917-6` (`coverage` an output of every command) the range script and `core_host`; then the existing tests of these commands (SC-001, SC-003, SC-004)
- [ ] T017 Generate `tests/resources/generated/reference/cli/command-catalog.md` again, in a separate last commit

## Dependencies

T001 → T002 → all others. T010, T013 and T014 change different files. T017 is last.

## Parallel example

T003, T004, T005, T011 and T012 change different files.

## Implementation strategy

US1 is the MVP: the shared writer protects the inputs of every studio command. US2 and US3 add the three commands that write without it.
