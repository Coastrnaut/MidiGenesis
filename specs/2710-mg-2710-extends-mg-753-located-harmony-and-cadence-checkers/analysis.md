# Analysis: MG-2710 (speckit-analyze, 2026-12-22)

| ID | Category | Severity | Location | Summary | Fix |
|----|----------|----------|----------|---------|-----|
| U1 | Underspecification | HIGH | tasks T004 | The performed-song fixture was "export plus offset file, or a committed .mid": two options, neither defined; the MGL compiler never humanises, so no existing input is performed. | Fixed: the test program gets a `write-performed` mode with a fixed onset pattern; the CLI script runs it through RUNNER first; T002 passes RUNNER, SONG and WORK; dependency noted. |
| L1 | Coverage | LOW | tasks T010 | The "seam value unchanged" assertion is weak because the audition is pure and cannot change the registry. | Kept: it guards against a future change that routes closure into the seam metric. |

Coverage: FR-001 T004/T005/T006, FR-002 T004/T005, FR-003 T007-T009, FR-004 T007/T008/T010/T011, FR-005 T010, FR-006
T012 and the not-planned list, FR-007 all, SC-001 T004, SC-002 T007/T010, SC-003 T012. 10/10 covered.
Constitution: Qt-free core (new src/theory file), offline, frozen checker and seam code untouched, no registry or CHART
change; no conflict. Rulings needed (not planned): MG-756's HC count at a boundary; NA-0937's three metrics.
Metrics: 7 FR + 3 SC, 12 tasks, coverage 100%, critical 0, high 1 (fixed). Split: MG-2710a (US1), MG-2710b (US2+US3).
