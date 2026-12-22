# Tasks: The restore procedure runs end to end (MG-3070)

**Input**: Design documents from `specs/3070-mg-3070-additions-mg-572-eng/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/rescue-procedure-check.md, quickstart.md

**Tests**: requested by the spec (`workspace.rescue_procedure`); the feature is test-only.

## Phase 1: Setup

- [X] T001 Register `mg3070_rescue_procedure` in the `mg_qt_tests` runner (linked to the workspace command-line library, mg_core, mg_workspace_qt, Qt6::Core) and the CTest test `workspace.rescue_procedure` with the guide `${PROJECT_SOURCE_DIR}/docs/architecture/README.md` as argument, PASS_REGULAR_EXPRESSION `mg3070_rescue_procedure: OK`, TIMEOUT 300, QT_QPA_PLATFORM=offscreen, in tests/workspace_cli.cmake (beside the other workspace CLI checks)

## Phase 2: Foundational

- [X] T002 Write the program skeleton in tests/workspace_qt/mg3070_rescue_procedure.cpp: argument parsing (guide path, optional `--plant NAME`; missing guide: exit 2), CHECK macros printing `CHECK failed`, an in-process `runCli` helper over `mg::wscli::run`, and a FolderHashes helper (relative path -> SHA-256 for every file under a folder) per data-model.md

## Phase 3: User Story 1 - A damaged song is rescued by following the written procedure (P1)

**Goal**: FR-001..FR-009, SC-001..SC-004. **Independent test**: `workspace.rescue_procedure`.

- [X] T003 [US1] Set-up in tests/workspace_qt/mg3070_rescue_procedure.cpp: r1/song.mgworkspace made through the workspace service with three edits (the creation version plus three), `library rebuild --index lib.json --root r1`, `backup DIR`; record BackupFacts (backup folder, main head id and content hash, version ids); overwrite the 4 KiB block at byte 8192 of workspace.sqlite with 0x5A; take the damaged folder's FolderHashes
- [X] T004 [US1] Check step: `health DIR --json` exits 5, `writesAllowed` false, at least one problem; hashes unchanged
- [X] T005 [US1] Rescue export step: `export DIR --out rescue.mgproj` outside the folder; exit 0 means the file loads as a project and its content hash equals one stored version's (compare with the backup's versions); any other exit means no file exists; print which outcome happened; hashes unchanged
- [X] T006 [US1] Restore step: `restore <backup> --into r2/restored.mgworkspace` exits 0; a copy of the backup with one database byte flipped restored into r2/altered.mgworkspace is refused and that folder does not exist; hashes unchanged
- [X] T007 [US1] Validate and history step: `validate NEW` exits 0 and prints `no problems found`; `history NEW --json` lists every backed-up version id and the newest content hash equals the backed-up head's; take the restored folder's FolderHashes
- [X] T008 [US1] Library step: `library resolve <id> --index lib.json --root r1 --root r2 --json` lists the restored folder as `path` or in `candidates`; `library forget <id> --index lib.json` exits 0 and `library list --index lib.json --json` no longer lists the id; both folders' hashes unchanged
- [X] T009 [US1] Guide step: read the guide, cut the "Restore procedure" section (up to the next heading) and require `midigenesis_ws health`, `midigenesis_ws export`, `midigenesis_ws validate`, `midigenesis_ws history`, `library resolve` and a restore entry (`Restore Backup as New Workspace` or `midigenesis_ws restore`); print the OK line
- [X] T010 [US1] Planted faults: `--plant write-damaged|partial-rescue|accept-altered|drop-version|resolve-without-copy|guide-drift` each change one step as the plan describes, so the run must fail; never used by CTest

## Phase 4: Polish & Cross-Cutting

- [X] T011 Build `mg_qt_tests` through the build token and run `^workspace\.rescue_procedure$` plus the regression regex of quickstart.md; all pass
- [X] T012 Run the program with each of the six plants and record that each exits nonzero with a `CHECK failed` line
- [X] T013 Check the honesty and core-step lists (`mg_repo_check test-honesty`, `governance.r6_test_honesty`, `governance.interface_index`) and add a reviewed honesty entry if the new driver program needs one in tests/r6/end_user_paths/honesty-reasons.json

## Dependencies

T001 -> T002 -> T003 -> T004 -> T005 -> T006 -> T007 -> T008 -> T009 -> T010 -> T011 -> T012 -> T013. The steps
follow the procedure's order, so nothing is [P].

## Implementation Strategy

One story. Write the steps in order, build once, run, then run the plants.
