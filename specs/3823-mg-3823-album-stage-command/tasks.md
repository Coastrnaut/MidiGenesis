# Tasks: Album stage command (MG-3823)

**Input**: [spec.md](spec.md), [plan.md](plan.md), [data-model.md](data-model.md), [contracts/album-stage-command.md](contracts/album-stage-command.md)

**Tests**: requested by the ledger (`backlog.mg_3823.ac01_album_stage_command`). A task is ticked only after it was built and run.

## Phase 1: Setup

- [X] T001 Register program `album_stage_command_check` and test `backlog.mg_3823.ac01_album_stage_command` in tests/cli/studio/reports/reports.cmake

## Phase 2: Foundational

- [X] T002 Move the "bible motif as notes" helper from src/cli/studio/studio_album_common.h to `motifNotes` in include/midigenesis/composer/album_metrics.h and src/composer/album_metrics.cpp
- [X] T003 Record version 2 in include/midigenesis/composer/album_stage.h and src/composer/album_stage.cpp: titles, `hooks` "0 to 4 fingerprints (64 hex digits), most stated first, then earliest", `key_outcome` "`holds`, `violated`, `undeclared` or `missing`", reading of both versions (FR-003 to FR-007)

## Phase 3: User Story 1 - Write the record of an album with the released program (P1)

**Goal**: one command writes the record. **Independent test**: write, read back, compare bytes.

- [X] T004 [US1] Test in tests/cli/studio/reports/album_stage_command_check.cpp: newest and named revision, same bytes twice, key results, hook a whole tone higher, no album, missing song, existing file, trial run, project unchanged
- [X] T005 [US1] Command `album stage` in src/cli/studio/studio_album_stage.cpp, registered in src/cli/studio/studio_core.h and src/cli/studio/studio_commands.cpp (FR-001, FR-002, FR-010)
- [X] T006 [US1] Version 2 cases (lacking field, key result that does not follow) and the next unknown version in tests/core_standalone/album_stage_check.cpp (FR-006, FR-007)

## Phase 4: User Story 2 - Know what every field means (P1)

**Goal**: the help explains every field. **Independent test**: compare a real record with the help in both directions.

- [X] T007 [US2] Field table `stageRecordFields` in src/composer/album_stage.cpp; long help of one command in src/cli/studio/studio_core.h and src/cli/studio/studio_core.cpp (FR-008)
- [X] T008 [US2] Test of both directions, with the planted missing line, in tests/cli/studio/reports/album_stage_command_check.cpp

## Phase 5: User Story 3 - The sealed holdout stays sealed (P1)

**Goal**: a holdout path is refused before anything is opened. **Independent test**: a made-up path with the folder's name.

- [X] T009 [US3] Holdout check before opening in src/cli/studio/studio_core.cpp, and of the output file in src/cli/studio/studio_album_stage.cpp (FR-009)
- [X] T010 [US3] Test with the spellings of FR-009 and a host that counts openings, in tests/cli/studio/reports/album_stage_command_check.cpp

## Phase 6: Polish

- [X] T011 Page section in docs/cli/README.md; parity map entry in tests/cli/studio/parity/parity-map.json; generated catalogue, reference, parity report and interface index in tests/resources/generated/reference/
- [X] T012 Both planted faults (a field missing from the help; a holdout path accepted) in a temporary build; failing lines in specs/3823-mg-3823-album-stage-command/evidence/planted.md
- [X] T013 Run the feature test, `album.stage_contract` and the album, studio, CLI and MCP suites

## Dependencies

T001 to T003 first. US1 before US2 and US3, because both use the command. T011 to T013 last. No [P]: the stories share the test file.

## Implementation Strategy

US1 is the smallest useful step.
