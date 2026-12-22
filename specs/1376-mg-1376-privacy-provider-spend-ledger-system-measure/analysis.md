# Analysis: MG-1376

| ID | Category | Severity | Location | Summary | Fix |
|----|----------|----------|----------|---------|-----|
| I1 | Inconsistency | MEDIUM | tasks T004, research R2 | "latest attempt state replied" read from the raw record would differ from the run's completion, which reads `cellStates` (recovery.json turns a cut-off send into uncertain) | T004 and R2 now use `cellStates`, the same rule as `completion` (fixed) |
| A1 | Ambiguity | LOW | spec SC-001 | the value list named 0.25 once though it is both cell 3's cost and the fallbacks' cost; picks value missing | SC-001 names each figure (fixed) |
| U1 | Underspecification | LOW | data-model mock rule | a mock record may carry a scripted `cost_usd_eq` | FR-007 and T009 already force 0 for mock runs; no change |

Coverage: 9 FR, 4 SC, 15 tasks; every FR and SC has at least one task (FR-001 → T003, T010; FR-002 → T003, T010;
FR-003 → T004, T007; FR-004 → T004, T005; FR-005/006 → T006, T008; FR-007 → T009, T010; FR-008 → T011, T012, T014;
FR-009 → T005, T008, T010, T012; SC-001..004 → T005, T008, T010, T012). Constitution: clean (Qt-free core, read-only,
no send, resend or switch, unknown never zero, mock never real). Critical: 0. Duplications: 0. After the fixes: 0 open
findings.
