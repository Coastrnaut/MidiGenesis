# Specification Analysis Report: MG-4165

Artifacts: spec.md, plan.md, tasks.md (with research.md, data-model.md, contracts/context-route.md, quickstart.md),
constitution 3.1.0. Read-only analysis, 2026-12-22, fix/mg-4165-local-context.

## Findings

| ID | Category | Severity | Location(s) | Summary | Recommendation |
|----|----------|----------|-------------|---------|----------------|
| U1 | Underspecification | MEDIUM | research R2, tasks T005 | The fix of the local route waits for the probe; its file and size are not known yet. | Accept: T001 runs first and R2 records the cause before T005; the decision rule (fix only the named cause, always show the reason) bounds it. Re-run converge after T005. |
| C1 | Coverage | MEDIUM | spec Edge Cases (switching provider while open; remote local model) | No task tests switching provider with the window open or a non-loopback local model. | Switching: configurationChanged re-binds today (ai_connection.cpp:591); name it in converge. Remote: covered by the unchanged consent/network rules and their tests; name it in converge. |
| C2 | Coverage | LOW | spec US2/AC2 "announced as offline" | T006 checks the failure and no switch, not the offline label after the person picks the offline engine. | Add to T006: after the failure, the person picks route 0 and creates; the candidate reads as offline (route offline, no profile). |
| I1 | Inconsistency | LOW | tasks T012 | Changing test_mg4048's local assertion touches a passed feature's test; plan does not list it. | Accept: the test asserted today's fault on purpose (MG-4048 converge names MG-4165); list tests/gui/test_mg4048_vary_keeps_paid.cpp in plan's structure at converge. |

No constitution conflict: offline default, no silent switch, no resend, chosen provider only; mg_core untouched.

## Coverage Summary

| Requirement Key | Has Task? | Task IDs | Notes |
|-----------------|-----------|----------|-------|
| FR-001 local route offered | Yes | T001, T004, T005 | |
| FR-002 candidate names profile | Yes | T004 | |
| FR-003 no other route; no resend | Yes | T006 | |
| FR-004 no switch by itself; offline announced | Yes | T006 (+C2) | |
| FR-004a chosen provider only | Yes | T006 | |
| FR-005 reason in the action window | Yes | T002, T007, T008 | |
| FR-006 local-only mode | Yes | T009 | |
| FR-007 Claude/API unchanged | Yes | T005, T011 (neighbours) | |
| FR-008 person's way, plant | Yes | T003, T010, T011 | |
| SC-001 | Yes | T004 | |
| SC-002 | Yes | T006 | |
| SC-003 | Yes | T007 | |
| SC-004 | Yes | T009 | |
| SC-005 | Yes | T003, T011 | |
| US1/AC1, US1/AC2 | Yes | T004 | |
| US2/AC1, US2/AC2 | Yes | T006 | |
| US3/AC1, US3/AC2 | Yes | T007 | |
| US4/AC1 | Yes | T009 | |

Unmapped tasks: none.

## Metrics

- Requirements: 9 FR, 5 SC, 7 acceptance scenarios (21 keys); tasks: 12
- Coverage: 21 of 21 keys have at least one task
- Ambiguities: 0; duplications: 0; critical issues: 0

## Next Actions

No critical issue. Implement with C2 applied in T006; T001 (probe) needs a build before T005.
