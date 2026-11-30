# Tasks: MG-218 Agent coordination

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/coordinator-api.md, quickstart.md
**Tests**: required (test-first; failing build recorded before implementation).

## Phase 1: Setup

- [X] T001 Extend `RoleProfile` in include/midigenesis/orchestration/role.h with `stage`, `inputs`, `limits` (appended after the existing fields so existing aggregate initializers stay valid) and declare include/midigenesis/orchestration/coordinator.h per contracts/coordinator-api.md: `SessionBudget` (maxSteps "16 (1..32)", providerCallsPerRole "1 (0..4)", providerCallsPerSession "4 (0..32)", outputTokensPerSession "8192 (0..65536)", proposalsPerRole "4 (1..8)", proposalsPerSession "16 (1..32)", findingsPerSession "256 (1..1024)"), `SessionConfig` (parallelWorkers "1 (1..4)"), `SessionFinding`, `Footprint`, `SessionProposal`, `RunLogEntry` (message "<= 300 bytes, redacted"; at most 512 entries), `SessionStatus`, `Coordinator` (FR-001..FR-010)

## Phase 2: User Story 1 - Role contracts (P1)

- [X] T002 [US1] Write failing test `roleContracts` in tests/unit/test_orch_coordination.cpp: >= 20 profiles, unique valid ids, title/stage/responsibilities/inputs/outputs/limits non-empty, the five new ids present, analysis-only roles propose nothing, every `coordinatorRoles()` id registered (FR-001, SC-001)

## Phase 3: User Story 2 - Coordinated session (P1)

- [X] T003 [US2] Write failing tests `sessionOrderAndApproval` (default order in the log; score revision unchanged; every staged proposal pending with its role as author), `briefWaitsForApproval` (brief stages only the lead plan, status awaiting_approval; after approval the next run analyses the new score), `deterministic` (two runs: identical log JSON), `parallelEqualsSequential` (2 and 4 workers) in tests/unit/test_orch_coordination.cpp (FR-002, FR-003, FR-009, FR-010, SC-003, SC-004)

## Phase 4: User Story 3 - Merge rules (P1)

- [X] T004 [US3] Write failing tests `footprints` (a regenerate_phrase footprint equals the cells recounted from an independently applied transaction), `conflictingProposals` (same track and bars from two roles: earlier kept, later conflict naming the cells; other track kept; swapped submission order swaps the winner; plan revision conflicts with everything; locked-note proposal invalid), `refreshRestages` (approve one; a non-overlapping stale proposal re-staged on the current sequence and approvable; an overlapping one withdrawn) in tests/unit/test_orch_coordination.cpp (FR-004, FR-005, SC-002)

## Phase 5: User Story 4 - Budgets, cancellation, log (P2)

- [X] T005 [US4] Write failing tests `budgets` (maxSteps 2 runs two roles, status budget_exhausted; proposalsPerSession 1; provider budget 1 with a counting mock -> at most one request, later roles offline), `cancellation` (cancel before run: no role runs, status cancelled), `logBoundsAndRedaction` (512-entry bound with truncation marker, 300-byte entries, secret-like text redacted), `badConfig` (unknown role, maxSteps 0 or 33, workers 5) in tests/unit/test_orch_coordination.cpp (FR-006, FR-007, FR-008, SC-005)
- [X] T006 Add a coordinator step to tests/core_standalone/orchestration_check.cpp (default session on a compiled plan stages at least zero proposals, leaves the score unchanged and logs a final status)
- [X] T007 Record the failing build to .autonomy/evidence/MG-218/red-phase-build.log
- [X] T008 Implement the five new profiles and stage/inputs/limits of all profiles in src/orchestration/role.cpp
- [X] T009 Implement src/orchestration/coordinator.cpp per spec Clarifications (role adapters, footprints, merge, staging, refresh, budgets, cancellation, parallel analysis, bounded redacted run log, JSON report)

## Phase 6: Polish

- [X] T010 [P] Write docs/orchestration/agent-coordination.md and add the MG-218 note to docs/research/round2-musical-intelligence.md
- [X] T011 Run the native checks (Debug and Release builds, Release ctest orch subset, core-only build and tests, research check) and save .autonomy/evidence/MG-218/feature-check.log
- [X] T012 Commit `feat(mg-218): ...` without attribution trailers

## Dependencies

T001 -> T002..T006 -> T007 red build -> T008, T009 -> T010..T012.

## Parallel opportunities

T010 alongside T011 preparation; test-writing tasks touch one file and are sequential.

## Implementation strategy

MVP = US1 + US2 + US3 (contracts, session, merge); then budgets, cancellation and log bounds.

## Phase 7: Convergence

- [X] T013 Add test `pendingLimit` in tests/unit/test_orch_coordination.cpp (state with maxPending 1, two kept proposals: the second is not staged and carries an `orch.coord.state` reason) per spec Edge Cases (partial)
- [X] T014 Align specs/218-mg-218-agent-coordination/data-model.md status transitions and log events with the implementation (no `running` status; budget skips logged as `budget`; `note`, `provider`, `parallel` events) per data-model (contradicts)
