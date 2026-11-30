# Tasks: MG-202 Composition state

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/state-api.md, quickstart.md
**Tests**: required (test-first; failing build recorded before implementation).

## Phase 1: Setup

- [X] T001 Add `orchestration` to `MG_CORE_MODULES` in src/CMakeLists.txt (FR-012)
- [X] T002 [P] Write the original fixture tests/fixtures/orchestration/state_project.mgl (PPQ 96, 4/4, two 2-bar sections, a theme, a phrase, a harmony, a theme track and an engine track) (FR-001)

## Phase 2: Foundational

- [X] T003 Declare the contract API in include/midigenesis/orchestration/state.h: `ConstraintKind` (genre|mood|tempo|key|meter|duration|form|energy|narrative|motif|harmony|range|exclude|other), `IntentConstraint` (id identifier 1..64, value 1..500 bytes, owner "user" or lowercase role id 1..32, rationale 0..2000 bytes), `MotifEntry`, `TimelineSummary`, `LockSummary`, `Snapshot`, `SnapshotPtr`, `ChangeKind`, `ConstraintEdit`, `LockEdit`, `ChangeRequest`, `ChangePreview`, `PendingInfo`, `StateError`, `StageResult`, `Approval`, `CommitResult`, `RevisionRecord`, `StateLimits` (pending 64, retained 32 in 1..256, history 100000, constraints 256, rationale 2000), `CompositionState`, `snapshotToJson`, `requestOn` (FR-001..FR-011)

## Phase 3: User Story 1 - One shared snapshot (P1)

**Independent test**: 8 concurrent readers + 1 writer over 50 commits; readers on the same sequence hold identical canonical JSON; old snapshots unchanged after commits.

- [X] T004 [US1] Write failing tests `snapshotContents` (motif library names/identities equal `resolveMotifs`, timeline sections/total bars equal the score, constraints sorted, lock summary), `concurrentReadersSeeSameSnapshot` (std::thread x8 readers, 1 writer, 50 commits, 0 mismatches), `oldSnapshotUnchangedAfterCommit` in tests/unit/test_orch_state.cpp (FR-001, FR-002, SC-001)

## Phase 4: User Story 2 - No stale overwrite (P1)

- [X] T005 [US2] Write failing tests `staleApprovalRefused` (two pendings on one base, second refused `orch.state.stale`, status stale, state byte-identical), `staleStagingRefused` (wrong sequence or revision) in tests/unit/test_orch_state.cpp (FR-003, SC-002)

## Phase 5: User Story 3 - Approved, lock-respecting, transactional changes (P1)

- [X] T006 [US3] Write failing tests `nothingChangesWithoutApproval`, `approvalMustMatch` (empty approver, wrong revision, unknown id, double approval, rejected), `lockedMaterialRefused` (transaction on locked chord/track, plan revision dropping a locked track, lock invariant on locked note/section), `authorRules` (role lock update and role edit of a user constraint refused `orch.state.not_permitted`; role-owned constraint allowed), `constraintValidation`, `emptyChangeRefused`, `planRevisionCompilesOverBase`, `approvedEqualsPreview` in tests/unit/test_orch_state.cpp (FR-004..FR-008, FR-013, SC-003, SC-004)

## Phase 6: User Story 4 - History and revert (P2)

- [X] T007 [US4] Write failing tests `historyAppendOnly`, `revertRestoresExactly`, `revertEvictedRefused` (retention 2), `boundsRefused` (pending limit, rationale length) and `summaryJsonDeterministic` (no path separators) in tests/unit/test_orch_state.cpp (FR-009..FR-011)
- [X] T008 Write the Qt-free check tests/core_standalone/orchestration_check.cpp (stage/approve, stale refusal, lock refusal; prints `orchestration_check: OK`) and register `core.orchestration_standalone` in tests/CMakeLists.txt (FR-012)
- [X] T009 Record the failing build to .autonomy/evidence/MG-202/red-phase-build.log
- [X] T010 Implement src/orchestration/state.cpp: snapshot construction (motifs via `resolveMotifs`, timeline, lock summary), mutex-guarded publication, staging per kind (transaction via `applyTransaction` on a copy; plan revision via `compile` with base and seed; constraint edits with owner rules; user-only lock edits; revert from retained snapshots), independent lock invariant, empty-change refusal, approval/stale checks, history, retention, bounds, `snapshotToJson`

## Phase 7: Polish

- [X] T011 [P] Write docs/orchestration/composition-state.md (snapshot model, change path, approvals, locks, error codes)
- [X] T012 Run `python -I scripts/threat_check.py` (surface policy over src/orchestration) and the native gates (Debug, Release, core-only); save evidence under .autonomy/evidence/MG-202/ (SC-005)
- [X] T013 Commit `feat(mg-202): ...` without attribution trailers

## Dependencies

T001, T002 -> T003 -> tests T004..T008 -> T009 red build -> T010 -> T011..T013.

## Parallel opportunities

T002 alongside T001; T011 alongside T012 preparation.

## Implementation strategy

MVP = US1 + US2 (shared snapshots and stale protection); then approvals/locks (US3); then history and revert (US4).
