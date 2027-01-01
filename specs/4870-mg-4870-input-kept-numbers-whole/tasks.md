---
description: "Task list for MG-4870: the input is kept, and a number is read whole"
---

# Tasks: The input is kept, and a number is read whole

**Input**: `specs/4870-mg-4870-input-kept-numbers-whole/` (spec.md, plan.md, research.md, data-model.md, contracts/numbers-and-names.md)

**Tests**: required. Plants are patches in `C:/GIT/MidiGenesis-tmp/w-4868/plants/` and are never committed.

## Phase 1: Setup

- [ ] T001 Merge the branch of MG-4755 with `outputClash` (`include/midigenesis/core/output_files.h`) into this branch

## Phase 2: Foundational

- [ ] T002 Add `SameFile`, `compareFiles`, `mayBeSameFile` and `compareFolders` to `include/midigenesis/core/paths.h`; `isSameFile` keeps its answers
- [ ] T003 [P] Add `include/midigenesis/core/option_number.h` and `src/core/option_number.cpp` (`parseNumber`, `readNumber`, `readWhole`) and let `src/cli/param_parse.cpp` use it
- [ ] T004 [P] Check the reader in `tests/core/util/option_number_check.cpp`, registered as `core.option_number` in `tests/core/CMakeLists.txt` (FR-005, FR-007)

## Phase 3: User Story 1 - a plan survives every spelling of its name (P1, MVP)

**Goal**: FR-001..FR-003. **Independent test**: `ctest -R "^(core.output_files|cli.output_never_input)$"`

- [ ] T005 [US1] Test "cannot tell" with a planted identity question, and names that are equal although it fails, in `tests/core/util/output_files_check.cpp`
- [ ] T006 [US1] Test `mgl registers` and `mgl compile` with a network path, and two new names of one file (on Windows the test fails without a network path; elsewhere it prints "skipped") in `tests/cli/output_never_input.cmake`
- [ ] T007 [US1] Refuse on "not known" in `outputClash` (`src/core/output_files.cpp`) with its own sentence and in the other refusing places: `src/cli/mgl_cli.cpp`, `src/cli/main.cpp`, `insideFolder` in `src/core/output_files.cpp`, `src/cli/lanes_cli.cpp`, `src/export/ab_loudness.cpp`, `src/arrange/template_alternative.cpp`

- [ ] T016 [US1] Ask `keepInputs` (`src/cli/studio/studio_core.cpp`, from MG-4917) in every studio writer, compare the two outputs of `studio metrics batch` (`src/cli/studio/studio_metrics_batch.cpp`) and the layout of `lanes copy` (`src/cli/lanes_cli.cpp`); test `studio plan set`, `metrics batch` and `lanes copy` with `--overwrite` or `--replace` in `tests/cli/output_never_input.cmake`
- [ ] T017 [US1] Say "cannot tell" with a way out at every refusing place: `fileClash` and `placeText` in `include/midigenesis/core/output_files.h`, checked in `tests/core/util/output_files_check.cpp`

## Phase 4: User Story 2 - a song folder keeps its own files (P1)

**Goal**: FR-004. **Independent test**: `ctest -R "^cli.song_folder_spellings$"`

- [ ] T008 [US2] Write `tests/cli/song_folder_spellings.cmake` and register it in `tests/cli/CMakeLists.txt`: export over `workspace.lock`, a new file, an archive and a returning MIDI file by a network path and by a linked folder; a folder beside the song works
- [ ] T020 [US2] Test that a place that cannot be examined counts as inside (`isInsideDir`) in `tests/core/util/output_files_check.cpp`, and `studio snapshot`, `studio export` and `studio album export` by a linked folder and a network path in `tests/cli/song_folder_spellings.cmake`
- [ ] T021 [US1] Refuse two outputs of one studio command that are one file, also a new one, in `Invocation::keepInputs` (`src/cli/studio/studio_core.cpp`), with `studio lab plant` and `studio metrics batch` in `tests/cli/output_never_input.cmake`
- [ ] T022 [US1] Compare the file after `mock:` and `replay:` in `Invocation::keepInputs` (`src/cli/studio/studio_core.cpp`), with tests in `tests/cli/studio/core/studio_core_check.cpp` and `tests/cli/studio/provider/exit_table_check.cpp`
- [ ] T023 [US2] Accept a line end after a number and `2.0` for a whole number in `src/core/option_number.cpp` (ruling 335), with tests in `tests/core/util/option_number_check.cpp` and `tests/cli/option_numbers.cmake`
- [ ] T009 [US2] Ask `compareFolders` in `isInsideDir` (`include/midigenesis/core/paths.h`) and in `insideDir` of `src/cli_ws/ws_cli.cpp`

## Phase 5: User Story 3 - a number is what the person typed, or it is refused (P1)

**Goal**: FR-005..FR-009. **Independent test**: `ctest -R "^cli.option_numbers"`

- [ ] T010 [US3] Write `tests/cli/option_numbers.cmake` with every option of the spec's table and the texts `1,5`, `-1`, `1 2`, `1x`, and `1e3` for whole numbers; usage code (5 for a studio list of ids), option and text in the message, folder unchanged; two good values used exactly; registered as `cli.option_numbers_ws`, `cli.option_numbers_mg` in `tests/cli/CMakeLists.txt`
- [ ] T011 [US3] Read the numbers of `src/cli_ws/ws_cli.cpp` with the shared reader; in `compose` before the brief is read
- [ ] T012 [P] [US3] The same in `src/cli/listen_cli.cpp`, `src/cli/judge_cli.cpp`, `src/cli/lifecycle_cli.cpp`, `src/cli/revision_cli.cpp`, `src/cli/factory_post_cli.cpp` and `src/cli/main.cpp` (campaign, pipeline)
- [ ] T013 [P] [US3] Refuse a list with a bad id in `src/cli/studio/studio_edit.cpp`

- [ ] T018 [US3] Read `--min-free-mb` before a song is opened for writing (`src/cli_ws/ws_cli.cpp`), and test with `compose`, `reimport`, `reference` and `album add-track` that no lock file appears, in `tests/cli/option_numbers.cmake`
- [ ] T019 [US3] Keep the clear texts of ruling 316 in `src/core/option_number.cpp`, with tests in `tests/core/util/option_number_check.cpp` and `tests/cli/option_numbers.cmake`

## Phase 6: Polish

- [ ] T014 [P] Say both rules in `docs/cli/README.md`
- [ ] T015 Run the plants in `C:/GIT/MidiGenesis-tmp/w-4868/plants/`, each turns its test red, then the existing tests of the changed commands (SC-004):
  P4870-1-not-known-is-no and P4870-11-two-new-names → `core.output_files`; P4870-2-registers-by-text, P4870-8-studio-overwrites-input and
  P4870-10-layout-over-itself and P4870-15-two-outputs-one-name → `cli.output_never_input`; P4870-16-provider-file-unseen → `core.studio_provider_exit_table_runs`; P4870-17-line-end-refused → `core.option_number`; P4870-3-song-folder-by-text and P4870-14-studio-folder-by-text → `cli.song_folder_spellings`; P4870-13-studio-place-unknown → `core.output_files`; P4870-4-first-digits and
  P4870-12-clear-numbers-refused → `core.option_number`; P4870-5-ws-tempo-by-stod, P4870-7-id-list-drops and P4870-9-min-free-after-open →
  `cli.option_numbers_ws`; P4870-6-judge-seed-by-stoull → `cli.option_numbers_mg`

## Dependencies

T001 → T002 → T007, T009. T003 → T011, T012, T013. The stories don't depend on each other.

## Parallel example

T004, T012 and T013 can be written beside each other after T003.

## Implementation strategy

US1 is the MVP. US2 and US3 follow in the same part.
