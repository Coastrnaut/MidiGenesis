# Tasks: MG-3080 honest cost cells in the audit export

**Input**: spec.md, plan.md, data-model.md, contracts/cost-block.md
**Tests**: requested by the ledger acceptance (answer key and planted faults).

## Phase 1: Setup

- [X] T001 Add the empty header include/midigenesis/ai/audit_cost.h and src/ai/audit_cost.cpp (mg_core, Qt-free) and re-run `cmake --preset windows-msvc-ninja` so the globbed source is built

## Phase 2: Foundational

- [X] T002 Declare `CallCostCell`, `AuditCostReview` (fields of data-model.md; `basis` one of "known", "upper_bound", "unbounded"; `usd_per_approval_reason` one of "", "no approvals", "cost unknown") and `auditCostReview(const SessionAudit&, const PriceTable&, const std::map<int, double>& ceilings)` plus `toJson()` in include/midigenesis/ai/audit_cost.h

## Phase 3: User Story 1 - cost cells and ceilings (P1)

**Independent test**: planted audits against the answer key in tests/core_standalone/mg3080_audit_cost_check.cpp

- [X] T003 [US1] Implement known, upper_bound and unbounded cells (mock and replay 0 USD; else `estimateCost` with reported usage; a ceiling only from `ceilings`), `usd_known`, the basis counts, ceilings used and unused and `usd_upper_bound` (null when any call is unbounded) in src/ai/audit_cost.cpp
- [X] T004 [US1] Write the answer-key cases (mock only; priced cloud; unpriced without ceiling; unpriced with ceiling; ceiling on a known call; failed call; empty audit) and a test-side checker of every cell in tests/core_standalone/mg3080_audit_cost_check.cpp

## Phase 4: User Story 2 - cost per approval (P1)

- [X] T005 [US2] Implement approvals (1 when `acceptedScoreHash` is set), `usd_per_approval` with its reason and `usd_per_approval_upper_bound` in src/ai/audit_cost.cpp
- [X] T006 [US2] Add the approval cases (zero approvals; one with known costs; one with an unknown bounded cost) and the planted faults (a bound without a ceiling, a cost per approval at zero approvals, a known total counting an unknown call, a saving field) to tests/core_standalone/mg3080_audit_cost_check.cpp

## Phase 5: User Story 3 - the command, no call, no saving (P2)

- [X] T007 [US3] Read `params.reservations` (at most 4096 entries of {seq integer >= 0, usd_ceiling number >= 0}; unknown seq, repeat or bad value: `studio.usage.reservations`, exit 2, nothing written), add `result.cost`, and extend the params and output catalog schemas in src/cli/studio/studio_audit.cpp
- [X] T008 [US3] Register `backlog.rr19_0014.ac01` (PASS_REGULAR_EXPRESSION "mg3080_audit_cost_check ac1: OK") and a host case `backlog.rr19_0014.ac01_host` running midigenesis_studio_core on a planted audit (cost block present, reservations refusal exit 2, no saving key) in tests/core/CMakeLists.txt and tests/cli/CMakeLists.txt

## Phase 6: Polish

- [X] T009 Build mg_core_tests and midigenesis_studio_core through the token; run `^(backlog\.rr19_0014\.|cli\.r6_audit_export$|core\.r6_studio_catalog|cli\.studio)`; regenerate the interface index if the catalog check asks; check test honesty

## Dependencies

T001 -> T002 -> (T003, T005) -> (T004, T006) -> T007 -> T008 -> T009. US1 and US2 share the source file, so they run one after the other.

## Strategy

MVP is US1 (honest cells); US2 and US3 complete the acceptance.
