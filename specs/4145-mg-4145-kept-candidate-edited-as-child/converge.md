# Outside converge: MG-4145 (a person can edit a kept candidate as a child)

Date: 2026-12-24. Commit: fc642405e1. Batch: batch-04 (outside converge, decision 446 A3, 5b).
Outcome: converged (0 gaps).

Entry points. Studio: studio_shell.cpp:1409 creates the Kept candidates tab (`CandidateFlowPanel`) -> button "Edit as ch&ild..."
src/gui/candidate_flow_panel.cpp:58, clicked :71 -> `editSelectedAsChild` :178 -> `new CandidateEditWindow` :195 ->
"&Keep as child" src/gui/candidate_edit_window.cpp:47, clicked :64 -> keepAsChild (details person.edit/studio :76-78) ->
`CandidateFlow::keepEdit` :80 -> src/orchestration/candidates/candidate_flow.cpp (equal-to-parent refusal :480) ->
CandidateStore::edit (src/generators/candidate_record.cpp). Command line: `midigenesis_ws` dispatch src/cli_ws/ws_cli.cpp:2787
-> `cmdCandidate` :1435 (`export` -> `cmdCandidateExport` :1395) -> lock and guard :1447-1452 -> damaged id :1457-1460 ->
song-file refusal :1461-1465 (`songNotesWhereCandidateChanged` :1367) -> person.edit/command line :1467-1469 -> keepEdit :1471.
All tests below have label tier_gate and Passed in gate 2.

| Item | Caller from entry point | Gate test | User-facing text | Gap |
|---|---|---|---|---|
| FR-001 Edit as child opens a copy window | candidate_flow_panel.cpp:58, :71, :178, :195 | backlog.mg_4145.ac01_studio_child Passed | "Edit as ch&ild...", window title; checked (accessible names/mnemonics in test) | none |
| FR-002 Keep as child via keepEdit, parent scope/locks, non-note changes kept | candidate_edit_window.cpp:64, :80; candidate_record.cpp CandidateStore::edit; first scope track active, keys named :19 | ac01_studio_child, ac02_studio_locks_scope, us1_ac1_second_track_keys_and_clicks Passed; core.candidate_records (keepsEveryChange) Passed | `Not kept (CODE): words.` + Alt+Up/Alt+Down text; checked | none |
| FR-003 candidate edit / export, JSON keys, song-file and non-JSON refusals | ws_cli.cpp:2787 -> :1435/:1395; :1444, :1461-1465, :1485 | ac01_command_line_child, fr003_export_then_edit, fr003_song_file_every_change, fr006_fr008_lock_surface_branch (JSON branch, --note), ac02_command_line_locks_scope (non-JSON) Passed | `kept candidate X as a child of P on B; the song was not changed`; `candidate.not_from_candidate ... candidate export`; checked | none |
| FR-004 parent and song unchanged; refusal keeps nothing | keepEdit on trial store; ws_cli.cpp refusals before :1471 | ac01_studio_child, ac01_command_line_child, ac02_* Passed | "nothing was kept"; checked | none |
| FR-005 refusals show the store's code and words | candidate_edit_window.cpp:82; ws_cli.cpp `refuse` | ac02_studio_locks_scope, ac02_command_line_locks_scope Passed | `error: CODE: words`; checked | none |
| FR-006 recorded as person.edit with surface | candidate_edit_window.cpp:76-78; ws_cli.cpp:1467-1469 | ac01_studio_child (surface studio), fr006_fr008_lock_surface_branch Passed | none | none |
| FR-007 not offered for damaged/legacy/read-only | candidate_flow_panel.cpp:164-165 | ac01_studio_child (damaged row), fr007_not_offered_legacy_read_only Passed | tooltip reason; checked | none |
| FR-008 lock + write guard; --branch main | ws_cli.cpp:1440, :1447-1452 | fr006_fr008_lock_surface_branch (ws.cli.in_use, default main), us2_ac3_damaged_id_and_guard (ws.health.corrupt) Passed | refusal texts; checked | none |
| FR-009 keyboard and accessible names | "&Keep as child" :47, "&Close", "Edit as ch&ild..." | ac01_studio_child (names, mnemonics) Passed | mnemonics; checked | none |
| SC-001 child in 2 of 2 places, parent and song identical | as FR-002/FR-003 | ac01_studio_child, ac01_command_line_child Passed | as above | none |
| SC-002 2 of 2 refuse lock/scope changes | as FR-005 | ac02_studio_locks_scope, ac02_command_line_locks_scope Passed | as above | none |
| SC-003 each scenario on the person's way, planted faults | the ten backlog.mg_4145.* tests | all Passed; planted-fault patches in MidiGenesis-tmp/spec-handover (not re-run here) | n/a | none |

No gaps. Note: tasks T017-T023 are open boxes although their code, docs rows (docs/cli/README.md:3423-3424, :4819-4820) and
tests exist and passed; not ticked here (outside reader).
