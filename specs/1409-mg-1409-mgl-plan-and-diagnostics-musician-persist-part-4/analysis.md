# Specification analysis (speckit-analyze), 2026-12-13

| ID | Category | Severity | Location | Summary | Recommendation |
|----|----------|----------|----------|---------|----------------|
| A1 | Coverage | MEDIUM | FR-003, FR-004, T005 | Old plans in the repository that move by semitones get the new warning; a recorded list of warnings or a test that expects none could change | T005 first lists these plans; each one is named in the code commit, none is loosened |
| A2 | Consistency | LOW | plan, MG-1404 | MG-1404 lets a plan name a scale apart from its key; scale steps then count in that scale | Covered by T003 with the scale of the plan; its case belongs to MG-1404 |

Coverage: FR-001 T001 T002 T003; FR-002 T002 T003; FR-003 T004 T005; FR-004 T007; FR-005 T001 T002 T006. SC-001 T002; SC-002 T007.
Requirements 5, tasks 9, coverage 100%. Constitution: no conflict. Critical issues: 0.
