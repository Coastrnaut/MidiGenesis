# MG-495 /speckit-analyze report (2026-11-30)

| ID | Category | Severity | Location | Summary | Recommendation |
|---|---|---|---|---|---|
| I1 | Inconsistency | MEDIUM | spec.md US2 vs Clarifications | US2 says a blanket phrase may be "explicitly negated as a non-claim in the review's forbidden-claims list"; Clarification restricts the exemption to the `## Forbidden claims` section or source ID + attribution | Clarification is authoritative; checker follows it (no spec edit needed; noted) |
| U1 | Underspecification | LOW | data-model.md | Phrase list not enumerated in data model | Enumerated in checker; documented in review `## Forbidden claims` |
| C1 | Coverage | LOW | checklist CHK014/CHK016 | API key header disclosure and personal-data exclusion were gaps | Covered by T006 (header statement) and T002/T005 (e-mail, profile path, key-shaped text) |

Coverage: FR-001 T006; FR-002 T006,T005; FR-003 T005,T006,T007; FR-004 T007; FR-005 T007,T008,T009; FR-006 T002,T005;
FR-007 T002,T003; FR-008 T001. SC-001..SC-004 -> T005/T008/T002/T001. Requirements 8 FR + 4 SC; tasks 10; coverage 100%.
Constitution issues: none (no code change, offline, honest claims). Critical 0, High 0.
