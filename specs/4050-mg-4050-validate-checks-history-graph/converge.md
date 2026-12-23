# Convergence: MG-4050 validate and the write guard check the history graph

Run 2026-12-23, second reading, on fix/history-damage at 139e58ac9d. Logs in C:/GIT/MidiGenesis-tmp/spec6-logs/history-damage/: hd-r2-ids.log and hd-r2-ids-restore.log (27 of 27 before and after the planted rounds), hd-plantC..F.log with their .summary files (planted faults, each reverted, then a clean rebuild b-hd-restore.log), hd-r2-areas.log (touched areas). The earlier run of the touched areas, hd-areas.log, was 1,105 passed, 1 skipped (fullsong.fsc_qualify_local), 1 failed under load (gui.zoom_frame_budget, passes alone in hd-zoom.log). Tests are backlog.mg_4050.* unless named.

| Item | Where it is met | Test | Gap |
|---|---|---|---|
| FR-001 validate runs the history check, exit 5 | src/cli_ws/ws_cli.cpp:584 (cmdValidate), src/workspace/damage_context.cpp:129 historyProblems | ac01_validate_and_health_name_history | none |
| FR-002 health: problems, can save no, exit 5 | ws_cli.cpp:1071 (cmdHealth) | ac01 | none |
| FR-003 write guard, incl. `midigenesis_ws studio` once at opening | ws_cli.cpp:1010-1017 guardFacts, :2505 recheckForWrite (src/cli_ws/write_guard.h); src/cli_ws/studio_host.cpp:174 | ac02_guard_refuses_history_damage, fr003_studio_command | none for the command line; the studio window is open, see below |
| FR-004 first problem, count, ways out | ws_cli.cpp:1026-1035 guardRecheck | ac02, fr003 ("restore a backup into a new folder") | none |
| FR-005 no finding on songs that open and save today | damage_context.cpp:125 (remark set empty) | survey4050-r2.out: 29 of 29 songs (both archives, both .mgproj, all 24 MGL songs, a created song) exit 0, no finding; research.md R1 | none |
| FR-006 read-only commands not blocked | the guard runs only for writes | ac02: info, history, export --revision, export, check-archive exit 0; ac01: validate, health | none |
| FR-007 clean songs unchanged | | ac01 and ac02 (clean song exit 0, written); hd-r2-areas.log | none |
| FR-008 nothing written | | ac02 and fr003: database hash equal | none |
| US1/AC1 validate | as FR-001 | ac01 | none |
| US1/AC2 health | as FR-002 | ac01 | none |
| US1/AC3 no damage: as before | | ac01 | none |
| US2/AC1 write refused | as FR-003, FR-004 | ac02, fr003 | none |
| US2/AC2 info, history, export still work | as FR-006 | ac02 | none |
| US2/AC3 songs that open and save today | as FR-005 | survey4050-r2.out | none |
| SC-001 2 of 2 report, 1 of 1 write stopped | | ac01, ac02 | none |
| SC-002 0 surveyed songs refused or reported | | survey4050-r2.out | none |
| SC-003 database byte-identical | | ac02, fr003 | none |
| SC-004 each scenario fails without the history check | | planted-4050-history (hd-plantD.log: ac01, ac02, fr003), planted-4050-guard (hd-plantE.log), planted-4050-studio-integrity-only (hd-plantC.log: fr003) | none |

Open, not this branch: the studio window's history check. It goes in MG-4049's own check, at the merge (patch
C:/GIT/MidiGenesis-tmp/spec-handover/mg4050-window-history-check.patch against 59120f8df3); until then the window does not
run it. Not this id: `backup`, whole-song export and `restore` say "checked" on a song with a damaged history, and no
way remains to go on with such a song (MG-4347).
