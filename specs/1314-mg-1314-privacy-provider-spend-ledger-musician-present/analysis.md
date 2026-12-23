# Analysis: MG-1314

| ID | Category | Severity | Location | Summary | Fix |
|----|----------|----------|----------|---------|-----|
| C1 | Coverage | MEDIUM | spec FR-007, tasks T008 | the read-only rule (no reserve, send, resend, switch) had no task asserting it | T008 now checks byte-identical attempt rows and zero mock sends (fixed) |
| C2 | Coverage | LOW | spec FR-010, tasks T010 | "role and provider rows unchanged" had no explicit check | T010 now compares cap rows and shares (fixed) |
| I1 | Inconsistency | LOW | spec FR-010 | FR-010 sat between FR-004 and FR-005 | moved after FR-009 (fixed) |
| I2 | Inconsistency | LOW | src/workspace/cost_token_view.cpp:18 vs provider_budget.cpp:84 | pre-existing: the view labels a cancelled-after-dispatch attempt with reported usage as reported tokens, while `attemptCharge` charges its reservation | out of scope; the split uses `attemptCharge`'s rule (research R1), so FR-003 holds; a label fix would be a separate routine fix |

Coverage: 10 FR, 4 SC, 13 tasks; every FR and SC has at least one task (FR-001..003 → T002/T003/T008; FR-004 → T005/T009;
FR-005 → T006; FR-006 → T007; FR-007 → T008; FR-008 → T010; FR-009 → T008 (mock-only planted data); FR-010 → T010;
SC-001..003 → T008/T010; SC-004 → T013 regression regex). Constitution: clean (Qt-free core, read-only, no migration,
privacy, spend rules unchanged). Critical: 0. After the fixes: 0 open findings (I2 recorded as pre-existing, not in scope).
