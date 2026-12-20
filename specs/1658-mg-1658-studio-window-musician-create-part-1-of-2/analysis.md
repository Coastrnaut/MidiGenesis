# Specification Analysis Report: MG-1658 audio level per bar

| ID | Category | Severity | Location(s) | Summary | Recommendation |
|----|----------|----------|-------------|---------|----------------|
| U1 | Underspecification | MEDIUM | spec Edge Cases (failed render), tasks T004/T008 | The failed-render text is implemented (T004) but no test slot exercises it. | Add a failing stand-in render to `refusesWithoutSoundFont` (applied in T008's scope). |
| A1 | Ambiguity | LOW | spec Clarifications ("Rendering...") | The render is synchronous in the studio; "Rendering..." is shown before it starts. | Wording only. |
| C1 | Coverage | LOW | spec FR-007 | Accessible names are set in T006 but only the list is checked by a test. | Acceptable: the studio-wide accessibility audits cover names. |

**Coverage**

| Requirement | Has task? | Tasks |
|-------------|-----------|-------|
| FR-001 | yes | T003, T005 |
| FR-002 | yes | T004, T008 |
| FR-003 | yes | T004, T005, T006 |
| FR-004 | yes | T007, T008 |
| FR-005 | yes | T006, T008 |
| FR-006 | yes | T006 (no tension curve exists) |
| FR-007 | yes | T006, T008 |
| SC-003 | yes | T009, T010 |

**Constitution alignment**: Qt-free measurement in export; offline; no download. No issues.

**Metrics**: 7 FR + 1 buildable SC, 10 tasks, coverage 100%, ambiguities 1 (low), duplications 0, critical 0, high 0.

**Next actions**: proceed to /speckit-implement (U1 applied in the test).
