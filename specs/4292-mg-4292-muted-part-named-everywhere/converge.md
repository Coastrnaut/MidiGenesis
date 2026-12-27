# Outside converge: MG-4292
Date: 2026-12-24. Commit: fc642405e1. Batch: batch-03 (outside reader, decision 446, dialogue A, A3; group-brief 5b).
Outcome: converged
Skill result: converged
This replaces the author's earlier converge.md; that one stays in Git history.

Read only, no build or run. Every test named below is registered with label tier_gate and Passed in gate 2.
Tests: `GUI` = test_mg4292_muted_part_window; `STU` = core.mg4292.muted_part_studio; `MCP` = mcp.mg4292.muted_part; `CLI` = cli.mg4292.muted_part;
`WSA` = backlog.mg_4292.ws_album_export; MG-4195 words unchanged: core.mg4195.muted_part, cli.mg4195.muted_part.
The line: `track 2 'Pad' is muted in the song but is in the MIDI files with its 1 note, so it plays there`, built by
exporter::mutedPartLines (src/export/package.cpp:1519-1531).

| Req | Entry point and caller chain (file:line) | Reached | Gate test (labels) | Gate result | User-visible promise | Promise tested by | Gap |
|-----|------|-----|-----|-----|-----|-----|-----|
| FR-001 | all 22 paths below call mutedPartLines (package.cpp:1519) | yes | GUI, STU, MCP, CLI, WSA (tier_gate) | Passed | the line above | each test compares the exact line | - |
| FR-002 | studio File menu: Export bundle (src/gui/mainwindow.cpp:965 → exportBundleTo :2510 → :2588), Export production MIDI (:971 → :2907), Export planned MIDI (:979/:1006 → :2935); File > Guided export (:1009 → src/gui/export_assistant_dialog.cpp:274); candidate panel Export button (src/gui/candidate_decisions_panel.cpp:189 → exportSelected → orchestration/candidates/candidate_export.cpp:184 → panel text :325) | yes | GUI (bundle, production, planned, guided, candidate) | Passed | status bar "...; track 2 'Pad' is muted ..."; Guided planText; panel result text | GUI (endsWith / contains the line) | - |
| FR-003 | `midigenesis_ws studio export` (src/cli/studio/studio_album_export.cpp:1551 → :519-520), `studio snapshot --out` (studio_commands.cpp:219 → :106-107), `midigenesis_ws export` (src/cli_ws/ws_cli.cpp:113 → :791, :804 JSON, :808 text before "exported version" :809); MCP export.midi / export.musicxml (src/mcp/tools/export_tools.cpp:324,370 → :65-66), song.export (song_workspace_tools.cpp:455 → :258-259) | yes | STU, CLI, MCP | Passed | `muted_part: <line>` text; `muted_parts` JSON array; field absent with no mute | CLI (:59-70), STU, MCP (:72-76) | - |
| FR-004 | hint only from studio export (studio_album_export.cpp:519 optionHint true); left-out wording package.cpp:1527 | yes | STU (cases with and without --exclude-muted), GUI (guided, bundle left) | Passed | " (--exclude-muted leaves it out)"; "is left out of the MIDI files (1 note)" | STU (kHint, kLeft :47-48) | - |
| FR-005 | studio export --format musicxml (studio_album_export.cpp:519 "the score"); MCP export.musicxml (export_tools.cpp:65 `where`) | yes | STU, MCP | Passed | "... is in the score with ..." | MCP (:75), STU | - |
| FR-006 | lines go to stdout/JSON/status only; manifests untouched (candidate_export.cpp:184 "not part of the manifest") | yes | CLI (SHA256 muted vs plain :71-72, :100-101, :137), GUI (bytes :123, :138, :151), MCP (sha256/base64 :78), WSA (manifest names no muted part) | Passed | - | - | - |
| FR-007 | every path adds the field only when not empty (e.g. studio_album_export.cpp:520, export_tools.cpp:66) | yes | CLI (plain cases), GUI (plain message), MCP (:76), STU | Passed | - | - | - |
| FR-008 | `studio album export` (studio_album_export.cpp:1654 → :1182-1183); `midigenesis_ws album export` (ws_cli.cpp:142 → :2295, :2305, :2309) | yes | STU (album case :207-230), WSA | Passed | "one: track 2 'BASS' is muted ..." | STU, WSA | - |
| SC-001 | 22 paths: window x3, Guided, candidate panel (FR-002); studio export, snapshot, studio album export, ws export, ws album export (FR-003, FR-008); MCP x3 (FR-003); mgl compile (src/cli/mgl_cli.cpp:1486 → :740); shape, beat-feel, kick-lock, harmonize, restyle, pipeline, song-from-source, av (src/cli/main.cpp:3860,3861,3863,3864,3865,3873,3866,3842 → saveAny :1959/:1969 printMutedParts :1447, kick-lock --json :2206, pipeline :3539, song-from-source :2423, av :1473) | yes | GUI, STU, CLI (song_command for each of the 8, :154-162; mgl part :89-101), MCP, WSA | Passed | exactly one line per path | CLI counts lines (`_n EQUAL 1`), GUI `count(kAny) == 1` | - |
| SC-002 | as FR-006 | yes | CLI, GUI, MCP, WSA | Passed | - | - | - |
| SC-003 | as FR-007 | yes | CLI, GUI, MCP, STU | Passed | - | - | - |
| SC-004 | planted "silent" patches under C:/GIT/MidiGenesis-tmp/spec-handover/ | n/a (process: planted-fault check of the tests, outside the gate) | - | - | - | - | - (no run of the patches is recorded in tasks.md; T006, T013, T016, T019, T026, T030 stay open) |

## Gaps
None. Notes: no task box in tasks.md is ticked yet (T001..T031 open), although the code and the gate tests above exist and passed; the planted-fault
runs (SC-004) are process work not proved by the gate.
