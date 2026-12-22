# Tasks: MG-2462 Extends MG-356 Persistence end-to-end

**Input**: `specs/2462-mg-2462-extends-mg-356-persistence-end-to-end/` (plan, spec, research, data-model, contracts/review-list.md, quickstart)

**Tests**: requested (FR-007). **CTest regex (feature)**: `^backlog\.r8_189\.ac0[1-3]$`
**Regression regex**: `^core\.workspace_(recovery|journal_lifecycle)_standalone$|test_workspace_persistence_e2e|request_journal`
**Planted faults** (inside each test, must be rejected):
- ac01 `unfolded`: the MG-356-as-passed list (one entry per pending proposal) has two entries for one retry chain.
- ac02 `one-ending`: the killed run compared with itself is reported inadequate; a pending proposal removed from one
  run is reported as a mismatch.
- ac03 `changed-note`: one pitch changed in a copy of the stored head version content, head id unchanged, is detected.

## Phase 1: Setup

- [ ] T001 Register in tests/workspace_saving.cmake: `retry_fold_check` (mg_core_tests, mg_core) with `backlog.r8_189.ac01` (PASS_REGULAR_EXPRESSION `retry_fold_check: OK`, TIMEOUT 300); inside the `mg_add_qtest AND TARGET mg_workspace_qt` block `mg_add_qtest(mg_qt_tests test_workspace_persistence_equivalence workspace_qt/test_workspace_persistence_equivalence.cpp)` linked like the MG-356 test, plus `add_test(NAME backlog.r8_189.ac02 COMMAND mg_qt_tests test_workspace_persistence_equivalence graceful_vs_killed)` and `backlog.r8_189.ac03 ... independent_notes` with the offscreen ENVIRONMENT of tests/qt/CMakeLists.txt, RUN_SERIAL TRUE, TIMEOUT 600; add the honesty-reasons entry (tests/r6/end_user_paths/honesty-reasons.json) for the new driver programs and the core-step-dropped rows if the core filter drops them

## Phase 2: Foundational

- [ ] T002 Add `ReviewEntry { ProposalRecord proposal; std::optional<AttemptId> key; std::size_t folded; std::vector<ProposalId> foldedProposals; }`, `ReviewList { std::vector<ReviewEntry> entries; std::size_t foldedTotal; }`, `inline constexpr std::size_t kMaxRetryChainLinks = 64;` and `Result<ReviewList> reviewList(std::size_t limit);` to include/midigenesis/workspace/request_journal.h with a header comment citing MG-2462 and contracts/review-list.md

## Phase 3: User Story 1 - one candidate per retried request (P1)

**Goal**: FR-001..FR-004. **Independent test**: `backlog.r8_189.ac01`.

- [ ] T003 [US1] Implement `RequestJournal::reviewList` in src/workspace/request_journal.cpp: read pending proposals oldest first (`proposals(ProposalStatus::Pending, limit)`), for each read its candidate and `candidate->attempt`; key = follow `journalEntry(attempt)->retryOf` to the first attempt, "at most 64 links; a longer or broken chain makes the result its own key"; no attempt or no journal entry = own key; first proposal per key listed, later ones counted in `folded`/`foldedProposals`
- [ ] T004 [US1] Change `RequestJournal::availableProposals` in src/workspace/request_journal.cpp to return the listed proposals of `reviewList(limit)`; signature unchanged; folded proposals stay pending and `proposal(id)` still loads them
- [ ] T005 [US1] Write tests/core_standalone/retry_fold_check.cpp: attempt A dispatched, uncertain, retried as B (`resolve(..., Retry)`), receipts for A and B with different results -> one entry, folded 1; a chain A->B->C -> one entry, folded 2; two unrelated requests of one task -> two entries; a proposal whose candidate has no attempt -> its own entry; after folding both candidates and both proposals still load by id (`proposal(id)`); then the planted `unfolded` list (raw pending proposals) must fail the same assertion; print `retry_fold_check: OK`

## Phase 4: User Story 2 - graceful close equals process death (P1)

**Goal**: FR-005, FR-007, FR-008. **Independent test**: `backlog.r8_189.ac02`.

- [ ] T006 [US2] Extend tests/tools/workspace_e2e_child.cpp: optional third argument `graceful`; after the stage, call `ws::gracefulShutdown` (include/midigenesis/workspace/shutdown.h) with the child's CheckpointScheduler, print `READY <stage> <fingerprint> <notes>` and exit 0; without it keep today's behaviour (print and block until killed); also print the acknowledged note list in both modes
- [ ] T007 [P] [US2] Add `pendingQueues(WorkspaceService&)` to tests/support/persistence_fingerprint.h: sorted ids of pending proposals, pending request decisions (`RequestJournal::pendingDecisions`) and queued tasks
- [ ] T008 [US2] Write slot `graceful_vs_killed` in tests/workspace_qt/test_workspace_persistence_equivalence.cpp: for each of the 8 MG-356 stages run the child twice on two files (graceful; killed with the QProcess kill used in tests/workspace_qt/test_workspace_persistence_e2e.cpp), reopen both, call `recoverSession` on the killed one, compare main head revision and token, note sequence and pending queues (not session wording or events); assert the stand-in request log is unchanged by reopening; planted: comparing the killed run with itself is reported "inadequate: one ending only", and a pending proposal rejected in one copy is reported as a mismatch

## Phase 5: User Story 3 - notes read back independently (P1)

**Goal**: FR-006, FR-007. **Independent test**: `backlog.r8_189.ac03`.

- [ ] T009 [P] [US3] Write tests/support/independent_notes.h: open the SQLite file with QSqlDatabase, read the main branch head's envelope blob bytes directly, walk the JSON to rows (track id, start, pitch, duration, velocity) sorted by (track, start, pitch); never call WorkspaceService or decodeEnvelope
- [ ] T010 [US3] Write slot `independent_notes` in tests/workspace_qt/test_workspace_persistence_equivalence.cpp: for each stage compare the child's acknowledged note list with the independently read rows after reopen; planted `changed-note`: copy the file, change one pitch in the stored head content with the head id kept, the comparison must fail

## Phase 6: Polish

- [ ] T011 Run the feature and regression regexes through the test token (quickstart.md), plus `^governance\.(interface_index|r6_test_honesty)$`; MG-356 `test_workspace_persistence_e2e` passes unchanged

## Dependencies

- T001 -> T002 -> US1 (T003-T005). US2/US3 depend only on T001 and share the new Qt test file (do T008 before T010). T006 before T008/T010. T011 last.

## Parallel example

- T007 and T009 (separate support headers) in parallel; US1 (core) in parallel with US2/US3 (tests only).

## Implementation strategy

- MVP: US1. Split point if over 3 h: part 1 = US1, part 2 = US2 + US3 (spec Notes).
