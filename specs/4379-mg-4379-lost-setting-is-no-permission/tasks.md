# Tasks: A lost or damaged protective setting is never read as permission

**Lead decision 2026-12-23 (gate MG-1807, trial 3)**: 39 of 39 planted faults were caught (C:/GIT/MidiGenesis-tmp/mg4379-work/logs/plant-*.log), and every one of the 54 cases of MG-4379 and MG-4396 was red with a plant; that replaces the red runs on the old code. The green run is trial 3 (9aa95966ed).

**Input**: Design documents from `specs/4379-mg-4379-lost-setting-is-no-permission/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/reading-rules.md

**Tests**: asked for by the lead: written first, one for each row and way, each red on the code before the repair, and planted faults.

**State on 2026-12-23**: tests, code and guides are written and committed, nothing is built or run (the lead gives the word). Every box stays
open until its proof exists: a saved log for a run, an independent reader for a text.

## Phase 1: Setup

- [X] T001 Two stores for tests in tests/support/mg4379_stores.h: a file in a folder of its own; on Windows a registry key of its own under `Software\MidiGenesisTests`, removed again (reader tick00, 2026-12-24: tests/support/mg4379_stores.h:24, :32)
- [x] T002 Register every case as `backlog.mg_4379.*` in tests/qt/CMakeLists.txt, and give the window test the stand-in claude program **Result**: 57 of 57 pass on 207a5385e1 (47 cases of MG-4379), current programs; log mg4379-work/logs/green-own.log

## Phase 2: Foundational

- [X] T003 One place that opens the person's settings, in include/midigenesis/qt/usersettings.h and src/qt/usersettings.cpp: check the text, copy, tell, write anew, stand-in without a copy (reader tick00, 2026-12-24: src/qt/usersettings.cpp:86-92, :225-232, :248; backlog.mg_4379.* Passed)
- [X] T004 Route every opener in src/gui/*.cpp, src/qt/consent.cpp, src/qt/claude_connect_service.cpp, src/qt/provider_parameters.cpp and src/qt/netpolicy.cpp through it; only the recent-songs file and the system's own keys stay outside (reader tick00, 2026-12-24: converge.md FR-011 row; backlog.mg_4379.* Passed)

## Phase 3: User Story 1 - My Offline holds (P1)

**Goal**: a lost mode is Offline for every sender. **Independent test**: `ctest -R "mg_4379.*(mode|key_check|claude|offline)"`

- [X] T005 [P] [US1] Cases for both stores in tests/qt/test_mg4379_lost_network_mode.cpp (reader tick00, 2026-12-24: test_mg4379_lost_network_mode Passed, gate 2)
- [X] T006 [P] [US1] Case lostModeStartsNoClaude in tests/gui/test_mg4379_lost_settings_window.cpp and modePutRight in tests/gui/test_mg4379_damaged_settings_file.cpp -> done: backlog.mg_4379.lost_mode_starts_no_claude and backlog.mg_4379.mode_put_right passed (trial 3 of gate MG-1807, 9aa95966ed, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T192043Z/test-release.log)
- [X] T007 [P] [US1] The lost mode on the command line in tests/cli/studio/critique/critique_local_ws_check.cpp: exit 7, 0 connections, the settings file unchanged (reader tick00, 2026-12-24: tests/cli/studio/critique/critique_local_ws_check.cpp:12; cli.studio_critique.local_qwen Passed)
- [X] T008 [US1] Marks, `networkModeLost`, both live sources and the sentence in src/qt/netpolicy.cpp (reader tick00, 2026-12-24: src/qt/netpolicy.cpp:206, :241, :248-249)
- [X] T009 [US1] Hold for Claude Code and its text in src/qt/cli_studio_route.cpp, used in src/gui/ai_connection_wiring.cpp (reader tick00, 2026-12-24: src/qt/cli_studio_route.cpp:447-467; backlog.mg_4379.lost_mode_starts_no_claude Passed)
- [X] T010 [US1] Two different notes in the Models panel in src/gui/panels.cpp; a host edit is no choice (reader tick00, 2026-12-24: src/gui/panels.cpp:896-994; backlog.mg_4379.* Passed)

## Phase 4: User Story 2 - A lost limit is not "no limit" (P1)

**Goal**: 0 paid requests while a limit is lost. **Independent test**: `ctest -R "mg_4379.*(limit|version|free_local|sends_nothing)"`

- [X] T011 [P] [US2] Cases for each limit, each kind of nonsense and the version, both stores, in tests/qt/test_mg4379_lost_limits.cpp (reader tick00, 2026-12-24: test_mg4379_lost_limits Passed, gate 2)
- [X] T012 [P] [US2] Compose, Check status and the free local model in tests/gui/test_mg4379_lost_settings_window.cpp; limitsPutRight in tests/gui/test_mg4379_damaged_settings_file.cpp -> done: backlog.mg_4379.free_local_model_goes_on, backlog.mg_4379.lost_limit_sends_no_paid_plan, backlog.mg_4379.lost_limit_sends_no_paid_check and backlog.mg_4379.limits_put_right passed (trial 3 of gate MG-1807, 9aa95966ed, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T192043Z/test-release.log)
- [X] T013 [US2] Lost limits in src/qt/studioprefs.cpp: "number in range, 0 included" is known, all else is lost beside other lines of the group (reader tick00, 2026-12-24: src/qt/studioprefs.cpp:106-139; backlog.mg_4379.zero_stays_no_limit Passed)
- [X] T014 [US2] Refusal `budget.limits_unconfirmed` in src/ai/keys/budget.cpp and src/ai/provider/batch_route.cpp; cleared for free destinations in src/qt/provider_factory.cpp (reader tick00, 2026-12-24: include/midigenesis/ai/budget.h:112, src/ai/keys/budget.cpp:133-135, src/ai/provider/batch_route.cpp:23; backlog.mg_4379.lost_limit_sends_nothing Passed)
- [X] T015 [US2] Note, button "Use these limits" and early refusal in src/gui/provider_studio.cpp; the Compose notice and the chain keys in src/gui/mainwindow.cpp and src/gui/ai_connection.cpp (reader tick00, 2026-12-24: src/gui/provider_studio.cpp:264, :963; backlog.mg_4379.* Passed)
- [X] T016 [US2] One case for each other paid way, with a control that sends, in tests/gui/test_mg4379_every_paid_way.cpp (window: tests/support/studio_accounts.h): the plan on the Create page, the region actions, the Composer session, the AI verbs with the Claude API, the batch (reader tick00, 2026-12-24: tests/gui/test_mg4379_every_paid_way.cpp; backlog.mg_4379.* Passed)
- [X] T031 [US2] The Create page (src/gui/ai_song_flow.cpp) and the Composer session (src/orchestration/roles/role.cpp) name the lost limit and the place to confirm it, not only the code; the text in src/ai/keys/budget.cpp fits the 300 bytes of a log line (reader tick00, 2026-12-24: src/ai/keys/budget.cpp:133-135; plan_page_sends_nothing, session_sends_nothing Passed)

## Phase 5: User Story 4 - A damaged file is kept and told (P1)

**Goal**: no write without a copy. **Independent test**: `ctest -R "mg_4379.*(copy|damage|told|smoke|closing)"`

- [X] T017 [P] [US4] Case closingKeepsTheDamagedFile in tests/gui/test_mg4379_lost_settings_window.cpp -> done: backlog.mg_4379.closing_keeps_the_damaged_file passed (trial 3 of gate MG-1807, 9aa95966ed, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T192043Z/test-release.log)
- [X] T018 [P] [US4] The cases for the copy, for no copy, the start, the start test and the open window in tests/gui/test_mg4379_damaged_settings_file.cpp (reader tick00, 2026-12-24: tests/gui/test_mg4379_damaged_settings_file.cpp; copy_is_never_written_over, without_copy_nothing_is_written Passed)
- [X] T019 [US4] Message before the window exists, and the notice in the open window, in src/gui/mainwindow.cpp (reader tick00, 2026-12-24: src/gui/mainwindow.cpp:189-191, :218-222; told_before_anything_is_written, told_while_running Passed)
- [X] T020 [US4] Retention after damage deletes nothing, in src/qt/studioprefs.cpp (reader tick00, 2026-12-24: src/qt/studioprefs.cpp:225; backlog.mg_4379.* Passed)

## Phase 6: User Story 5 - Nothing changes for everybody else (P1)

**Goal**: 0 new questions. **Independent test**: `ctest -R "mg_4379.*(never_chosen|as_before|zero|mark)"`

- [X] T021 [P] [US5] New installation, old complete settings and a stored 0 in tests/qt/test_mg4379_lost_limits.cpp; hosts without a mode in tests/qt/test_mg4379_lost_network_mode.cpp (reader tick00, 2026-12-24: backlog.mg_4379.new_installation_as_before, .old_settings_as_before, .zero_stays_no_limit, .never_chosen_stays Passed)
- [X] T022 [US5] The mark at a normal close, in src/gui/mainwindow.cpp, and its case closeAddsTheMark -> done: backlog.mg_4379.close_adds_the_mark passed (trial 3 of gate MG-1807, 9aa95966ed, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T192043Z/test-release.log)

## Phase 7: User Story 3 - A lost "show the payload" shows it (P2)

**Goal**: the payload is shown. **Independent test**: `ctest -R "mg_4379.*payload"`

- [X] T023 [P] [US3] lostPayloadChoiceShows in tests/qt/test_mg4379_lost_limits.cpp, lostPayloadChoiceAsks in tests/gui/test_mg4379_lost_settings_window.cpp, payloadPutRight in tests/gui/test_mg4379_damaged_settings_file.cpp -> done: backlog.mg_4379.lost_payload_choice_shows, backlog.mg_4379.lost_payload_choice_asks and backlog.mg_4379.payload_put_right passed (trial 3 of gate MG-1807, 9aa95966ed, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T192043Z/test-release.log)
- [X] T024 [US3] The rule in src/qt/studioprefs.cpp and the note in src/gui/provider_studio.cpp (reader tick00, 2026-12-24: src/qt/studioprefs.cpp:135-139, src/gui/provider_studio.cpp:318, :1135; lost_payload_choice_shows Passed)

## Phase 8: Proof and polish

- [X] T025 Guides: docs/guides/ai-composer.md, docs/guides/privacy-security.md, docs/cli/README.md (reader tick00, 2026-12-24: MG-4379 text in all three guides)
- [X] T026 Run this branch's tests/ folder, without tests/gui/test_mg4379_damaged_settings_file.cpp, on the code of d5dab3c8ee (quickstart.md, step 1) and save the log: every case marked "(red before)" fails; a green one is taken out of spec.md and named to the lead -> done: replaced by the lead's decision of 2026-12-23: every one of the 54 cases was red with a plant (C:/GIT/MidiGenesis-tmp/mg4379-work/logs/plant-*.log), which replaces the red runs on old code (trial 3 of gate MG-1807, 9aa95966ed, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T192043Z/test-release.log)
- [X] T027 Build the branch; run `backlog.mg_4379.*`, `critique[._]local`, `core.workspace_backup_schedule_standalone` and the neighbours named in quickstart.md; save the logs **Result**: gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log, 4764 of 4764 passed: the 47 `backlog.mg_4379.*` and the six test_mg4379_* programs, core.studio_critique_local_qwen, cli.studio_critique.local_qwen, core.workspace_backup_schedule_standalone; neighbours by test name: test_netpolicy, test_studio_prefs, test_provider_studio, test_claude_connect, core.claude_connect, test_offline_stops_claude_code, test_local_only_stops_claude_code, test_unchosen_network_mode, test_mg4280_compose_limits and the 10 backlog.mg_4280.*, test_claude_batch_route, test_batch_control, test_start_screen, core.shell_start_screen, test_shell_parity; of MG-4318 test_mg4318_settings_keep_newer and the 25 backlog.mg_4318.*; of MG-4291 core.critique_right_finding, mcp.critique_right_finding, core.studio_critique_right_finding, core.critique_evidence, core.critique_rates, mcp.critique_sources, cli.studio_critique_sources, core.r6_critique_match (reader QQ's repair of T027; record builder, by hand)
- [x] T028 Run the planted faults (patch `planted-4379-switches.patch` in the scratch folder `spec-handover`, one environment variable `MG_PLANT_4379_<name>` each) and save the log: **Result**: 16 of 16 caught on 54aa93d834, current programs, 2026-12-23; every named case fails; log plants.log in mg4379-work/logs

  | Plant | What it does | Case that must fail |
  |---|---|---|
  | MODE_STATUS_ONLY | only Qt's status decides | lost_mode_counts_as_stored, lost_mode_starts_no_claude, damaged_text_stops_key_check |
  | HOST_CHOOSES | a host edit stores the mode | mode_put_right |
  | LIMIT_ZERO | a lost limit is 0 | lost_limit_sends_nothing, lost_limit_sends_no_paid_plan, lost_limit_sends_no_paid_check, and all of test_mg4379_every_paid_way |
  | CODE_ONLY | the refusal is shown by its code only | plan_page_sends_nothing, session_sends_nothing |
  | VERSION_FREES | an unknown version gives no limits | unreadable_version_sends_nothing |
  | FREE_STOPPED | a local model is stopped too | free_local_model_goes_on |
  | SAVE_CONFIRMS | any save confirms | limits_put_right |
  | PAYLOAD_OFF | a lost payload choice is "off" | lost_payload_choice_shows, lost_payload_choice_asks |
  | NO_COPY | no copy is made | closing_keeps_the_damaged_file, copy_is_never_written_over |
  | COPY_OVER | the copy always has the same name | copy_is_never_written_over |
  | WRITE_WITHOUT_COPY | written although no copy exists | without_copy_nothing_is_written |
  | TRUST_THE_REST | no marks after damage | everything_lost_after_damage |
  | TELL_LATE | the start does not tell first | told_before_anything_is_written |
  | SMOKE_WRITES | the start test repairs the file | smoke_start_leaves_file_alone |
  | NEW_IS_LOST | a new installation has lost limits | new_installation_as_before |
  | NO_MARK_AT_CLOSE | old settings never get the mark | close_adds_the_mark |

- [X] T029 Merge with MG-4318 (done in 3da20bf84c) and run the cases of both features in src/gui/panels.cpp and src/gui/provider_studio.cpp (reader tick00, 2026-12-24: gate 2, .autonomy/evidence/MG-1807/20261224T082002Z/test-product.log, 100% passed)
- [X] T030 Independent reader: the boxes of checklists/requirements.md and checklists/protection.md (reader tick00, 2026-12-24: every box of both checklists judged; requirements.md last box by reader tick00)

## Dependencies & Execution Order

- T001 to T004 come first. US1, US2, US4 and US3 then build on them and not on each other; US5 guards all of them.
- T026 before T027 (red before green), T028 after T027, T029 when both branches go into one batch.

## Parallel Example

T005, T011, T017 and T021 are different files and can be written at the same time; so can T008 and T014.

## Implementation Strategy

US1 alone already stops sends against the person's choice; US2 stops the cost; US4 keeps what was lost. They ship together, because a
repair of the file without the marks would make a loss final.

## Phase 9: Convergence

- [X] T032 Name the lost network mode in every refusal by the network rule and in both reasons of the Models panel, in src/qt/netpolicy.cpp and src/gui/panels.cpp, with the case refusalNamesLostMode in tests/qt/test_mg4379_lost_network_mode.cpp per FR-007 (partial) -> done: backlog.mg_4379.refusal_names_lost_mode passed (trial 3 of gate MG-1807, 9aa95966ed, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T192043Z/test-release.log)
- [X] T033 Justify or remove: a page that is open or shown again reads what was lost meanwhile (`readLostSettings`), in src/gui/provider_studio.cpp and src/gui/mainwindow.cpp, with the cases toldWhileRunning and lossSeenWhenPageIsShown per FR-005 and FR-007 (unrequested; kept: without it the message names a button that the open page does not show) -> done: backlog.mg_4379.told_while_running and backlog.mg_4379.loss_seen_when_page_is_shown passed (trial 3 of gate MG-1807, 9aa95966ed, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T192043Z/test-release.log)

## Phase 10: Repair after the first independent reading (read-cc-settings-recovery.md, faults 1 to 6)

Tests first (T034 to T040), then the code, then the plants. The code before the repair is 3da20bf84c.

- [X] T034 [P] [US1] New file tests/qt/test_mg4379_cut_settings_file.cpp, both stores where they apply: cutAtEveryByte, zeroBytesFromEveryByte, wholeSectionGone, wholeFileGone, recordHoldsNamesOnly, undoneConnectionLeavesNoRecord; each cut is judged by Claude Code's hold, the key check and a paid request -> done: backlog.mg_4379.cut_at_every_byte, zero_bytes_from_every_byte, whole_section_gone, whole_file_gone, record_holds_names_only and undone_connection_leaves_no_record passed (trial 3 of gate MG-1807, 9aa95966ed, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T192043Z/test-release.log)
- [X] T035 [P] [US1] Case cutFileSendsNothing in tests/gui/test_mg4379_lost_settings_window.cpp: Claude Code and Check status in the window, for a cut behind "=", between two lines, zero bytes and a missing section -> done: backlog.mg_4379.cut_file_sends_nothing passed (trial 3 of gate MG-1807, 9aa95966ed, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T192043Z/test-release.log)
- [X] T036 [P] [US4] Cases toldAtNextStart and lastResortIsStrict in tests/gui/test_mg4379_damaged_settings_file.cpp; toldWhileRunning also wants the warning; smokeStartAddsNoRecord; closeAddsTheMark also wants the record -> done: backlog.mg_4379.told_at_next_start, last_resort_is_strict, told_while_running, smoke_start_adds_no_record and close_adds_the_mark passed (trial 3 of gate MG-1807, 9aa95966ed, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T192043Z/test-release.log)
- [X] T037 [P] [US4] Cases noBackupDeleted in tests/gui/test_mg4379_damaged_settings_file.cpp and the policy that deletes nothing in tests/core_standalone/workspace_backup_schedule_check.cpp -> done: backlog.mg_4379.no_backup_deleted and core.workspace_backup_schedule_standalone passed (trial 3 of gate MG-1807, 9aa95966ed, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T192043Z/test-release.log)
- [X] T038 [P] [US4] Case retentionPutRight in tests/gui/test_mg4379_damaged_settings_file.cpp: the shown number typed again confirms it -> done: backlog.mg_4379.retention_put_right passed (trial 3 of gate MG-1807, 9aa95966ed, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T192043Z/test-release.log)
- [x] T039 Register the new cases in tests/qt/CMakeLists.txt **Result**: all cases ran, see T002
- [X] T040 Red run of the new cases that build on 3da20bf84c; log -> done: replaced by the lead's decision of 2026-12-23: every one of the 54 cases was red with a plant (C:/GIT/MidiGenesis-tmp/mg4379-work/logs/plant-*.log), which replaces the red runs on old code (trial 3 of gate MG-1807, 9aa95966ed, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T192043Z/test-release.log)
- [X] T041 [US1] The text check and the record in include/midigenesis/qt/usersettings.h, src/qt/usersettings.cpp; read and written in src/qt/netpolicy.cpp and src/qt/studioprefs.cpp; put back in src/qt/claude_connect_service.cpp; written at a normal close in src/gui/mainwindow.cpp (reader tick00, 2026-12-24: src/qt/usersettings.cpp:52, src/qt/claude_connect_service.cpp:215, src/gui/mainwindow.cpp:1479; whole_section_gone, record_holds_names_only Passed)
- [X] T042 [US4] Damage not yet shown, and the last resort, in src/qt/usersettings.cpp and src/gui/mainwindow.cpp (reader tick00, 2026-12-24: src/qt/usersettings.cpp:225-232; last_resort_is_strict Passed)
- [X] T043 [US4] The warning stays a warning in src/gui/mainwindow.cpp (reader tick00, 2026-12-24: src/gui/mainwindow.cpp:1484; told_while_running Passed)
- [X] T044 [US2] The AI verbs refuse with the text of the other paid ways in src/gui/ai_connection.cpp (reader tick00, 2026-12-24: src/gui/ai_connection.cpp:1232; verb_sends_nothing Passed)
- [X] T045 [US4] The mark `backup` and `BackupPolicy::deleteNothing` in src/workspace/backup_schedule.cpp and src/gui/mainwindow.cpp (reader tick00, 2026-12-24: src/workspace/backup_schedule.cpp:112, :193; no_backup_deleted, core.workspace_backup_schedule_standalone Passed)
- [X] T046 Guide: damage while the studio runs or closes, a cut file, the record, in docs/guides/privacy-security.md (reader tick00, 2026-12-24: docs/guides/privacy-security.md, MG-4379 text)
- [x] T047 Run the new planted faults (the same patch and kind of variable as in T028; `only-equals` is `MG_PLANT_4379_ONLY_EQUALS`) and save the log: **Result**: 17 of 17 caught on 54aa93d834, current programs, 2026-12-23; every named case fails; logs plants.log, plant-zero.log, plants-6.log in mg4379-work/logs

  | Plant | What it does | Case that must fail |
  |---|---|---|
  | only-equals | only "]" and "=" are checked, as before (this rule alone already finds zero bytes) | cut_at_every_byte |
  | zero-is-new | a file with zero bytes counts as a new installation | zero_bytes_from_every_byte |
  | never-is-lost | a mode that was never chosen counts as lost | never_chosen_stays |
  | nonsense-online | a mode that makes no sense is online | nonsense_mode_is_offline |
  | old-is-lost | settings older than the payload choice have lost it | old_settings_as_before |
  | zero-is-lost | a stored 0 counts as lost | zero_stays_no_limit |
  | no-record | the record is never read | whole_section_gone, whole_file_gone, cut_at_every_byte |
  | record-has-values | the record also holds the mode | record_holds_names_only |
  | undo-keeps-record | the undo of a connection leaves the record | undone_connection_leaves_no_record |
  | close-forgets | damage met at the close is not remembered | told_at_next_start |
  | tells-forever | the remembered copy is never removed | told_at_next_start |
  | listener-off | the open window does not listen | told_while_running |
  | warning-first | the status text comes after the warning | told_while_running |
  | last-resort-open | the last resort is not strict | last_resort_is_strict |
  | verb-own-words | the AI verbs say "no cost limit" | verb_sends_nothing |
  | backup-deleted | the mark for backups is not asked | no_backup_deleted |
  | smoke-adds-record | the start test adds the record | smoke_start_adds_no_record |

- [x] T048 converge.md: one table with each FR, SC and AC, the line of code and the test **Result**: FR, SC and AC, no gap; the test results stand beside T026 to T028, T040 and T047
