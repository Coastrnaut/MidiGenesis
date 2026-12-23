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
