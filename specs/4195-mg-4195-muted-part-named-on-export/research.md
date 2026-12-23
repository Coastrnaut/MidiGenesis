# Research: MG-4195

## R1 Where to name muted parts

- Decision: a function of the song (`exporter::mutedPartLines(song, leftOut)`) whose lines both CLI commands print as
  `muted_part: ...` on standard output.
- Rationale: AC-2 keeps every written file; the song, not the written file, knows which parts are muted (the MIDI writer
  never sees the flag when the parts are left out). One function keeps the two commands' wording the same.
- Alternatives: a field in SmfExportReport (seen only for files that hold the part, so a left-out part would need a
  second path; also changes the report every caller shows); an item in export_report.json (changes a written file).

## R2 What exists today

- `--exclude-muted` exists on both commands (MG-1529 bundle, MG-1390 midi-export). The bundle lists left-out parts as
  `muted_track` items in export_report.json and counts them in `export_drop: muted_track=N`; midi-export prints
  `excluded=N` and marks `excluded: muted` in stems.json. Neither prints a part's name, and without the option nothing
  is said at all. `midigenesis lanes` (MG-3539) already ends a part line with "muted in the song"; that command is
  not changed.

## R3 Wording

- Decision: "track <n> '<name>' is muted in the song but is in the MIDI files with its <count>, so it plays there
  (--exclude-muted leaves it out)" and "track <n> '<name>' is muted in the song and is left out of the MIDI files
  (<count>)", where <count> is "1 note", "N notes" or "no notes" (a part with no notes has no ", so it plays there"); <n> is the 1-based place in the song; <name> is the
  part's name or its role name.
- Rationale: plain words, the same quoting as the other export lines (`track 2 'GTR'`).

## R4 Other ways to write a muted part (2026-12-23, after the independent reading)

- Decision: `export SONG --out OUT.mid` (src/cli/main.cpp cmdExportPlanned) prints the same lines with the new
  `optionHint` false (no hint to --exclude-muted, which that form refuses).
- Found by searching src/ for the MIDI and score writers (midi::writeSmf, exportBundle, exportProductionMidi,
  exportMidiPlanned, toMusicXml, toTextNotation); read at the call, not run. These write a muted part and name nothing:
  - the Studio window: File export of the bundle, the production MIDI and the planned MIDI (src/gui/mainwindow.cpp:2030,
    :2287, :2300), and the library's batch export (src/qt/library.cpp:217);
  - `midigenesis studio` song export (src/cli/studio/studio_commands.cpp:93, src/cli/studio/studio_song.cpp:819) and the
    workspace CLI (src/cli_ws/ws_cli.cpp:662);
  - MCP: the planned export and the production export (src/mcp/tools/export_tools.cpp:85, :152; the latter has
    exclude_muted) and the song workspace export (src/mcp/tools/song_workspace_tools.cpp:183);
  - MGL compile to MIDI (src/cli/mgl_cli.cpp:638), recipes (src/cli/recipes_cli.cpp:215), candidate export
    (src/orchestration/candidates/candidate_export.cpp:131) and the album bundle (src/composer/album.cpp:1091).
  - Already named: `midigenesis lanes` part lines ("muted in the song", src/export/lane_export.cpp:730); the album export
    of the studio has its own mute handling (src/cli/studio/studio_album_export.cpp), not read in full.
- These are outside AC-1 (which names export and midi-export) and need their own id if the lead wants them named.
