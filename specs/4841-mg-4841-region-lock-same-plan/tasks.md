# Tasks: An unchanged plan works over every lock

**Input**: Design documents from `/specs/4841-mg-4841-region-lock-same-plan/`

**Prerequisites**: plan.md, spec.md, research.md, contracts/lock-named.md

**Tests**: asked for by FR-005.

## Phase 1: Setup

T001 to T005 were opened again on 2026-12-31: both tests were red on 2026-12-26, and the test and the rule have changed since.

- [ ] T001 Register the check program and its two tests in tests/cli/CMakeLists.txt

## Phase 2: User Story 1 - the same plan again (P1)

**Goal**: no lock stops the song's own plan. **Independent Test**: `mg4841_same_plan_check commands`.

- [ ] T002 [US1] Apply the same plan over each kind of lock, by the bridge and by the real command, in tests/core_standalone/mg4841_same_plan_check.cpp (FR-001, FR-002, SC-001)
- [ ] T003 [US1] Plant the fault of R284, a compile without the song under it, in tests/core_standalone/mg4841_same_plan_check.cpp (FR-005)

## Phase 3: User Story 2 - the refusal names the lock (P2)

**Goal**: every refusal has a name. **Independent Test**: `mg4841_same_plan_check rule`.

- [ ] T004 [US2] Test the names for each kind of lock and for two parts or sections of one name in tests/core_standalone/mg4841_same_plan_check.cpp (FR-003, FR-004, SC-002)
- [ ] T005 [US2] Name them in `lockChangeText` in src/workspace/lock_rule.cpp (FR-003)

## Phase 4: Polish

- [ ] T006 Run the tests after the shared build

## Dependencies & Execution Order

T001 first; T004 before T005; T006 last. The two stories are independent.

## Implementation Strategy

US1 proves the repair, US2 adds the name.
