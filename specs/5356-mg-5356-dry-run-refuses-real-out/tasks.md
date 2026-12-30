# Tasks: A dry run refuses an output folder that holds a real run (MG-5356)

**Input**: Design documents from `specs/5356-mg-5356-dry-run-refuses-real-out/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/dry-run-folder.md

**Tests**: asked for (FR-007); they come before the code.

**Organization**: by user story. A box is ticked only from a build or test log.

## Phase 1: Setup

No setup: no new file and no new test registration.

## Phase 2: Foundational

Nothing is shared by the two tools.

## Phase 3: User Story 1 - A registered experiment run survives a dry run (P1)

**Goal**: `mg_evidence run` refuses before it clears the folder. **Independent test**: a made-up folder, compared byte for byte.

- [ ] T001 [US1] Checks in tests/evidence/status_guard/test_status_guard.cpp, case `single`: each record of a registered run, one that can't be read, one of unknown kind (all refused, bytes and file list unchanged); the records of a dry run (not refused)
- [ ] T002 [US1] The check in tools/evidence/run.cpp, before the entry is looked up and the folder is cleared (`evidence.refused.out_holds_run`)
- [ ] T009 [US1] The same for `--evidence-dir`: checks in tests/evidence/status_guard/test_status_guard.cpp, then the code in tools/evidence/run.cpp (reads-5356 F2)

## Phase 4: User Story 2 - A paid or local model run survives every dry run (P1)

**Goal**: one folder check for every dry run of `real_validation`. **Independent test**: made-up folders, with and without practice answers.

- [ ] T003 [P] [US2] Tests in tests/qt/test_real_validation_authz.cpp: `anyDryRunLeavesTheRecordOfARunAlone` (all four commands, no share and practice, each record, also with a refused authorization) and `practiceDryRunKeepsToPracticeFolders` (practice folders and earlier plans go on; a real record among practice ones is refused); `practiceDryRunAddsNothingToAResult` uses practice results
- [ ] T004 [US2] `dryRunFolderGate` in tests/tools/real_validation.cpp: every dry run, the records of data-model.md, before every other check
- [ ] T005 [US2] `dry_run: true` in the `preflight.json` of a production dry run, in tests/tools/real_validation.cpp
- [ ] T010 [US2] `apiKeyVariableRefuses` in tests/qt/test_real_validation_cli.cpp: with an API-key variable, a dry run with `--backend cli` on the folder of a run adds no file; the check stands before the backend check (F1)
- [ ] T011 [US2] In tests/qt/test_real_validation_authz.cpp: a dry run with a key check beside it refuses any record; `cli-cells.jsonl` and `cli-usage.jsonl` are records; the code in tests/tools/real_validation.cpp (F3, F4)

## Phase 5: Polish

- [ ] T006 [P] Test in tests/cli/factory/test_factory_songs_sent_before.cpp: a factory dry run on a folder with a sent song changes no byte
- [ ] T007 The new sentence (W13) in the owner's word list
- [ ] T008 Build, and run the tests that quickstart.md names

## Dependencies & Execution Order

T001 before T002; T003 before T004 and T005. T009 after T002; T010 and T011 after T004. T007 waits for the owner, T008 for a build.

### Parallel Example

T001, T003 and T006 are in different files.

## Implementation Strategy

User Story 1 first: it is the only case where results are deleted.
