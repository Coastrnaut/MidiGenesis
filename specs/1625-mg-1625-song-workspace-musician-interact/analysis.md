# Analysis: MG-1625

| ID | Category | Severity | Location | Summary | Fix |
|---|---|---|---|---|---|
| U1 | Underspecification | MEDIUM | spec Edge Cases (song too long to render) vs tasks T003 | The render-limit refusal had no test | T003 now renders with maxSeconds 0.5 and expects audio.too_long with the staged merge unchanged |

Coverage: FR-001..FR-004 T002, T003 (T013 split); FR-005, FR-006 T007-T009 (T014 split); FR-007 T005; FR-008 T011, T012
(T015 split). SC-001 T003; SC-002 T009; SC-003 T005; SC-004 T012; SC-005 T013-T015. Metrics: 8 requirements, 5 success
criteria, 17 tasks, coverage 100%, 0 critical, 0 high, 1 medium (fixed), 0 low.
Constitution: Qt-free core; offline; no provider, spend or metric rows; no new path around locks; library files without
"linked" replay byte-identically; GUI parts split to the studio window slot.
Song kinds: AC-1, AC-2, AC-4 workspace songs (the GUI library also lists classic songs; AC-4 texts apply to both);
AC-3 workspace songs, classic .mgproj once MG-3928 lands.
Already on main: AC-3 behaviour (MG-1559 time locks, tests/arrangement.cmake:83-89, backlog.cap_0192.ac06_time_and_edit_locks,
tests/core_standalone/region_lock_aspects_check.cpp:145); only the AC-3 test is new. AC-1, AC-2 and AC-4 are not on main.
Split: part A (AC-1, AC-3, about 2.5 h) and part B (AC-2, AC-4, about 2 h).
