# MG-3917 converge (2026-12-22, slot 5)

Read spec.md, plan.md, tasks.md, contracts/score-marks.md, src/export/package.cpp (scoreMarks :276-316, mark placement
:257-263, tempo words :469-486, controllers item :579-586) and tests/core_standalone/musicxml_expression_marks_check.cpp
(registered backlog.cap_0501.ac02_keep_dynamics_musicxml_export). Constitution: change is in src/export (mg_core, Qt-free);
offline.

| Item | Met by | Result |
|---|---|---|
| FR-001 hairpin per run of CC 11 or CC 7 (one direction, change >= 16, >= one beat) | package.cpp:276-297; test problems() crescendo 1/stop 1 (CC 11 swell), swell case CC 7 rise then fall (cresc 1, dim 1, stop 2, stop before dim) | met |
| FR-002 pedal start/stop from CC 64 on non-percussion parts; open press closed | package.cpp:303-316 (`if (!perc)`, `press == down` skip); test problems() pedal 2/2, open case 1/1, drums item "2 controller events not written" | met |
| FR-003 rit./accel. at the first of two or more successive slower (faster) changes | package.cpp:469-486; test fixture rit. 1 (120,110,100), swell accel. 1, quiet case one change gives no word | met |
| FR-004 controllers item counts only events not written; none when all written | package.cpp:579-586; test lead "1 of 9", drums "2", `all` case no item | met |
| FR-005 each mark at its own position, offset as tempo marks | package.cpp:257-263; test offset 420 on both releases | met |
| FR-006 songs without runs keep their score bytes | test quiet case equals the same song without controllers; musicxml_fidelity_check unchanged and passing | met |
| SC-001 fixture: 1 crescendo, 2 pedal starts, 2 stops, 1 rit. | test problems() | met |
| SC-002 structure check and read-back clean | test problems() checkMusicXmlStructure, readMusicXml, scoreNotation | met |
| SC-003 bytes unchanged | quiet case + fidelity pins | met |
| SC-004 planted `marks-missing` refused | test end; product planted fault (marks not written) failed the test on 2026-12-22 | met |
| US1/AC1-AC6 | as FR-001..FR-004 (AC2 CC 7 falling in the swell case; AC4 drums sustain counted, no pedal) | met |
| US2/AC1-AC2 | quiet case (runs of 10 and 5, 25 in half a beat) | met |
| Edge: rise then fall shares the turning point | swell case | met |
| Edge: press while down gives no second start | code :307 `press == down` | met in code, no test (LOW) |
| Edge: same-tick release then press, stop marks before start marks | ScoreMark order field (stops 0 before starts 1) | met in code, no test (LOW) |
| Edge: CC 7 and CC 11 overlapping give two hairpins | code runs per controller number | met in code, no test (LOW) |
| Edge: events at or after the end of the score are not marks and stay counted | endOfScore cut in scoreMarks | met in code, no test (LOW) |
| Edge: run crossing a bar line | fixture swell 0..960 inside bar 1 only | met in code, no test (LOW) |

Outcome: converged; no FR, SC or acceptance gap. Five LOW edge paths are met in code without their own test case; tasks.md
is unchanged.
