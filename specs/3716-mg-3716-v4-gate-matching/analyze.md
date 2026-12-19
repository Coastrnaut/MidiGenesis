# Specification Analysis Report: MG-3716

| ID | Category | Severity | Location(s) | Summary | Recommendation |
|----|----------|----------|-------------|---------|----------------|
| C1 | Coverage | MEDIUM | spec FR-006, tasks T008 | "other gates unchanged" is covered only by re-running the MG-3715 tests (analysis.fault_*, cli.fault_check), not by a new assertion | Accept: those tests pin every other reason; T008 runs them |
| U1 | Underspecification | LOW | spec Assumptions | Same resolution assumed for parent and child; a child at another resolution is not refused | Accept: every chart export uses one resolution; note kept in Assumptions |
| T1 | Terminology | LOW | spec, contract | "child"/"v4" and "parent"/"v1" both used | Accept: report fields are v1/v4, the callable says parent/child; both named in the contract |

**Coverage**

| Requirement | Has task? | Task IDs |
|-------------|-----------|----------|
| FR-001 | yes | T002, T003 |
| FR-002 | yes | T002, T003 |
| FR-003 | yes | T004, T005 |
| FR-004 | yes | T004, T006 |
| FR-005 | yes | T004, T005 |
| FR-006 | yes | T008 |
| FR-007 | yes | T002, T004 (src/analysis, mg_core) |
| SC-001..SC-003 | yes | T001, T003, T005, T007, T008 |
| SC-004..SC-006 | yes | T009, T010 |

Constitution alignment: no issues. Unmapped tasks: none.

Metrics: 7 FR + 6 SC; 10 tasks; coverage 100%; ambiguities 0; duplications 0; critical 0, high 0, medium 1, low 2.

Next: proceed to implement.
