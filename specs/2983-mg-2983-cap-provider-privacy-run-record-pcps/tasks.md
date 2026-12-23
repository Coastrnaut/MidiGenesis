# Tasks: MG-2983 Provider run record

**Input**: [spec.md](spec.md), [plan.md](plan.md), [data-model.md](data-model.md), [contracts/provider-run-record.md](contracts/provider-run-record.md)
**Tests**: requested by the spec (FR-007, CTest `backlog.mg2983.ac01` and `backlog.mg2983.ac02`).

## Phase 1: Setup

- [x] T001 Declare `AnswerAttempt` and `providerRunRecord(table, registry, sessionRoles, taskByRole, outcomes, attempts)` in include/midigenesis/orchestration/provider_run_record.h (Qt-free; includes routing.h, coordinator.h)

## Phase 2: User Story 1 - effective route per role and fallback reported (P1)

**Independent test**: routing fixture (default A, role choice B, task override, offline-only role, missing profile, one fallback).

- [x] T002 [US1] Role rows in src/orchestration/provider_run_record.cpp: run order = coordinatorRoles() limited to the session roles ("empty = default session roles") plus kReviewerRole; route via `RoutingTable::select(role, taskByRole[role])`; "offline" route has empty kind/origin/model/label; a profile not in the registry shows "`missing` for kind/origin/model/label" plus problem `profile missing: <role>: <id>`
- [x] T003 [US1] Fallback per row from the role outcomes: fallback, fallback_code ("`fallback` when none recorded, \"\" when no fallback"), `announcements` one `offline fallback (announced): role <role>: <code>` per fallback outcome in run order, `fallback_count`, `unknown_roles` for outcome roles outside the run order, in src/orchestration/provider_run_record.cpp
- [x] T004 [US1] Mode `route` in tests/core_standalone/mg2983_provider_run_record_check.cpp: synthetic registry (two local-compatible loopback profiles, made with makeProviderProfile, no key), table with default A, role choice B for one role, task override for another, a role choice to a missing profile id, an offline-only role; one truncated fallback outcome and at least one role with no outcome (fallback false); independent oracle recomputes every row; planted record (the role-choice row replaced by the default route and its fallback cleared) must be rejected

## Phase 3: User Story 2 - repair turns with reason, path and message; outcomes counted apart (P1)

- [x] T005 [US2] Repair turns in src/orchestration/provider_run_record.cpp: attempts grouped by role in order; every attempt n >= 2 is a repair turn carrying reason, path and message of attempt n-1 (message "clipped to 200 bytes"), outcome `accepted` or `rejected`; a rejected attempt with an empty reason, path or message gives problem `repair turn incomplete: <role> attempt <n>: <field>` and the role is not counted; attempt roles outside the run order go to `unknown_roles`
- [x] T006 [US2] Counts in src/orchestration/provider_run_record.cpp: "1 attempt accepted -> first_answer_accepted; >1, last accepted -> repaired_accepted; >1, last rejected -> repair_rejected; 1 attempt rejected -> not_repaired"
- [x] T007 [US2] Mode `repair` in tests/core_standalone/mg2983_provider_run_record_check.cpp: four roles, one per outcome, plus one role with a rejected attempt lacking a path; each count exactly 1 and the incomplete role named; planted record (the repaired role counted as first-try) must be rejected

## Phase 4: Polish

- [x] T008 Register `backlog.mg2983.ac01` (args `route`) and `backlog.mg2983.ac02` (args `repair`) with PASS_REGULAR_EXPRESSION `mg2983_provider_run_record_check <mode>: OK`, TIMEOUT 300, in tests/privacy_provider_r7.cmake
- [x] T009 Add sorted rows for both tests to tests/governance/gate_core_step/core-step-dropped-tests.tsv
- [x] T010 Build mg_core_tests through the build token and run `^backlog\.mg2983\.ac0[12]$` through the test token (quickstart.md)

## Dependencies

T001 → T002 → T003 → T004; T001 → T005 → T006 → T007; T004/T007 → T008/T009 → T010.

## Parallel

US1 (T002-T004) and US2 (T005-T007) touch separate functions; T008 and T009 touch different files.

## Strategy

MVP is User Story 1 (AC-1); User Story 2 (AC-2) is independent.
