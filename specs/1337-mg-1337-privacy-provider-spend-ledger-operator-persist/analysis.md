# Analysis: MG-1337 (speckit-analyze, 2026-12-22)

Artifacts read: spec.md, plan.md, tasks.md, research.md, data-model.md, contracts/spend-record.md, quickstart.md, the
constitution (3.1.0), and the real code paths the plan names (src/ai/keys/budget.cpp:476-544, src/ai/keys/key_ring.cpp:
43-44, 502-511, 754-787, src/ai/provider/resilience.cpp:170, tests/privacy_provider.cmake, tests/ai/multikey/multikey.cmake,
tests/qt/CMakeLists.txt:378-388).

| ID | Category | Severity | Location | Summary | Fix |
|----|----------|----------|----------|---------|-----|
| C1 | Coverage | MEDIUM | spec FR-010, FR-014; tasks T026 | The driver option (path refusal, existing file, opening line, summary file) has no test; the mg_core program cannot reach tests/tools/real_validation.cpp | Added T030: a mock-only Qt test `test_real_validation_spend_records` (tests/qt/test_real_validation_spend_records.cpp, linked to `mg_real_validation` like test_real_validation_budget), added to the targeted regex |
| U1 | Underspecification | MEDIUM | spec FR-001; budget.cpp:518-521 | "Each sent or refused request" is wider than the code path: requests rejected as invalid before the budget checks (budget.cpp:518, 521) never reach `recordResult`, so they would have no record | FR-001 now says each request that reaches the budget's checks (sent, or refused by a cap, pace, cancel or preflight check); invalid requests rejected before them are not paid requests and get no record (stated in Edge Cases) |
| F1 | Inconsistency | LOW | quickstart.md regex vs tasks.md regex | quickstart's regex lacked `core.uncached_equivalent`, `test_real_validation_budget` and the governance rows | quickstart now points to the tasks.md regex |
| F2 | Inconsistency | LOW | plan Testing line | the multikey rows are `core.r6_multikey_<case>` (mg_param_tests, multikey.cmake:10); plan said `core.r6_multikey_*` only loosely | kept: the regex `core\.r6_multikey.*` matches; wording left |

Coverage: FR-001..FR-017 each map to at least one task (FR-001/002/003/004/005 → T004, T008, T011, T013-T016;
FR-006 → T015; FR-007/015/017 → T006, T007, T022-T025; FR-008 → T017-T019; FR-009 → T020-T021; FR-010/014 → T009,
T026, T030; FR-011 → T028; FR-012/013 → T011, T022, T026; FR-016 → T005). SC-001 → T013-T016; SC-002 → the eight
sub-cases; SC-003 → T013; SC-004 → T003 (mocks only). 18 requirements and criteria groups, 30 tasks, coverage 100%.

Constitution: no conflict (Qt-free core, integer arithmetic, mocks labelled and never counted as real, no network,
privacy fields bounded, no resend or switch).

Metrics: ambiguity 0, duplication 0, critical 0, high 0, medium 2 (fixed), low 2 (F1 fixed, F2 kept).
