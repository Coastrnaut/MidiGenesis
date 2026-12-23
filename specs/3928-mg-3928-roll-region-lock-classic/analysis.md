# Specification Analysis Report: MG-3928

| ID | Category | Severity | Location(s) | Summary | Recommendation |
|----|----------|----------|-------------|---------|----------------|
| U1 | Underspecification | LOW | spec.md Edge Cases (mixed edit, sounding into, malformed) | The edge cases come from MG-443's rule and are not exercised by their own slot in tasks. | Accept: MG-443's core tests cover them; T009 runs region_lock tests. |
| C1 | Coverage | LOW | spec.md FR-007 | No task names "no menu, shortcut or format change". | Accept: no task touches menus, shortcuts or the file format; T009's region-lock and roll suites guard stored songs. |
| I1 | Inconsistency | LOW | contracts/refusal.md vs FR-002 | The studio wraps the code as pianoroll.apply_failed; FR-002 names pianoroll.region_locked. | Accept: the contract states both (core code, editor wrapper); the message text carries the lock either way. |

**Coverage Summary**

| Requirement | Has task | Tasks | Notes |
|---|---|---|---|
| FR-001 | yes | T002, T005 | core check |
| FR-002 | yes | T002, T005 | message text |
| FR-003 | yes | T002, T005 | copy then commit |
| FR-004 | yes | T005, T006, T009 | allowed cases stored |
| FR-005 | yes | T004, T006 | song folder, CLI code |
| FR-006 | yes | T007 | planted sink |
| FR-007 | partial | T009 | see C1 |
| SC-001 | yes | T005 | |
| SC-002 | yes | T006 | |
| SC-003 | yes | T007 | |
| SC-004 | yes | T009 | |

**Constitution alignment**: no issue (Qt-free core change; locks strengthened; planted variant present; no provider use).

**Unmapped tasks**: T001 (setup, keeps the probe file), T003 (header comment).

**Metrics**: 11 requirements and criteria, 9 tasks, coverage 100% (one partial), 0 ambiguities, 0 duplicates, 0 critical.

## Next actions

No critical or high findings; proceed to /speckit-implement.
