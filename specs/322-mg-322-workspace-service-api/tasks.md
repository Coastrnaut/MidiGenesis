# Tasks: MG-322 Workspace service API

**Input**: specs/322-mg-322-workspace-service-api/ (plan, spec, data-model, contracts/service-api.md)
**Tests**: required (constitution V), written first.

## Phase 1: Setup

- [X] T001 Confirm MG-318..MG-321 headers (ids.h, utc_time.h, schema.h, envelope.h, blob_store.h) are on the branch and mg_core globs src/workspace/*.cpp (src/CMakeLists.txt)

## Phase 2: Foundational (tests first)

- [X] T002 Write tests/core_standalone/workspace_service_check.cpp covering every user story below (create/open, snapshot, commit, stale refusal, locks, permissions, stage, no-op, branches, history, restore, checkpoints, read-only, rollback on failure, corrupt blob, command contract through cli/gui/mcp bindings, payload caller ignored, malformed commands)
- [X] T003 Write scripts/workspace_access_check.py and negative fixture tests/fixtures/workspace/access_negative/src/gui/direct_db.cpp.txt (patterns QSqlDatabase, QSqlQuery, QSQLITE, sqlite3_, workspace.sqlite; allowed: src/qt/library.cpp, src/workspace_qt/)
- [X] T004 Register CTest core.workspace_service_standalone, governance.workspace_access, governance.workspace_access_negative (WILL_FAIL) in tests/CMakeLists.txt; record red phase .autonomy/evidence/MG-322/red-phase-build.log
- [X] T005 Declare storage port and records in include/midigenesis/workspace/store.h (WorkspaceRecord, BranchRecord "name unique 1..128 bytes", RevisionRecord "parents ordinal 0..7", CheckpointRecord "reason timer/stage/close/manual", EventRecord "payload <= 16 KiB", StoreReader, StoreTransaction, WorkspaceStore, MemoryWorkspaceStore)
- [X] T006 Implement MemoryWorkspaceStore in src/workspace/store.cpp (copy-on-write state, timed single-writer mutex -> ws.store.busy, read-only -> ws.store.read_only, rollback on drop, failNextCommitForTest hook, verified blob view)

## Phase 3: User Story 1 - one song, one authority (P1)

- [X] T007 [US1] Declare service types in include/midigenesis/workspace/service.h (Actor "author <= 32 bytes", BranchKind, ChangeKind, CheckpointReason, ChangeRequest "reason/scope <= 2000 bytes", StagedChange, CommitResult, Snapshot, RevisionSummary, CheckpointInfo, WorkspaceService)
- [X] T008 [US1] Implement create/open/info/snapshot/branches and the commit path in src/workspace/service.cpp (stale check inside the write transaction, blobs + revision + parents + head + event atomically)
- [X] T009 [US1] Implement the shared command contract in include/midigenesis/workspace/commands.h and src/workspace/commands.cpp (schema mg.workspace.command/1, Host bindings, ten commands, ws.command.* errors)

## Phase 4: User Story 2 - no stale overwrite, no locked edits (P1)

- [X] T010 [US2] Implement lock checks (orch::lockViolations with exempt unlocked items; lock-summary change only user + lock_change/undo/redo/restore) and the permission matrix (agents: no main, no locks, agent_patch only; approval user-only) in src/workspace/service.cpp

## Phase 5: User Story 3 - preview before commit (P2)

- [X] T011 [US3] Implement stage() sharing the commit validation on a read snapshot, with no-op detection (ws.service.noop except restore/undo/redo/merge)

## Phase 6: User Story 4 - branches, history, restore (P2)

- [X] T012 [US4] Implement createBranch (unique name, from revision id or branch), history (first parents, newest first, limit 1..1000), restore (append target content), merge parents (exist, distinct, <= 7 extra)

## Phase 7: User Story 5 - checkpoints (P3)

- [X] T013 [US5] Implement checkpoint (draft as blob kind draft, branch head, reason) and latestCheckpoint returning draft bytes

## Phase 8: Polish

- [X] T014 Build Release -j 16, targeted ctest, core-only build and ctest; logs to .autonomy/evidence/MG-322/
- [X] T015 Commit MG-322 scoped (no ledger edits)

## Dependencies

T001 -> T002..T004 (red) -> T005 -> T006 -> T007 -> T008 -> T009; T010..T013 depend on T008; T014 after all; T015 last.
Parallel: T002 and T003 touch different files ([P]-eligible). Stories share service.cpp, so story phases are sequential.

## Implementation strategy

MVP = US1 + US2 (authority and compare-and-commit); US3..US5 extend the same service file.

## Phase 9: Convergence

- [X] T016 Assert committed event payload keys are exactly actor, branch, kind, revision, sequence in tests/core_standalone/workspace_service_check.cpp per FR-018 (partial)
- [X] T017 List ws.service.kind in specs/322-mg-322-workspace-service-api/contracts/service-api.md per plan: contract (partial)
- [X] T018 Test open() refusing a workspace record with a newer schema version (ws.schema.newer) in tests/core_standalone/workspace_service_check.cpp per Edge Cases (partial)

## Follow-up: engine version per revision (research paper/code mismatch item 8, claim C19-R1)

Defect fix after the gated revision; spec.md and plan.md are left unchanged (stale-evidence rule).

- [X] T019 Record the engine version (`kEngineVersion`, "midigenesis <version>", the identity the bundle reproducibility manifest names as engineVersion) on every revision the service writes (root and commits): `RevisionRecord::engineVersion`, nullopt = unknown; the memory store refuses values outside 1..64 bytes
- [X] T020 Migration 0009_revision_engine_version (schema 9): one nullable bounded column `revisions.engine_version`; revisions written before it keep their rows and read back as unknown; pinned SHA-256 in src/workspace/schema.cpp
- [X] T021 Portable history (MG-390 `mg.history/1`) carries `engine` per version when known and leaves it out when unknown, so descriptions made before the field existed keep their digest; the portable archive round-trips it through the copied database (tests/workspace_qt/test_workspace_archive_import.cpp)
- [X] T022 The workspace command contract's revision JSON carries `engineVersion` (string, or null when unknown)
- [X] T023 Evidence: .autonomy/evidence/MG-322/fix-item8-red.log and fix-item8-green.log
