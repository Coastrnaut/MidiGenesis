# Converge: MG-4292 (written, not built)

Assessed at the branch tip after T001-T022 were written (commit dcb400cb54). Nothing has been compiled or run; every
"met" below means "written to meet it", to be confirmed by the integration builder's log (task boxes stay open).

| Item | Met by (file:line or test) | Gap |
|---|---|---|
| FR-001 the MG-4195 words on every changed path | src/export/package.cpp:1386 (one function); callers below | none in code; untested until built |
| FR-001, II paths | src/cli_ws/ws_cli.cpp cmdAlbum export; src/cli/main.cpp printMutedParts, called by cmdAv, cmdShape, saveAny, cmdSongFromSource, cmdPipeline; cmdKickLock `muted_parts` | none in code; untested until built |
| FR-002 window: in the message itself | src/gui/mainwindow.cpp:2056 (bundle), :2293 (production), :2321 (planned); candidate_decisions_panel.cpp:324 | **Guided export (export_assistant_dialog.cpp run) names nothing: F1** |
| FR-003 text `muted_part:` / JSON `muted_parts`, absent when empty | ws_cli.cpp:670; mgl_cli.cpp:657; studio_album_export.cpp:507, :1157; studio_commands.cpp:102; export_tools.cpp:61; song_workspace_tools.cpp:197 | none |
| FR-004 hint only where the option exists | studio_album_export.cpp:507 (optionHint true); every other caller passes false | none |
| FR-005 "the score" for a score alone | studio_album_export.cpp:507 (musicxml); export_tools.cpp exportMusicXml | none |
| FR-006 files and manifests unchanged | no writer touched; candidate result member only (candidate_export.cpp:183); album lines after the manifest (studio_album_export.cpp:1157) | none |
| FR-007 no muted part, no change | every caller adds only when the list is not empty | none |
| FR-008 album with the track id | studio_album_export.cpp:1157 | none |
| US1 AC1, AC3, AC4 | test_mg4292_muted_part_window (bundle, production, planned, candidate) | built later |
| US1 AC2 ("Leave out muted tracks") | exportBundleTo with excludeMuted is tested, but the box lives in Guided export, which has its own status text | **F1** |
| US1 AC5, US2 AC5, SC-004 planted faults | spec-handover/planted-4292-window-silent.patch, -commands-silent, -mcp-silent, -mgl-silent (all `git apply --check` clean) | window patch to be extended with F1 |
| US2 AC1-AC3 | core.mg4292.muted_part_studio; cli.mg4292.muted_part (ws part) | built later |
| US3 AC1-AC3 | mcp.mg4292.muted_part | built later |
| US2 AC4 `midigenesis_ws album export` | backlog.mg_4292.ws_album_export (planted-4292-ws-album-silent) | built later |
| US4 AC1 | cli.mg4292.muted_part (mgl part) | built later |
| US4 AC2, AC3 | cli.mg4292.muted_part (song part; planted-4292-song-commands-silent) | built later |
| Edge: every part with music muted and left out | refused before any line: `studio.export.all_muted`, `bundle.all_muted` (MG-1529's tests) | none |
| SC-001 one line per path | the five tests above | F1 for Guided export |
| SC-002 bytes | window (3 paths), studio song.mid and snapshot, ws, MCP sha256/base64, mgl out.mid | none |
| SC-003 unmuted gives no field or line | each test's plain case | none |
| Edge: split planned export | test_mg4292_muted_part_window planned() | none |
| Edge: dry run | core.mg4292.muted_part_studio (--dry-run case) | none |
| Constitution II (mg_core Qt-free) | the only mg_core change is package.cpp/h and candidate_export.cpp/h, no Qt | none |
| Public pages (checklist CHK004) | docs/cli/README.md (studio export, ws export, mgl compile --base), docs/mcp/README.md, docs/guides/professional.md | none |

F1 (missing, HIGH, US1/AC2; written in T024-T026, commits 0df7948843 and 76105b2ff0, not built): Guided export (File > Guided export, the window where "Leave out muted tracks" is) writes
muted parts into its MIDI files without the box and shows its result in its own status text, which names no muted part.
Appended as T024-T026.

The `mgl` part of cli.mg4292.muted_part named the engine `pad_sustain`, which no catalogue has, so it could not pass; it
names `pad_voice_led` since 2026-12-23 (T031).
