# Tasks: The audit check reports a cleared chain and a removed row

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/audit-chain-witness.md
**Tests**: asked for by the spec (SC-001 to SC-004). A box is ticked only from a named log.

## Phase 1: Setup

No setup: no new target, dependency or registration (`test_ws_cli_audit_chain` is registered in tests/workspace_cli.cmake).

## Phase 2: Foundational

- [ ] T001 Keep numbers that a second readable build record names in `AuditBuilds.repeated`, apart from `damaged`, in include/midigenesis/workspace/provider_audit.h and src/workspace/provider_audit.cpp (FR-002)
- [ ] T002 Give `verifyAuditChain` the build records as witnesses in src/workspace/provider_audit.cpp and pass them from `midigenesis_ws validate` in src/cli_ws/ws_cli.cpp; when they can't be read, check without them (FR-001, FR-002, FR-005, FR-006)

## Phase 3: User Story 1 - a cleared chain is reported (P1)

**Independent test**: three rows, row 2 edited, all chain values emptied: broken at row 1, `chain_missing`, exit 5.

- [ ] T003 [US1] Planted cases "all chain values emptied, row 2 edited" and "the first two chain values emptied" in `clearedChainAndRemovedRowsAreBroken`, tests/workspace_qt/test_ws_cli_audit_chain.cpp, with the file's bytes compared (SC-001, SC-003)

## Phase 4: User Story 2 - a removed row is reported (P1)

**Independent test**: row 3 removed: broken at row 3, `row_missing`; the same after a new exchange took number 3.

- [ ] T004 [US2] Planted cases last row, last row with its number given again, every row and first row removed in `clearedChainAndRemovedRowsAreBroken`, and the middle row in `deletedOrSwappedRowIsBroken`, tests/workspace_qt/test_ws_cli_audit_chain.cpp (SC-001)

## Phase 5: User Story 3 - honest songs stay without a problem (P1)

**Independent test**: an old song, a song after the deletion of its records and a copy without them: exit 0.

- [ ] T005 [US3] Status `unchecked` and its text line, one row and several, in src/cli_ws/ws_cli.cpp; old rows with neither value nor build record in `olderRowsStayValid`, tests/workspace_qt/test_ws_cli_audit_chain.cpp (FR-003)
- [ ] T006 [US3] Records deleted by the person, the next exchange, and a backup copy without the records in `recordsRemovedOnPurposeAreNoProblem`, tests/workspace_qt/test_ws_cli_audit_chain.cpp; the in-memory store in tests/core_standalone/mg4207_session_record_check.cpp (FR-004, SC-002)

## Phase 6: Polish

- [ ] T007 [P] State the results and the missing secret key in contracts/audit-chain-witness.md and in the `validate` row of docs/cli/README.md (FR-007)
- [ ] T008 Build and run `test_ws_cli_audit_chain`, `backlog.cap_0262.ac01_audit_chain_detects_edit`, `test_workspace_portable_transcripts`, the `mg4207` session record test and the song replay test from the shared build: all pass, no warning
- [ ] T009 Plants from C:/GIT/MidiGenesis-tmp/closeout-4536/plants/, each in its own build: planted-4643-cleared-chain-intact.patch turns `clearedChainAndRemovedRowsAreBroken` and `olderRowsStayValid` red; planted-4643-removed-row-unseen.patch turns `clearedChainAndRemovedRowsAreBroken` and `deletedOrSwappedRowIsBroken` red (SC-004)
- [ ] T011 [US2] Status `incomplete` and its text line in src/workspace/provider_audit.cpp and src/cli_ws/ws_cli.cpp; planted cases in `unreadableBuildRecordsAreNeverIntact`, tests/workspace_qt/test_ws_cli_audit_chain.cpp; the plant planted-4643-unreadable-reads-intact.patch turns it red (FR-008, SC-005)
- [ ] T010 Converge through the skill after the logs

## Dependencies

T001, T002 before T003 to T006; T007 any time; T008 after all code; T009 after T008; T010 last.

## Parallel example

T007 beside T003 to T006.

## Implementation strategy

The three stories ship together: US1 and US2 without US3 would accuse honest songs.
