# Analysis: MG-2370 (speckit-analyze, 2026-12-22)

| ID | Category | Severity | Location | Summary | Fix |
|----|----------|----------|----------|---------|-----|
| U1 | Underspecification | MEDIUM | tasks T003 | "chorus = verse + 5 note for note" holds only when both sections tile the theme the same way and no harmony following moves notes; the fixture shape was not fixed. | Fixed: C major 4/4, two 2-bar sections, an 8-quarter 2-bar theme, no FOLLOW HARMONY. |
| C1 | Coverage | LOW | spec US1 s1 | The transform list was checked against the MGL coverage table (transpose, invert, retrograde, augment, diminish, fragment, diatonic); it matches. | None. |

Coverage: FR-001 T003-T008, FR-002 T003/T011, FR-003 T009/T010, FR-004 T010, FR-005 T011; SC-001 T003, SC-002 T010.
7/7 covered. Constitution: mg_core Qt-free, offline, stored plans and proposals unchanged, no metric or registry change.
No research ruling needed. Metrics: 5 FR + 2 SC, 11 tasks, coverage 100%, critical 0, high 0.
