# Converge MG-4341
Date: 2026-12-24 · Commit: fc642405e1 · Batch: batch-05 (outside converge, decision 446, dialogue A, A3; 5b)
Outcome: converged
Reader: outside converge reader, batch 05

Paths are under `src/` unless named otherwise. Every test named below is registered (`tests/private_marks.cmake`) with the labels
`private,tier_gate` and Passed in `.autonomy/evidence/MG-1807/20261224T082002Z/test-product.log`; none is in the gate's skip list.
Command-line chain: `midigenesis_ws studio ...` → `cli_ws/ws_cli.cpp:2752` `studio::run` → `cli/studio/studio_commands.cpp:252`
`addPrivateCommands` → `cli/studio/studio_private.cpp:188-212`.

| ID | Entry-point caller (file:line chain) | Gate test (labels, result) | User-facing promise text (checked by) | Gap |
|----|----|----|----|----|
| FR-001 | Studio Edit > Private parts... `gui/mainwindow.cpp:1161-1166` → `PrivateMarksDialog` (`gui/private_marks_panel.cpp`); track list offers it for the chosen track | `private.window.marks` (private,tier_gate, Passed; mouse and keyboard) | status tip "Mark tracks, bars, sections or the whole song as private: AI features and connected assistants then don't get this song" (`private.window.marks`) | - |
| FR-002 | track list `gui/track_manager_panel.cpp:161-169`; section list `gui/section_edit_panel.cpp:182-187`, `gui/editors.cpp:57-59`; note view `gui/pianoroll_raster.cpp:642-648`, accessible names `gui/pianoroll_accessible.cpp:162`, :205-215 | `private.window.marks` (private,tier_gate, Passed) | the word "private" / ", private" in track, section and note texts (`private.window.marks`) | - |
| FR-003 | dialog Remove `gui/private_marks_panel.cpp:75`, question :199 (preset keeps the mark) | `private.window.marks` (private,tier_gate, Passed) | "Remove this private mark?" with what becomes visible (`private.window.marks`) | - |
| FR-004 | dialog Set → notice `workspace/private_present.cpp:155` `earlierSends`, :185-189 | `private.window.marks`, `private.window.sent_before` (private,tier_gate, Passed) | "AI features and connected assistants of MidiGenesis no longer get this part. ... The file isn't encrypted ... What was sent earlier can't be called back."; "No earlier send of this song is recorded." (`private.window.sent_before`) | - |
| FR-005 | `PrivateLine` at each AI place: `gui/ai_verb_panel.cpp:152`, `gui/brief_editor.cpp:379`, `gui/brief_panel.cpp:137`, `gui/context_action_dialog.cpp:135`, `gui/revision_request_panel.cpp:120`, `gui/composer_session.cpp:1656`, New song wizard `gui/mainwindow.cpp:2147` → `gui/panels.cpp:150`; text `ai/consent/private_gate.cpp:44` | `private.window.line` (private,tier_gate, Passed; every place) | "No part of this song is marked private." or the refusal reason (`private.window.line`) | - |
| FR-006 | `private list`/`add`/`remove`/`settle` `cli/studio/studio_private.cpp:192-212` (`cmdList` :62, `cmdAdd` :93, `cmdRemove` :134, `cmdSettle` :150); actor recorded `cli/studio/studio_private.cpp:65` (`Actor::cli`, `detectedCliDriver`) | `private.cli.person` (private,tier_gate, Passed) | refusal without the word: "... Give --confirm-visible-to-ai if you want that; nothing was changed" (`private.cli.person`) | - |
| FR-007 | `cli/studio/studio_private.cpp:65` → `workspace/private_present.cpp:255-261` | `private.cli.assistant` (private,tier_gate, Passed) | "an assistant's session can't remove or settle a private mark; do it yourself" (`private.cli.assistant`) | - |
| FR-008 | action lists `shell/levels.cpp:102`, :120; palette `shell/palette.cpp:300`; `resources/ux/ia-catalogue.json`; generated `tests/resources/generated/reference/cli/command-catalog.md`, `cli-reference.md`, `parity-report.md`, `studio-action-audit.*`, `interfaces/interface-index.json`, `engineering/rounds/round3/ux/inventory.md` all name the commands or `actionPrivateParts` | `governance.interface_index`, `governance.r6_cli_reference_complete`, `governance.ia_catalogue`, `ux.inventory_drift`, `governance.r6_studio_action_audit` (tier_gate, Passed) | - | - |
| SC-001 | as FR-001 | `private.window.marks` (private,tier_gate, Passed) | - | - |
| SC-002 | as FR-005 | `private.window.line` (private,tier_gate, Passed) | - | - |
| SC-003 | planted fault patches of MG-4303 (window, command line); each names its test | `private.window.*`, `private.cli.*` (private,tier_gate, Passed on the real code) | - | - |
| SC-004 | as FR-008 | the list checks of FR-008 (tier_gate, Passed) | - | - |

## Gaps
None
