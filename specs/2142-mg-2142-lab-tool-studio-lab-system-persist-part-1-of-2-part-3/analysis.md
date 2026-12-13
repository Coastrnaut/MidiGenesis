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
