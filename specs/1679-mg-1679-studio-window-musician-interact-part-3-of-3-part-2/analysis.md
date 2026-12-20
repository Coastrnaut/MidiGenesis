# Specification Analysis Report: MG-1679 energy target candidate

| ID | Category | Severity | Location(s) | Summary | Recommendation |
|----|----------|----------|-------------|---------|----------------|
| U1 | Underspecification | MEDIUM | spec FR-002/FR-003, tasks T004 | With one common velocity factor, the section's loudest bar reaches the cap first and stops the factor for the quieter bars. | Accepted: one factor keeps the section's internal dynamics; splits (per note, longest first, skipping notes whose bar is at the cap) then raise the quieter bars. T004 already checks the cap per bar. |
| C1 | Coverage | LOW | spec Edge Cases (drums), tasks | No test case names a drum track. | Drums are an ordinary unlocked track for this transform; no separate case needed. |
| I1 | Inconsistency | LOW | spec FR-005 "panel", Clarifications "box" | FR-005 was updated to "Energy candidate box"; US1 text still says "The panel shows". | Wording only; the box sits beside the panel. |

**Coverage**

| Requirement | Has task? | Tasks |
|-------------|-----------|-------|
| FR-001 | yes | T004, T005 |
| FR-002 | yes | T004, T005 |
| FR-003 | yes | T004, T005 |
| FR-004 | yes | T004, T009 |
| FR-005 | yes | T006 |
| FR-006 | yes | T006, T008 |
| FR-007 | yes | T006, T008 |
| FR-008 | yes | T004, T009 |
| SC-003 | yes | T010, T011 |

**Constitution alignment**: Qt-free core kept (T002-T004 in arrange); locks checked with the shared rule; offline. No issues.

**Metrics**: 8 FR + 1 buildable SC, 11 tasks, coverage 100%, ambiguities 0, duplications 0, critical 0, high 0.

**Next actions**: proceed to /speckit-implement.
