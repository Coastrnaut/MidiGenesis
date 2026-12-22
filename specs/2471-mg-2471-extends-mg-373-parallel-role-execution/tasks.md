# Tasks: Transaction scope of concurrent edits (MG-2471)

**Input**: spec.md, plan.md, data-model.md, contracts/transaction-scope.md
**Tests**: requested by the spec (FR-010, test `backlog.r8_198.ac01`).

## Phase 1: Setup

- [ ] T001 Confirm the existing rules the statement cites: stale before noop, agent-main refusal before stale (src/workspace/service.cpp), baseMoved in src/orchestration/parallel_roles.cpp; record line references in specs/2471-mg-2471-extends-mg-373-parallel-role-execution/research.md

## Phase 2: Foundational

- [ ] T002 Create include/midigenesis/orchestration/edit_transaction_scope.h with `kEditTransactionScopeSchema` ("mg.edit.transaction_scope/1"), `editTransactionScope()` and `checkScopeStatement()` per contracts/transaction-scope.md

## Phase 3: User Story 2 - the statement (P1)

**Independent test**: the statement names four surfaces in order `gui`, `cli`, `mcp`, `agent_batch` and every claim; two calls give the same bytes.

- [ ] T003 [US2] Implement src/orchestration/edit_transaction_scope.cpp: surfaces "exactly `gui`, `cli`, `mcp`, `agent_batch`, in that order"; actor `user` | `user_cli` | `agent:<role>`; writes `any_branch` (gui, cli) or `draft_only` (mcp, agent_batch); stale `{code: "ws.service.stale", stored: false, retried: false, rebased: false}`, agent_batch `{code: "base_moved", merged_draft: false, candidates_kept: true}`; batch `{snapshot: "immutable_base", writer: "single", order: "plan", on_base_moved: "no_merged_draft_candidates_kept"}`
- [ ] T004 [US2] Implement `checkScopeStatement()` in src/orchestration/edit_transaction_scope.cpp naming each missing or wrong claim `<surface>.<field>`, `batch.<field>`, `schema` or `surfaces`

## Phase 4: User Story 1 - concurrent edits serialize (P1)

**Independent test**: 20 repetitions of gui/cli/mcp concurrent edits on one draft branch store exactly one version; a batch over a moved base writes no merged draft.

- [ ] T005 [US1] Write tests/core_standalone/edit_transaction_scope_check.cpp: one MemoryWorkspaceStore, one WorkspaceService per surface opened with WorkspaceService::open on its own thread (gui = DocumentBridge-equivalent Actor::user(), cli = Actor::cli(), mcp = Actor::agent("bass_specialist") with kind agent_patch); start barrier; 20 repetitions: exactly one stored, two ws.service.stale, version count +1
- [ ] T006 [US1] In the same check: recovery (refused edit prepared again on the new head is stored); a commitSequence whose second request fails stores nothing; agent commit on main refused ws.service.not_permitted with nothing stored; edge cases (same content still stale, no-change edit ws.service.noop, other branch not affected)
- [ ] T007 [US1] In the same check: runParallelBatch with a gui commit on main inside a job's work: baseMoved true, no merged draft, every accepted result stored as its candidate; an analysis-only batch writes no version
- [ ] T008 [US1] In the same check: judge function applied to the real observation (must pass) and to four planted ones (two stored from one base; agent commit on main stored; merged draft over a moved base; statement with a claim and with a surface removed), each failing with a named reason; print "edit_transaction_scope_check: OK"
- [ ] T009 [US1] Register `backlog.r8_198.ac01` in tests/core/CMakeLists.txt (mg_test_program mg_core_tests, PASS_REGULAR_EXPRESSION "edit_transaction_scope_check: OK", TIMEOUT 300) and add its row to tests/governance/gate_core_step/core-step-dropped-tests.tsv if the core filter drops it

## Phase 5: Polish

- [ ] T010 Regenerate tests/resources/generated/reference/interfaces/interface-index.json for the new schema literal (MODE=write then MODE=check "0 defects")
- [ ] T011 Build mg_core_tests through the build token and run `^backlog\.r8_198\.ac01$|^core\.parallel_roles_standalone$|^governance\.(interface_index|r6_test_honesty)$` through the test token; cmake-script-policy unaffected (no new cmake script)

## Dependencies

T001 -> T002 -> T003/T004 -> T005..T008 -> T009 -> T010 -> T011. US2 before US1 because the check judges the statement.

## Parallel examples

T003 and T004 touch one file (sequential). T005..T008 one file (sequential). No [P] tasks.

## Implementation strategy

MVP is US2 + US1 together (the check is the acceptance test). Single increment.
