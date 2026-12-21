# Specification Analysis Report: MG-3775 reopen shows the plan; plan value parity

| ID | Category | Severity | Location(s) | Summary | Recommendation |
|----|----------|----------|-------------|---------|----------------|
| C1 | Coverage | MEDIUM | spec Edge Cases (unreadable session or plan), T002 | The reason text for unreadable records is built in T002 but no test plants a damaged store. | Accept: the code path is a plain status sentence; note it as untested in the report. |
| C2 | Coverage | LOW | spec FR-007, T002 | The refresh after a composer change is wired (composerUpdated) but the test checks reopen only. | Accept; the reopen path calls the same refresh. |
| I1 | Inconsistency | LOW | spec Clarifications vs plan | The spec names the parity proof's functions in a clarification; the plan names them too. Consistent. | None. |

**Coverage**

| Requirement | Has task? | Tasks |
|-------------|-----------|-------|
| FR-001 | yes | T001, T002, T003, T005 |
| FR-002 | yes | T004, T005 |
| FR-003 | yes | T005 (mock call count 0) |
| FR-004 | yes | T002 |
| FR-005 | yes | T006 |
| FR-006 | yes | T003 |
| FR-007 | yes | T002 (C2) |
| SC-003 | yes | T005, T006, T007, T009 |

**Constitution alignment**: no issues (reads durable records only; no provider contact; Qt-free rule in mg_core).

**Metrics**: 7 FR + 1 buildable SC, 9 tasks, coverage 100%, ambiguities 0, duplications 0, critical 0, high 0.

**Next actions**: proceed to /speckit-implement.
