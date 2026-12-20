# Tasks: Song workspace guards (MG-2181)

**Input**: spec.md, plan.md, data-model.md, contracts/guards.md
**Tests**: requested by the acceptance (five ledger CTest names).

## Phase 1: Foundational

- [X] T001 Add the optional origin session parameter (last, default none) to `WorkspaceService::checkpoint` in
  include/midigenesis/workspace/service.h and src/workspace/service.cpp; store it in `CheckpointRecord::session`
- [X] T002 Add `std::optional<SessionId> session` to `CheckpointOptions` (include/midigenesis/workspace/checkpoint_scheduler.h)
  and pass it in `CheckpointScheduler::write` (src/workspace/checkpoint_scheduler.cpp)

## Phase 2: User Story 1 - failed save changes nothing (P1)

- [X] T003 [US1] tests/workspace/guards/guards_check.cpp case `atomic`: edit with `failNextCommitForTest` (head, score hash,
  history length, events, save status failed and not saved); a draft branch edit with a failure leaves both branches
  unchanged. The approval with an injected failure (proposal pending, no decision) is MG-338's existing
  core.workspace_atomic_standalone, run in T012 (analysis note: not duplicated in the new check)

## Phase 3: User Story 2 - checkpoint origin (P1)

- [X] T004 [US2] New include/midigenesis/workspace/checkpoint_origin.h and src/workspace/checkpoint_origin.cpp:
  `CheckpointOriginKind`, `CheckpointOrigin`, `classifyCheckpointOrigin`, `checkpointOriginKindName` (contract sentences)
- [X] T005 [US2] guards_check case `origin`: verified, other_session, missing_session (store record removed or a checkpoint
  made by another workspace's session id is refused by the store and the missing case is built from a record), unknown;
  the scheduler records its session

## Phase 4: User Story 3 - exact restore and draft isolation (P1)

- [X] T006 [US3] guards_check case `restore`: versions 1..4, `restoreVersion` to version 2 equals its hash; two
  `saveCandidate` draft edits leave main unchanged; `commitPromotion` brings the draft content to main

## Phase 5: User Story 4 - cross-role clashes (P2)

- [X] T007 [US4] `CrossRoleClash` and `BatchReport::crossRoleClashes` in include/midigenesis/orchestration/parallel_roles.h;
  computed in src/orchestration/parallel_roles.cpp after the merged draft is stored (two or more merged jobs), using
  analysis::lineClashes on merged and base; not part of digest()
- [X] T008 [US4] guards_check case `clashes`: bass and lead jobs a minor ninth apart reported with bars; base clash not
  reported; non-clashing jobs report none; digest equal with and without clashes field use

## Phase 6: User Story 5 - flush before acknowledgement (P1)

- [X] T009 [US5] guards_check case `ack`: memory store commit failure gives an error result (no acknowledgement) and
  SaveTracker never saved; earlier acknowledged versions intact
- [X] T010 [US5] tests/workspace_qt/test_no_ack_before_flush.cpp: SQLite workspace, durable class with synchronous >= 2;
  after each acknowledged edit copy the database and -wal file on disk into a new folder and reopen it (head = that
  commit, integrity clean); a COMMIT refused by the statement hook gives no acknowledgement and reopening keeps every
  earlier acknowledged version

## Phase 7: Registration and polish

- [X] T011 Register `backlog.cap_0543.ac01..ac04` and `core.workspace_guard_ack_core` (guards_check cases) in
  tests/workspace/CMakeLists.txt and `backlog.cap_0543.ac05_no_ack_before_flush` in tests/workspace_saving.cmake (RUN_SERIAL)
- [X] T012 Build mg_core_tests and mg_qt_tests, run the new tests plus core.parallel_roles_standalone,
  core.parallel_role_context_stale, core.workspace_checkpoint* and core.workspace_atomic_standalone (offscreen, timeout)

## Dependencies

T001 -> T002 -> T004 -> T005; T007 -> T008; T003, T006, T009, T010 independent; T011 after the check files; T012 last.
