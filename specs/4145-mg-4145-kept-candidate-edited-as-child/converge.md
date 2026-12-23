# Convergence: MG-4145 a kept candidate edited as a child

Run 2026-12-23, second reading, on fix/history-damage at 139e58ac9d. Logs in C:/GIT/MidiGenesis-tmp/spec6-logs/history-damage/: hd-r2-ids.log and hd-r2-ids-restore.log (27 of 27 before and after the planted rounds), hd-plantC..F.log with their .summary files (planted faults, each reverted, then a clean rebuild b-hd-restore.log), hd-r2-areas.log (touched areas). The earlier run of the touched areas, hd-areas.log, was 1,105 passed, 1 skipped (fullsong.fsc_qualify_local), 1 failed under load (gui.zoom_frame_budget, passes alone in hd-zoom.log). Tests are backlog.mg_4145.* unless named.

| Item | Where it is met | Test | Gap |
|---|---|---|---|
| FR-001 Edit as child opens a second roll | src/gui/candidate_flow_panel.cpp:58; src/gui/candidate_edit_window.cpp | ac01_studio_child | none |
| FR-002 Keep as child through the child keep, scope and locks | candidate_edit_window.cpp:65 keepEdit; src/orchestration/candidates/candidate_flow.cpp:394 (its one added rule: an unchanged child, candidate.unchanged, :400) | ac01_studio_child, ac02_studio_locks_scope | none |
| FR-003 `candidate edit` command | src/cli_ws/ws_cli.cpp:1266 cmdCandidate | ac01_command_line_child | none |
| FR-004 parent and song unchanged; a refusal keeps nothing | | ac01 and ac02 (both places), us2_ac3 | none |
| FR-005 refusals show code and words | ws_cli.cpp:1272-1299 | ac02_command_line_locks_scope, ac02_studio_locks_scope | none |
| FR-006 person.edit, surface | candidate_edit_window.cpp:61; cmdCandidate | fr006_fr008_lock_surface_branch | none |
| FR-007 not offered for damaged, legacy, read-only | candidate_flow_panel.cpp | fr007_not_offered_legacy_read_only | none |
| FR-008 lock, write guard, --branch main | cmdCandidate (guard, lock) | fr006_fr008_lock_surface_branch (lock held elsewhere), us2_ac3 (guard) | none |
| FR-009 keyboard and accessible names | candidate_flow_panel.cpp:58 (Edit as ch&ild), candidate_edit_window.cpp:34 | ac01_studio_child (mnemonics, accessible names) | none |
| US1/AC1 child kept in the studio | as FR-001, FR-002 | ac01_studio_child | none |
| US1/AC2 locked or outside scope refused | as FR-002 | ac02_studio_locks_scope | none |
| US1/AC3 not offered | as FR-007 | fr007 | none |
| US2/AC1 child kept on the command line | as FR-003 | ac01_command_line_child | none |
| US2/AC2 locked or outside scope refused | | ac02_command_line_locks_scope | none |
| US2/AC3 unknown id, damaged id, unreadable F, song open elsewhere | | ac02_command_line_locks_scope (unknown id, not JSON), us2_ac3 (damaged id, guard), fr006_fr008 (lock) | none |
| SC-001 2 of 2 places keep a child | | ac01_studio_child, ac01_command_line_child | none |
| SC-002 2 of 2 refuse lock and scope changes | | ac02 in both places | none |
| SC-003 each scenario fails without the child keep or the checks | | planted-4145-no-keepedit (hd-plantD.log: ac01 both places, fr006), planted-4145-no-scope (hd-plantC.log: ac02 both places); the guard part of us2_ac3 fails under planted-4050-history and planted-4050-guard | none |
