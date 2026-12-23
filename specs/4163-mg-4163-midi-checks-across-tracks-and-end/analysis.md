# Analysis: MG-4163 (speckit-analyze, 2026-12-22)

| ID | Category | Severity | Location | Summary | Fix applied |
|----|----------|----------|----------|---------|-------------|
| A1 | Underspecification | HIGH | tasks T006 | the brief text was left open; the length comes from sections whose bars are all given (findings.cpp:560) | T006 uses `{"sections":[{"label":"a","bars":4}]}` |
| A2 | Underspecification | LOW | tasks T007 | the include note was unclear | smf.cpp includes song_open.h for the codes (song_open.h includes smf.h; no cycle) |
| A3 | Coverage | MEDIUM | large_song_path_check.cpp:74-78, 181 | the random songs share channels, so the new warning appears there | the oracle compares only score.duplicate_id and score.overlap; the envelope message is compared with a fresh validateComposition run; errorsOnly skips warnings. No change needed; test kept in the regex |
| A4 | Coverage | LOW | SC-004 | the lists need the combined build | T014 after the build |

Coverage: FR-001 T003-T004; FR-002 T003-T004; FR-003 T005-T006; FR-004 T007, T010-T011; FR-005 T002, T008-T011; FR-006 T010; FR-007 T004, T006; SC-001 T004, T006, T010, T011; SC-002 T004, T006; SC-003 regex; SC-004 T014. 7 FR + 4 SC, 14 tasks, 100%.
Constitution: no conflict. Critical 0.

After reader a44 (2026-12-22): FR-005 T017-T018; FR-006 T017-T018; FR-007 PF-5..PF-7 in T018; SC-005 T018, T020; docs T019. 7 FR + 5 SC, each with a task.
