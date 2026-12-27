# Outside converge: MG-4379

date 2026-12-24
commit fc642405e1
batch batch-01
outcome converged (0)

Entry points: the studio window (src/gui/main.cpp -> `MainWindow::MainWindow` src/gui/mainwindow.cpp:146; damage copied and told before the window
exists :218-222 via `qt::copyDamagedSettings` src/qt/usersettings.cpp:248; damage met later :189-191 -> `tellSettingsDamage` :1484; close :3684);
every send of the studio goes through the network rule `src/qt/netpolicy.cpp:131-133` (lost = Offline, `networkModeLost` :241, text :248-249);
Claude Code from the studio `src/qt/cli_studio_route.cpp:447-467`; paid ways through the budget `src/ai/keys/budget.cpp:514` (text :133-135) and
`src/ai/provider/batch_route.cpp:23`; Provider studio page `src/gui/provider_studio.cpp:261-264` ("Use these limits"), :1257-1278 (Check status);
AI verbs `src/gui/ai_connection.cpp:1232`; Models panel `src/gui/panels.cpp:896-994`; limits read `src/qt/studioprefs.cpp:106-139`, :169, :225, :276.
Command line: `midigenesis_ws studio critique` -> `src/cli_ws/studio_host.cpp:682` `offlineStopsSource(openStudioSettings, ...)` -> netpolicy.cpp:310-316.
Tests: 54 `backlog.mg_4379.*` cases registered from `tests/qt/CMakeLists.txt:1855ff` over tests/qt/test_mg4379_{lost_network_mode,lost_limits,cut_settings_file}.cpp
and tests/gui/test_mg4379_{every_paid_way,lost_settings_window,damaged_settings_file}.cpp; all six programs and all 54 cases tier_gate, Passed.
The window tests start the real MainWindow and press its buttons; the qt tests call the same netpolicy/studioprefs functions the window calls.

| Item | (a) caller from entry point (file:line chain) | (b) gate test (name; labels; result) | (c) promise texts; checked? | Gap |
|------|------|------|------|------|
| FR-001 | netpolicy.cpp:206 `modeLost`, :131-133 refuse; cli_studio_route.cpp:467 hold, :447 text | backlog.mg_4379.lost_mode_counts_as_stored, lost_mode_starts_no_claude, lost_mode_stops_key_check, damaged_text_stops_key_check, damaged_text_is_offline, nonsense_mode_is_offline; tier_gate; Passed | "the stored network mode cannot be read, so it counts as Offline until you choose it again in Models > Network mode"; checked (refusal_names_lost_mode) | no |
| FR-002 | netpolicy.cpp:239-253 (mark; host edit) | lost_mode_counts_as_stored, mode_put_right; Passed | n/a | no |
| FR-003 | studioprefs.cpp:106, :124-130 | lost_limit_sends_nothing, unreadable_version_sends_nothing, zero_stays_no_limit; Passed | n/a | no |
| FR-004 | budget.cpp:514; batch_route.cpp:23; provider_studio.cpp:1257; ai_connection.cpp:1232; provider_factory.cpp:433 (free local goes on) | lost_limit_sends_no_paid_plan, lost_limit_sends_no_paid_check, plan_page_sends_nothing, region_action_sends_nothing, session_sends_nothing, verb_sends_nothing, batch_sends_nothing, free_local_model_goes_on; Passed | "... cannot be read from the settings; check the limits in the Provider studio (Cost and budget) and press "Use these limits"; nothing was sent"; checked | no |
| FR-005 | provider_studio.cpp:264 button, :962-963; studioprefs.cpp:169 | limits_put_right, loss_seen_when_page_is_shown; Passed | "Use these limits"; checked | no |
| FR-006 | studioprefs.cpp:135-139; provider_studio.cpp:318, :1135 | lost_payload_choice_shows, lost_payload_choice_asks, payload_put_right; Passed | "The payload choice cannot be read"; checked | no |
| FR-007 | netpolicy.cpp:133/:249; budget.cpp:133-135; mainwindow.cpp:2190; panels.cpp:994/:1290 | refusal_names_lost_mode, plan_page_/session_/verb_sends_nothing; Passed | texts above, "nothing was sent"; checked | no |
| FR-008 | usersettings.cpp:86-92 copy `.damaged-N`, :248; mainwindow.cpp:218-222 (before the window), :189-191 (running), :3684 (at close -> next start) | copy_is_never_written_over, told_before_anything_is_written, told_while_running, told_at_next_start, closing_keeps_the_damaged_file; Passed | notice texts checked by these cases | no |
| FR-009 | usersettings.cpp:225-232 (left alone without a copy; last resort) | without_copy_nothing_is_written, last_resort_is_strict; Passed | "changes are not kept" checked | no |
| FR-010 | usersettings.cpp (marked lost), studioprefs.cpp:225 retention | everything_lost_after_damage, mode_/limits_/payload_/retention_put_right; Passed | n/a | no |
| FR-011 | same functions for both stores (`openUserSettings`) | text-file and registry rows in test_mg4379_lost_network_mode, test_mg4379_lost_limits, whole_section_gone; Passed | n/a | no (cut/zero bytes are text-file only by nature) |
| FR-012 | studio_host.cpp:682 -> netpolicy.cpp:310-316; factory path does not read the studio settings | cli.studio_critique.local_qwen; tier_gate; Passed; core.studio_critique_local_qwen; Passed | n/a | no |
| FR-013 | studioprefs.cpp:106; netpolicy.cpp:253; mainwindow.cpp:1479 (mark at normal close), settingsLeftAlone in smoke start | new_installation_as_before, never_chosen_stays, old_settings_as_before, close_adds_the_mark, smoke_start_adds_no_record, smoke_start_leaves_file_alone; Passed | 0 new messages checked | no |
| FR-014 | usersettings.cpp text check | cut_at_every_byte, zero_bytes_from_every_byte, cut_file_sends_nothing; Passed | n/a | no |
| FR-015 | usersettings.cpp:52 `.stored`; claude_connect_service.cpp:215 | whole_section_gone, whole_file_gone, record_holds_names_only, undone_connection_leaves_no_record; Passed | n/a | no |
| FR-016 | mainwindow.cpp:3214 -> src/workspace/backup_schedule.cpp:112, :193 | no_backup_deleted; Passed; core.workspace_backup_schedule_standalone; tier_gate; Passed | backup status says it deletes nothing; checked | no |
| SC-001 | as FR-001, both stores | as FR-001; Passed | n/a | no |
| SC-002 | as FR-003/FR-004 | as FR-004; Passed | n/a | no |
| SC-003 | as FR-008 | copy_is_never_written_over, closing_keeps_the_damaged_file; Passed | n/a | no |
| SC-004 | as FR-013 | new_installation_as_before, old_settings_as_before; Passed | n/a | no |
| SC-005 | n/a (process): replaced by plants (T040, lead 2026-12-23); 17 of 17 plants caught (T047), logs C:/GIT/MidiGenesis-tmp/mg4379-work/logs/ (present) | none (not a gate test) | n/a | no |
| SC-006 | as FR-014 | cut_at_every_byte, zero_bytes_from_every_byte; Passed | n/a | no |
| SC-007 | mainwindow.cpp:3684 -> next start :218 | told_at_next_start; Passed | n/a | no |

## Gaps

None. Notes: tasks T041 to T046 are unticked although their tests pass in the gate (bookkeeping for the author/lead, not a code gap); the
backup confirmation itself is MG-4380 (out of scope here).

## Earlier converge (author's, kept)

# Converge: MG-4379 (a lost setting is no permission)

Assessed on the code of 23471445e9. "Case" names the test that shows it (`backlog.mg_4379.<name>`); whether it passed stands beside the tasks
T026 to T028, T040 and T047 in [tasks.md](tasks.md). Short names: settings = src/qt/usersettings.cpp, network = src/qt/netpolicy.cpp, limits =
src/qt/studioprefs.cpp, window = src/gui/mainwindow.cpp, page = src/gui/provider_studio.cpp, models = src/gui/panels.cpp.

## Requirements

| Item | Code | Case | Gap |
|---|---|---|---|
| FR-001 lost is not "never chosen"; lost = Offline for every sender | network:239 (lost), :204 (Offline), :131 and :279 (each request); src/qt/cli_studio_route.cpp:456 (Claude Code) | lost_mode_counts_as_stored, lost_mode_starts_no_claude, lost_mode_stops_key_check, damaged_text_stops_key_check, damaged_text_is_offline | none |
| FR-002 separate mark; a host edit chooses nothing | network:270 (the mark), :241 (mode missing beside it), :267 (host edit) | lost_mode_counts_as_stored, mode_put_right | none |
| FR-003 missing or nonsense limit is lost; unknown version: all three | limits:125-130, :103-108 | lost_limit_sends_nothing, unreadable_version_sends_nothing | none |
| FR-004 no paid request on any way; free ones go on | src/ai/keys/budget.cpp:406, src/ai/provider/batch_route.cpp:23, page:1240 (check), src/gui/ai_connection.cpp:1067 (AI verbs), src/qt/provider_factory.cpp:405 (free ones) | lost_limit_sends_no_paid_plan, lost_limit_sends_no_paid_check, plan_page_, region_action_, session_, verb_, batch_sends_nothing, free_local_model_goes_on | none |
| FR-005 one button or a single limit; other settings confirm nothing | page:1096 (button), limits:165-179 (what is written) | limits_put_right, loss_seen_when_page_is_shown | none |
| FR-006 the payload is shown when the choice is lost | limits:137-139 | lost_payload_choice_shows, lost_payload_choice_asks, payload_put_right | none |
| FR-007 setting, place, "nothing was sent"; no repeat, no other provider | network:246, src/ai/keys/budget.cpp:133, page:1107, models:888 | refusal_names_lost_mode, plan_page_sends_nothing, session_sends_nothing, verb_sends_nothing | none |
| FR-008 copy first; told before the write, as a warning, or at the next start | settings:88 (copy), :268 (order), :117 (not yet told), window:214 (start), :183 and :1334 (open window), :3279 and :3295 (closing) | copy_is_never_written_over, told_before_anything_is_written, told_while_running, told_at_next_start, closing_keeps_the_damaged_file | none |
| FR-009 no copy, no write; last resort strict | settings:142 (temporary file), :133 and :187 (last resort) | without_copy_nothing_is_written, last_resort_is_strict | none |
| FR-010 after damage everything counts as lost until set or confirmed | settings:111, limits:225 (retention) | everything_lost_after_damage, mode_, limits_, payload_, retention_put_right | none |
| FR-011 text file and registry | the same functions for both; settings:194-229 (record in both) | the rows "text file" and "registry" of test_mg4379_lost_network_mode, test_mg4379_lost_limits, whole_section_gone | a zero byte and a cut exist only in a text file |
| FR-012 the command line judges alike and writes nothing | src/cli_ws/studio_host.cpp:677 through network:239 | tests/cli/studio/critique/critique_local_ws_check.cpp:272 (`cli.studio_critique.local_qwen`) | none |
| FR-013 as today for new, host-only and old settings; marks only at a normal close | limits:102, network:250, window:1329-1330 | new_installation_as_before, never_chosen_stays, old_settings_as_before, close_adds_the_mark, smoke_start_adds_no_record | none |
| FR-014 no last line end or a zero byte is damage | settings:69 | cut_at_every_byte, zero_bytes_from_every_byte, cut_file_sends_nothing | none |
| FR-015 record outside the settings, names only, taken back with a connection | settings:194-238, network:268, limits:155, src/qt/claude_connect_service.cpp:133 and :215 | whole_section_gone, whole_file_gone, record_holds_names_only, undone_connection_leaves_no_record | none |
| FR-016 no song backup deleted, and said | settings:240, window:2914, src/workspace/backup_schedule.cpp:112 | no_backup_deleted, `core.workspace_backup_schedule_standalone` | the confirmation is MG-4380 |

## Success criteria

| Item | Shown by | Gap |
|---|---|---|
| SC-001 0 starts and requests with a lost mode | FR-001 cases, both stores | none |
| SC-002 0 paid requests with a lost limit | FR-003 and FR-004 cases | the ways of the window are tested with a text file only |
| SC-003 copies equal byte for byte | copy_is_never_written_over, closing_keeps_the_damaged_file | none |
| SC-004 nothing new for everybody else | FR-013 cases | none |
| SC-005 each row red before | T026 and T040 | open until both logs exist |
| SC-006 each byte cut, each byte zeroed | cut_at_every_byte, zero_bytes_from_every_byte | none |
| SC-007 1 message over two starts | told_at_next_start | none |

## Acceptance scenarios

| Scenario | Case |
|---|---|
| 1.1, 1.2 | lost_mode_starts_no_claude; lost_mode_stops_key_check |
| 1.3, 1.4 | mode_put_right |
| 1.5 | never_chosen_stays |
| 1.6 | cut_at_every_byte, zero_bytes_from_every_byte, whole_section_gone, whole_file_gone, cut_file_sends_nothing |
| 2.1, 2.2, 2.3 | lost_limit_sends_nothing; the same; unreadable_version_sends_nothing |
| 2.4, 2.5, 2.6 | limits_put_right; free_local_model_goes_on; zero_stays_no_limit |
| 2.7 | cut_at_every_byte, zero_bytes_from_every_byte, whole_section_gone, cut_file_sends_nothing |
| 3.1, 3.2 | lost_payload_choice_asks; payload_put_right |
| 4.1, 4.2, 4.3 | told_before_anything_is_written; copy_is_never_written_over; without_copy_nothing_is_written |
| 4.4 | everything_lost_after_damage, retention_put_right |
| 4.5, 4.6, 4.7, 4.8 | told_while_running; told_at_next_start; last_resort_is_strict; no_backup_deleted |
| 5.1, 5.2, 5.3 | new_installation_as_before; never_chosen_stays; old_settings_as_before |

## Known limits

- Without the record (an earlier version that was never closed normally with this one, or the record was removed too) a missing file is a new
  installation.
- The backup settings have no page yet, so after damage song backups are kept until MG-4380.
