# Analysis: MG-1034 (spec, plan, tasks)

| ID | Category | Severity | Location | Summary | Disposition |
|----|----------|----------|----------|---------|-------------|
| D1 | Dependency | MEDIUM | tasks prerequisite | Conversion edits the registration lines MG-1033 just changed (same branch); doing them before the MG-1033 moves would conflict | Accepted: tasks run after MG-1033 T006-T010 |
| U1 | Underspecification | LOW | spec Edge Cases (single case) | Selecting one case now also runs the reset test (fixture setup), so a by-name run lists one extra test | Accepted and stated in the edge cases; the reset is quick and only empties test-temp |
| C1 | Coverage | LOW | FR-003 renamed case | A renamed case shows as one MISSING and one extra; the contract reports both lines | Accepted (no separate RENAMED message) |
| I1 | Inconsistency | LOW | contract vs spec Q2 | Contract does not restate ENVIRONMENT order | Accepted; helper order is TEMP/TMP/TMPDIR first, then the case's own entries (Q2) |
| N1 | Non-functional | LOW | core-only preset | Families with Qt-only cases would have a different count per preset | None of the 17 cases is Qt-only; the multikey redaction test (Qt) stays outside the family |

Coverage: FR-001 T003; FR-002 T005-T007; FR-003 T002/T004/T008; FR-004 T003/T008; FR-005 T002/T003; FR-006 T002/T009;
FR-007 T005/T006; FR-008 T010. SC-001 T007; SC-002 T008; SC-003 T009; SC-004 T008/T009.

Constitution: no conflict. Metrics: 8 FR, 4 SC, 10 tasks, coverage 100%, critical 0.
