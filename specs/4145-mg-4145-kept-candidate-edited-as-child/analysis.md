# Specification Analysis Report: MG-4145 (AC-1, AC-2)

| ID | Category | Severity | Location(s) | Summary | Recommendation |
|----|----------|----------|-------------|---------|----------------|
| C1 | Coverage | MEDIUM | spec.md US1 ("it names its parent"), FR-002; tasks T004, T006 | the child's record names its parent, but no task shows the parent where the person looks (tab, `candidates` list) | T004: the tab's tooltip for a child says "child of kept candidate N"; T006: `candidates` text and JSON give the parent of a child |
| U1 | Underspecification | MEDIUM | spec.md FR-009; tasks T005 | keyboard and accessible names have no assertion | T005 asserts the three accessible names and the mnemonics |
| I1 | Inconsistency | LOW | tasks.md T009 "keep with a fresh scope" | the second planted fault is not concrete | T009: plant (b) = the window and the command call `keep` with a scoped proposal made from the song head (no parent scope or locks), so the lock and scope tests must fail |
| D1 | Duplication | LOW | tasks.md T002 | two three-line builders in two files | keep (no shared header for three lines); noted |

## Coverage

| Requirement | Has task? | Task IDs | Notes |
|---|---|---|---|
| FR-001 tab offers Edit as child, window with a copy | yes | T003, T004, T005 | |
| FR-002 Keep as child through the child keep, scope and locks | yes | T003, T005 | |
| FR-003 command | yes | T006, T007 | |
| FR-004 parent and song unchanged | yes | T005, T007 | |
| FR-005 refusals shown | yes | T003, T006, T005, T007 | |
| FR-006 recorded as person.edit | yes | T002, T005, T007 | |
| FR-007 not offered for damaged, legacy, read-only | yes | T004 | test of the damaged and legacy rows: covered by T005 only for read-only? see U2 below |
| FR-008 lock and guard, branch default | yes | T006, T007 | |
| FR-009 keyboard, accessible names | partial | T003, T004 | U1 |
| SC-001 | yes | T005, T007 | |
| SC-002 | yes | T005, T007 | |
| SC-003 | yes | T009 | I1 |
| AC-1 | yes | T003-T007 | C1 for "names it" where the person looks |
| AC-2 | yes | T005, T007 | |

U2 (LOW): FR-007 has no assertion; T005 also checks the button is off on a damaged row (MG-4186's plant helper).

Constitution: no conflict. Unmapped tasks: T001 (coordination), T008 (docs). Metrics: 9 FR + 3 SC + 2 AC; 9 tasks; coverage 100%
(FR-009 partial); ambiguities 0; duplications 1 (LOW); critical 0.

Next: apply C1, U1, U2, I1 to tasks.md, then implement.
