# Analysis: MG-2592 (speckit-analyze, 2026-12-22)

| ID | Category | Severity | Location | Summary | Fix |
|----|----------|----------|----------|---------|-----|
| A1 | Inconsistency | HIGH | spec Clarifications, US3 test, tasks T010/PF-3 | The expected TRANSPOSE result A-C#-E-F# was wrong: the root A is in C major, so MG-620 TRANSPOSE moves diatonically and gives A-C-E-F. The test would have compared against a wrong value. | Fixed: TRANSPOSE A-C-E-F, RELATIVE A-C#-E-F; PF-3 now looks for C instead of C#. |
| A2 | Ambiguity | LOW | tasks T007 | "song-level in_scale_time unchanged and below 0.7 for B's notes" mixed the song-level field with a per-section value. | Fixed: the song-level field is unchanged; the section row carries the section-key share. |

Coverage: FR-001 T004-T006, FR-002 T007-T009, FR-003 T004/T007/T015, FR-004 T010-T013, FR-005 T012-T014, FR-006 T015,
FR-007 all tests planted, SC-001 T004/T007/T010/T012, SC-002 T012/T015. 9/9 covered. Constitution: no conflict
(Qt-free core, additive MGL word with versioning note, offline, no registry or CHART change).
Metrics: 7 FR + 2 SC, 15 tasks, coverage 100%, critical 0, high 1 (fixed). Split proposed: MG-2592a (US1+US2), MG-2592b (US3).
