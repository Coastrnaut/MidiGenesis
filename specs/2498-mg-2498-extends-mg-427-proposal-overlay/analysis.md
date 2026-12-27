# Specification Analysis Report: MG-2498

| ID | Category | Severity | Location(s) | Summary | Recommendation |
|----|----------|----------|-------------|---------|----------------|
| W1 | Inconsistency | LOW | spec.md FR-006 order vs contract | The spec lists refusals without an order; the contract orders them. | Contract order is binding (person, undecided, empty, revalidate, then bridge/service); no spec change needed. |
| W2 | Coverage | LOW | spec.md Edge Cases "accepted part breaks a lock" | T007 has no lock case. | Covered by `checkNotePatch` (MG-362 lock check) and the service; add a lock case if the fixture allows, otherwise record the limit. |

**Coverage**: FR-001 T003, T007; FR-002/FR-003 T004, T007; FR-004/FR-005 T005, T007; FR-006 T005, T006, T007; FR-007 T007
(candidate unchanged); FR-008 by construction. SC-001..SC-004 T007.

**Constitution alignment**: no issue. **Metrics**: 8 FR + 4 SC; 9 tasks; coverage 100%; critical 0.

**Next actions**: implement.
