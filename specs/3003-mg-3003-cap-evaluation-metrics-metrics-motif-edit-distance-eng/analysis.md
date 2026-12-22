# Specification Analysis Report: MG-3003

| ID | Category | Severity | Location(s) | Summary | Recommendation |
|----|----------|----------|-------------|---------|----------------|
| F1 | Inconsistency | LOW | quickstart.md step 2; tasks.md regex | The quickstart regex leaves out `cli.analyze_motif_reference`, which tasks.md names. | Use the tasks.md regex in the quickstart. |
| F2 | Underspecification | LOW | tasks.md T008 | "from `computeMetrics` or `registryReport`" leaves the source of the registry value open. | Name `registryReport(c).values` (what `analyze --all` prints, src/cli/main.cpp:1010). |
| F3 | Coverage | LOW | spec.md Edge Cases (too-short line); tasks.md T008 | The case "no melody line or fewer than 4 intervals" has no test step. | Add it to T008: reference and theme unknown, reason "no full cell". |

**Coverage Summary**

| Requirement | Has Task? | Task IDs |
|-------------|-----------|----------|
| FR-001 | yes | T006, T007 |
| FR-002 | yes | T003, T008 |
| FR-003 | yes | T008, T009 |
| FR-004 | yes | T008, T009 |
| FR-005 | yes | T008, T012 |
| FR-006 | yes | T008, T010 |
| FR-007 | yes | T014, T015 |
| FR-008 | yes | T011, T013 |
| FR-009 | yes | T012 |
| FR-010 | yes | T014 |
| FR-011 | yes | T002, T010, T011 |
| SC-001 | yes | T006, T008 |
| SC-002 | yes | T012 |
| SC-003 | yes | T014, T015 |

**Constitution alignment**: no conflict.
**Unmapped tasks**: none.
**Metrics**: 11 FR + 3 SC; 15 tasks; coverage 100%; ambiguity 0; duplication 0; critical 0.
**Ruling boundary**: the `@2` metric is out of scope and named in spec Notes, plan Complexity Tracking and tasks.md; consistent.

**Resolution**: F1-F3 fixed in the commit that adds this report.
