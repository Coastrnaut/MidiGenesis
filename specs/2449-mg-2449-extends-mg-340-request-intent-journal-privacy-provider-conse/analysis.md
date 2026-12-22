# Analysis: MG-2449

| ID | Category | Severity | Location | Summary | Fix |
|----|----------|----------|----------|---------|-----|
| C1 | Coverage | MEDIUM | spec FR-003 vs tasks T005/T012 | FR-003 required the cost and token view's role rows to show the allowance; no task changed the view | FR-003 narrowed to the allowance query and `budget allowance`; the view panel is the GUI split (fixed) |
| I1 | Inconsistency | LOW | spec Edge Cases vs data-model "Answer origin" | `not_recorded` stated for every old record in the spec, only for received answers in the data model | spec edge case now says "for an attempt with a received answer" (fixed) |
| U1 | Underspecification | LOW | plan Storage, T002 | migration 0012 is also planned by MG-2529 | T002 and plan already say next free number; whichever lands second takes 0013 |
| U2 | Underspecification | LOW | research R5, T011 | edit lookup scans at most 10,000 newest decisions | stated as `unknown` beyond the bound in FR-010 values via T011; no change |

Coverage: 11 FR, 5 SC, 18 tasks; every FR and SC has at least one task (100%). Constitution: clean (Qt-free core,
nothing sends or resends, recovered route takes caller bytes only, migration added not edited, privacy). Critical: 0.
After the fixes: 0 open findings.
