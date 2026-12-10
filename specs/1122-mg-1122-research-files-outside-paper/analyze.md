# Specification Analysis Report: MG-1122

Read-only cross-check of spec.md, plan.md and tasks.md (2026-12-10).

| ID | Category | Severity | Location(s) | Summary | Recommendation |
|----|----------|----------|-------------|---------|----------------|
| U1 | Underspecification | MEDIUM | whole feature | Placeholder: row count, readers and effort are unknown until research's second map. | Keep as is; the wording note (FR-006a) adds rows before the gate; split by rule 7 if over 3 h. |
| T1 | Terminology | LOW | Clarifications, T004 | "filtered with `grep -iv holdout`" describes a shell filter; inside the C++ check it means dropping any path whose name contains "holdout" (case-insensitive). | Read it that way at implement time. |
| D1 | Dependency | LOW | Edge Cases | `src/` readers are routed to MG-1113, which may already be recorded when the map lands. | If so, route to a new id (rule 8: no reopen); lead allocates. |

**Coverage Summary**

| Requirement | Has Task? | Task IDs |
|-------------|-----------|----------|
| FR-001 | Yes | T001 |
| FR-002 | Yes | T004 |
| FR-003 | Yes | T005 |
| FR-004 | Yes | T005 |
| FR-005 | Yes | T003, T006 |
| FR-006 | Yes | T002, T008 |
| FR-006a | Yes | T001 |
| FR-007 | Yes | T005, T007 |
| FR-008 | Yes | T004 |
| FR-009 | Yes | T003, T005 |

**Constitution alignment**: no conflicts.

**Unmapped tasks**: none.

**Metrics**: 10 FR, 3 SC, 9 tasks, coverage 100%, ambiguity 1, duplication 0, critical 0.

**Next actions**: no critical issues; implement waits for research's second map.
