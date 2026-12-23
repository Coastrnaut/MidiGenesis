# Analysis of spec, plan and tasks (MG-4203, 2026-12-22)

| Item | Met by | Gap found, and what was done |
|---|---|---|
| FR-001 | T002, T003 | one case alone would have hit only the second of two checks with the same code; two cases (research D2) |
| FR-002 | T004 | none |
| FR-003 | T006 | none |
| FR-004 | T001 | none |
| FR-005 | T007 | none |
| FR-006 | T008 | none |
| SC-001 | T001 to T006 | none |
| SC-002 | T010 | leaving out one read-only check changes nothing, because the store refuses as well; the planted fault leaves both out (research D4) |
| SC-003 | T007 | none |
| SC-004 | T008 | none |
| Ledger AC-1 | T002 to T004, T006, T010 | none |
| Ledger AC-2 | T007, spec Clarifications | the check is not registered again; nothing replaced it, so the spec says that instead of naming an entry |
| Ledger AC-3 | T008 | the comparison is made once by hand; no row about another check is corrected (spec Clarifications) |
| Edge case: another branch | tested by MG-2498 | no task here |

Constitution: no conflict. Tasks without a requirement: T005 (edge case), T009.
