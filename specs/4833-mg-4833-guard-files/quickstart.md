# Quickstart: check MG-4833

Configure once (new source and test files), then build `mg_core_tests`, `mg_budget_journal_check`, `mg_qt_tests` and `mg_studio_tests`.
Run offscreen with a time limit:

```text
ctest --preset agent-ninja-release -j 8 --timeout 900 -R "^(core\.guard_file|core\.factory_.*|core\.budget_journal.*|core\.api_verb_route|backlog\.cap_0078\..*|cli\.factory.*|test_claude_cli_.*|test_mg4793_unreadable_cli_route|test_send_rights|test_verb_reply_kept|test_mg4048_verb_reply_refused|test_mg4314_never_cut_studio|test_factory_ask|test_api_verb_route)$"
```

Expected: all pass. No provider is contacted; every file lies in a temporary folder of the test.

## Plants (each alone, then taken back)

| Plant | Change | Must be red |
|---|---|---|
| F1 | a cap that does not read is no cap (today) | `core.factory_drills`, row 1 |
| F2 | a missing record costs nothing (today) | `core.factory_drills`, "its cost counts at the worst case" |
| F3 | a lost record does not stop the start (today) | `core.factory_drills`, rows 2 and 3 |
| F4 | an unknown safety stop is none (today) | `core.factory_drills`, row 4 |
| F5 | any release file releases the batch (today) | `core.factory_drills`, row 5 |
| F6 | a missing file is always a first start | `core.guard_file` |
| G1 | no other record is asked for the settings (today) | `goneWithEarlierRecords` |
| G2 | the first press already acts | `startWithNewSettings` |
| G3 | a cost record that is gone starts at 0 (today) | `core.api_verb_route`, `costRecordCase` ("case cost_record") |
| G4 | the new cost record forgets the earlier calls | `core.api_verb_route` |
| G5 | damaged lines count only as reservations (today) | `core.budget_journal_faults` |
| G6, G7, G8 | this song's, the other songs', the shared cost record is left out of the look | `core.api_verb_route` |
| G9 | the start lines of `events.log` are not read (today) | `core.factory_drills`, "a song without its folder" |
| G14 | a damaged start line is passed over (today) | `core.factory_drills`, the cases "attempt lost", "song lost" |
| G10 | every damaged line without its end counts as never sent | `core.budget_journal_faults` |
| G11 | a damaged first line hides the others | `core.api_verb_route` |
| G12 | the question doesn't say what no longer counts | `core.api_verb_route` |
| G15 | a missing request file ends the plan (today) | `core.factory_drills`, "a song without its folder" |
| G16 | a cost that doesn't read is no fault (today) | `core.factory_drills`, "cost as text", "cost as a word", "cost below 0" |
| G17 | the calls that a cost record lost are not missed (today) | `core.api_verb_route`, "cost_record_lost_amounts" |
| G18 | a missing `events.log` is a first start (today) | `core.factory_drills`, "a lost events.log" |
| G19 | a rerun goes on while a start line names no song (today) | `core.factory_drills`, "no rerun while a send names no song" |
| G20 | a start line beyond the known songs costs nothing (today) | `core.factory_drills`, "the unnamed send counts" |
| G21 | a closed song folder costs nothing (today) | `core.factory_drills`, "a closed song folder" (skipped where the folder stays open) |
| G22 | a new log hides that the earlier one is lost | `core.factory_drills`, "no song without a folder is sent" |
| G23 | a rerun of a lost record asks only for the safety stop | `core.factory_drills`, "no rerun of a lost record, also approved" |
| G24 | a record below the last decision is whole | `core.api_verb_route`, `lost_copy_from_before_decision`, `lost_opening` |
| G25 | a second loss forgets the calls after the decision | `core.api_verb_route`, `lost_after_decision` |
| G26 | an open call is compared by its reservation alone | `core.api_verb_route`, `lost_same_reservation` |
| G27 | a new cost record is written in place | `core.api_verb_route`, `lost_first_write` |
| G28 | a lost plan names no file (today) | `core.factory_drills`, "the lost plan is named" |
| G29 | without its decisions a cost record is asked about, with an amount | `core.api_verb_route`, `lost_decisions` |
| G30 | a call settles another call's booking with the same reservation name (today) | `core.api_verb_route`, `lost_while_sending` |
| G31 | the folder of an attempt is no sign of a lost plan | `core.factory_drills`, "by the folder of an attempt alone" |
| G32 | an unreadable list of a song with its own cost record makes the shared record a lost one | `core.api_verb_route`, `damaged_record` |
| G33 | an unreadable list never makes the shared record a lost one | `core.api_verb_route`, `shared_lost_by_list` |
| G34 | the program goes on although the decision could not be recorded | `core.api_verb_route`, `lost_decision_unsaved` |
| G35 | an unreadable cost record is deleted, not kept | `core.api_verb_route`, `cost_record` cases, ".unreadable-1" |
| G36 | the needs-a-person list leaves out the lost records | `core.factory_drills`, "the needs-a-person list names it" |
| G37 | the needs-a-person list leaves out the unreadable release | `core.factory_drills`, "the needs-a-person list names the release" |
| G38 | one look decides that a record is lost, also while a runner writes it | `core.factory_drills`, "a record that is just being written is not lost: found in 0 of 20 tries" |
| G39 | a second start asks about lost records while a runner is alive | `core.factory_drills`, "a second start is refused as one too many" |
| G13 | new settings drop the lines about a proof run | `newSettingsKeepTheProofLines` |

Messages and codes: [contracts/guard-file.md](contracts/guard-file.md). States and decisions: [data-model.md](data-model.md).
