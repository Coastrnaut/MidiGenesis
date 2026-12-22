# Specification Analysis Report: MG-1717

| ID | Category | Severity | Location(s) | Summary | Recommendation |
|----|----------|----------|-------------|---------|----------------|
| C1 | Underspecification | LOW | tasks.md T001 | revision/patch/fill need a project file; the test must build one | compile a valid plan to a .mgproj first in the script |
| U1 | Underspecification | LOW | spec.md US3 | `rest` must be a parameter of contour_arch, else the PARAM is refused | confirm at implement time (grammar.md example uses it on contour_arch) |

**Coverage**

| Requirement | Has task? | Tasks |
|---|---|---|
| FR-001 | yes | T001-T003 |
| FR-002 | yes | T001 |
| FR-003 | yes | T004 |
| FR-004 | yes | T005-T006 |
| FR-005 | yes | T007 (CLI suites) |
| SC-001..003 | yes | T001, T004, T005 |

Constitution: mg_core unchanged (Qt-free rule untouched); no code added or renamed; offline. Unmapped tasks: none.
Metrics: 5 FR, 3 SC, 7 tasks, coverage 100%, ambiguity 0, duplication 0, critical 0. Next: implement.
