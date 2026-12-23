# Specification Analysis Report: MG-4153

Read-only pass over spec.md, plan.md and tasks.md (2026-12-22), written by hand.

| ID | Category | Severity | Location(s) | Summary | Recommendation |
|----|----------|----------|-------------|---------|----------------|
| U1 | Underspecification | MEDIUM | spec.md §Key Entities "target notes"; tasks T003 | The spec defines targets as the goal chord's notes; the compiler hands each end its own target list. If they differ, the reading is unclear. | T003 reads the target list the compiler hands over (the recorded input), which is the goal chord for an authentic cadence; note it in the code comment. |
| U2 | Underspecification | LOW | tasks T007; spec FR-005 | "Read as MG-2714 reads them" refers to the reading in position_response_check.cpp. | T007 restates that reading in the new file (last note of the phrase on a target, held to the end) rather than linking the other test. |
| C1 | Coverage | LOW | spec SC-004 | "0 product files change" has no task; it is a property of the diff. | Check at review: the diff touches only tests/ and the spec folder. |
| I1 | Inconsistency | LOW | plan.md §Testing vs tasks T008 | Same three test names in both; no drift. | none |

**Coverage Summary Table:**

| Requirement Key | Has Task? | Task IDs | Notes |
|-----------------|-----------|----------|-------|
| FR-001 engine run directly on the compiler's facts | yes | T002, T004 | |
| FR-002 verdict per engine, seed, end | yes | T003 | |
| FR-003 ignoring engine reported | yes | T006 | |
| FR-004 rule switched off caught | yes | T005 | |
| FR-005 compiled case kept | yes | T007 | |
| FR-006 no product change, MG-2714 unchanged | yes | T008 (new entries only) | see C1 |
| SC-001 | yes | T004 | |
| SC-002 | yes | T005 | |
| SC-003 | yes | T006, T007 | |
| SC-004 | review | | see C1 |

**Constitution Alignment Issues:** none. The check is Qt-free (links mg_core), offline, changes no output.

**Unmapped Tasks:** T001 (setup), T009 (build and run).

**Metrics:** 10 requirements (6 FR, 4 SC); 9 tasks; coverage 9 of 10 by task, 1 by review; ambiguity 1; duplication 0;
critical 0.

**Next actions:** no CRITICAL issue; proceed to implement, with U1 and U2 handled in the code.
