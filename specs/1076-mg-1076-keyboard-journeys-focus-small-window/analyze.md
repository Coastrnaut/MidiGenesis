# Specification Analysis Report: MG-1076

Run 2026-12-10 over spec.md, plan.md, tasks.md, contracts/ and the constitution.

| ID | Category | Severity | Location(s) | Summary | Recommendation / disposition |
|----|----------|----------|-------------|---------|------------------------------|
| U1 | Underspecification | HIGH | tasks T006 (dialog_closed) | The dialog case named an injected folder provider, which opens no dialog, so FR-004's dialog rule would be untestable | Remediated: T006 uses the MG-1075 unsaved-changes question (a real modal) and Escape |
| C1 | Coverage | MEDIUM | spec Edge Cases (disabled control); tasks T004 | "fails with disabled, never skipped" had no task | Remediated: T004 records a disabled control as a failed step |
| A1 | Ambiguity | LOW | plan Testing | "core.shell_responsive (... if it exists)" | Accept: the test exists (tests/shell.cmake); T002 names it |

**Coverage Summary**

| Requirement | Has task? | Tasks |
|-------------|-----------|-------|
| FR-001 | yes | T004 |
| FR-002 | yes | T004, T005 |
| FR-003 | yes | T006, T007 |
| FR-004 | yes | T006, T008 |
| FR-005 | yes | T002, T003, T009 |
| FR-006 | yes | T004, T005 |
| FR-007 | yes | T010 |
| FR-008 | yes | T011 |
| SC-001 | yes | T004 |
| SC-002 | yes | T006 |
| SC-003 | yes | T009 |
| SC-004 | yes | T010 |

**Constitution alignment**: no issues.

**Unmapped tasks**: T001 (setup), T011 (evidence).

**Metrics**: 8 FR + 4 SC; 11 tasks; coverage 100%; ambiguity 1; duplication 0; critical 0; high 1 (remediated).

**Next actions**: implement after MG-1075 converges in this branch.
