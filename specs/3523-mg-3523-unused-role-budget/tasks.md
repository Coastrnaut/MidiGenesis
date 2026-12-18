# Tasks: Roles still working get the budget another role left (MG-3523)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/role-shares.md beside this file.
**Tests**: requested by the spec (SC-001..SC-004); written in the existing standalone check.

## Phase 1: Setup

Nothing to set up: the feature uses mg_core and the existing check.

## Phase 2: Foundational

- [x] T001 Declare the share mode in `include/midigenesis/orchestration/parallel_roles.h`: `enableRoleShares(keys)` (Status, `orch.parallel.shares` for empty, duplicate, after a reservation, twice), `ShareHolderScope`, `finishShare(key)`, `roleSharesJson(roles)`, the ticket's holder, `ParallelOptions::roleShares` (default false), `BatchReport::roleShares` (optional Json, not in the digest), constant `kRoleShareRefused = "budget.role_share"`

## Phase 3: User Story 1 - Unused budget moves to the roles still working (P1)

**Independent test**: 3 jobs, 10 calls: first 4/3/3; the first ends after 1 call; the others become 5 and 4.

- [x] T002 [US1] Share cases in `tests/core_standalone/parallel_roles_check.cpp`: first shares 4/3/3 (calls) and tokens; move after the first job ends; no receiver (stranded); ended jobs receive nothing
- [x] T003 [US1] First shares "limit / jobs rounded down, +1 for the first (limit mod jobs) jobs in plan order" and the move rule "rest = max(0, share - used - open); split evenly among jobs not ended, remainder one each in plan order" in `src/orchestration/parallel_roles.cpp` (enableRoleShares, finishShare)
- [x] T004 [US1] `runParallelBatch` in `src/orchestration/parallel_roles.cpp`: with `roleShares` on, enable shares for the jobs in plan order, open a holder scope around each job's work, call finishShare when the work returns (any outcome, exception included)

## Phase 4: User Story 2 - The total cap is never passed (P1)

**Independent test**: mock adapter; a request over its job's share is refused (`budget.role_share`) with 0 sends; a request over the total keeps the existing code.

- [x] T005 [US2] Cases in `tests/core_standalone/parallel_roles_check.cpp`: over-share refusal with 0 mock sends; share fits but total does not (existing code); no holder refused; open reservation at the end stays charged; peak of used + reserved never above the limits
- [x] T006 [US2] `reserve`/`settle` in `src/orchestration/parallel_roles.cpp`: the holder's share check (calls: used + 1 <= final; tokens: used + open + want <= final) before the total checks, both charged on grant; settle charges the ticket's holder; a settle after the holder ended is not moved
- [x] T007 [US2] `SharedBudgetProvider::send` maps `budget.role_share` to FailureKind::LimitExceeded with the same code (inner not called); `outcomeForError` maps it to budget_exhausted (`src/orchestration/parallel_roles.cpp`)

## Phase 5: User Story 3 - The result shows the shares (P2)

**Independent test**: the report block's arithmetic: first + in - out = final; sum of final = limit; off: no block, same digest.

- [x] T008 [US3] `roleSharesJson` (schema mg.role_shares/1: order, end_order, rule, per limited dimension: limit and per job key, role, first, used, moved_in, moved_out, final, stranded) and `BatchReport::roleShares` filled in `runParallelBatch` (`src/orchestration/parallel_roles.cpp`)
- [x] T009 [US3] Cases in `tests/core_standalone/parallel_roles_check.cpp`: report arithmetic and order; a batch with shares off has no block and the same digest as before

## Phase 6: Polish

- [x] T010 Header comment and contract pointer in `include/midigenesis/orchestration/parallel_roles.h`; targeted tests (`parallel_roles|context_stale|role_schedule|full_song|concurrent_realis|qt_free`) green

## Dependencies

T001 before all. T002 before T003 and T004; T005 before T006 and T007; T009 after T008. US1 and US2 share `parallel_roles.cpp`, so they run one after the other. MVP: US1 + US2 (both P1; caps must hold before the mode is usable).
