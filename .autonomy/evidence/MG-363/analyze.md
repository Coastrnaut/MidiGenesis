# /speckit-analyze MG-363 (2026-11-30)

| ID | Category | Severity | Location | Summary | Recommendation |
|----|----------|----------|----------|---------|----------------|
| F1 | Style | LOW | spec.md FR-011/FR-012 | FR-012 precedes FR-011 in the list. | Cosmetic; left as is (IDs are stable references). |
| F2 | Coverage | LOW | tasks.md | FR-012 (on-disk database) maps to T009 only; acceptable. | None. |

Coverage: FR-001 T003,T007; FR-002 T007; FR-003 T003,T006; FR-004 T006; FR-005 T007; FR-006 T010,T011; FR-007 T008,T010; FR-008 T008,T010; FR-009 T003; FR-010 T006; FR-011 T007; FR-012 T009; SC-001 T008,T009; SC-002 T003; SC-003 T011; SC-004 T008.

Constitution alignment: none (core Qt-free; SQLite test lives in the Qt adapter test set; privacy of records).

Metrics: 12 requirements, 4 success criteria, 13 tasks, coverage 100%, ambiguity 0, duplication 0, critical 0.
