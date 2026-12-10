# Specification Analysis Report: MG-1126

Read-only cross-check of spec.md, plan.md and tasks.md (2026-12-10).

| ID | Category | Severity | Location(s) | Summary | Recommendation |
|----|----------|----------|-------------|---------|----------------|
| I1 | Inconsistency | MEDIUM | T005 ("or 2,898"), Clarification 1 | Rule v2 narrows v1's `tests/**` and `tools/*/data/**` exemptions and adopts a wider document definition, so record 2's total may exceed record 1's 2,898 (for example test `.txt` goldens without a reads.tsv entry). A fixed 2,898 bound would then fail at once. | At implement, take the upper bound from record 2's total (the first v2 record), not 2,898; record the reason in record 2's header. |
| U1 | Underspecification | MEDIUM | FR-002, T007 | The size of the narrowed rules file is unknown: hundreds of test inputs under `tests/` need narrow patterns or reader evidence. | Group by test subfolder with one reason each; reads.tsv decides prose-like files; T009 reports the class changes. |
| D1 | Dependency | LOW | Assumptions | MG-1006's reads.tsv must be current, or prose-like test data falls back to counted or UNKNOWN. | Refresh the read trace before T007. |
| C1 | Coverage | LOW | SC-004 | CI coverage is checked by inspection in T012; no test asserts the registration. | Acceptable; the test is in the Release suite every CI job runs. |

**Coverage Summary**

| Requirement | Has Task? | Task IDs |
|-------------|-----------|----------|
| FR-001 | Yes | T001-T003, T005 |
| FR-002 | Yes | T007 |
| FR-003 | Yes | T009 |
| FR-004 | Yes | T004, T006 |
| FR-005 | Yes | T008 |
| FR-006 | Yes | T011 |
| FR-007 | Yes | T005 |
| FR-008 | Yes | T002 |
| FR-009 | Yes | T005, T010 |

**Constitution alignment**: no conflicts.

**Unmapped tasks**: none.

**Metrics**: 9 FR, 4 SC, 12 tasks, coverage 100%, ambiguity 0, duplication 0, critical 0.

**Next actions**: no critical issues; apply I1 at implement.
