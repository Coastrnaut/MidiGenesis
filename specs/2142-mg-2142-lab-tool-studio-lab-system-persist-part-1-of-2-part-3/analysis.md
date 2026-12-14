# Specification Analysis Report: MG-2142

| ID | Category | Severity | Location | Summary | Resolution |
|----|----------|----------|----------|---------|------------|
| C1 | Conflict in the record | LOW | spec Input, FR-005 | "Differentiated" and "fixture hashes stay" cannot both hold if it means new results | Assumptions: in words only; real change is a separate item |

| Requirement | Tasks |
|-------------|-------|
| FR-001 | T003 |
| FR-002, FR-003, SC-001 | T001, T004 |
| FR-004 | T002, T004 |
| FR-005, SC-002 | T004, T007 |
| SC-003 | T006 |

Constitution issues: none. Unmapped tasks: none. Requirements 5, success criteria 3, tasks 7, coverage 100%, critical 0,
open findings 0.

Converge, 2026-12-13: read again against semantic_diversity.h and the catalog program; 5 requirements, 3 success criteria, 4 scenarios and 4 edge cases are in the code. No gap; the generated report (T006) and the test run (T007) are open.

## Coverage of every MUST, 2026-12-13

V = `backlog.cap_0514.ac03_close_pairs_listed_for_review` (`reviewSelftest` in tests/tools/catalog_tool.cpp), D =
`catalog.semantic_diversity_negative` (`diversitySelftest`), C = `catalog.semantic_diversity` with the real catalog. Written and compiled, not run.

| MUST, each half | Where in the test |
|---|---|
| FR-001 one named distance, 0.40 | V: 0.399 is listed, 0.40 is not |
| FR-002 every pair below it / closest first / equal by id / "None." | V: the order of five of seven / the same / `same_a` before `same_b` / the empty list |
| FR-003 both ids, distance, both descriptions | V: the row of `same_a` |
| FR-004 below 0.20 fails / from 0.20 up does not | D: the planted near duplicate fails and is listed / C: the real catalog has three pairs from 0.281 to 0.375 and must pass |
| FR-005 nothing else changes | C and the fixture hashes of the catalog tests; no strategy file is touched |

Converge with this rule: nothing missing. C compares with the committed report, which is written in the lead's final run (T006).
