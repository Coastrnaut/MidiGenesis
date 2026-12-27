# Research: Every export names the muted parts it writes (MG-4292)

All findings are from reading the code at db4b084728; nothing was run. The rows marked (II) were added on 2026-12-23 after
reader II found them, from the code at integ/gate-1-ready 98f07900c8.

## R1 - The export paths and what each gets

| Path (what the person uses) | Code | Muted part written today | Change |
|---|---|---|---|
| Window: File > Export bundle | src/gui/mainwindow.cpp exportBundleTo (exportBundle at :2030) | yes, unless muted parts are left out | status bar message |
| Window: File > Guided export (the export assistant) | src/gui/export_assistant_dialog.cpp run | yes, unless "Leave out muted tracks" | its status text |
| Window: Export production MIDI | mainwindow.cpp exportProductionMidiTo (:2287) | yes (default options) | status bar message |
| Window: Export MIDI file (planned) | mainwindow.cpp exportPlannedMidiTo (:2300) | yes | status bar message |
| Window: candidate panel export | src/gui/candidate_decisions_panel.cpp exportSelected, orch::exportCandidate (candidate_export.cpp:131) | yes | `CandidateExportResult::mutedParts`, shown in the result text |
| `studio export --format mid/musicxml/package/production` | src/cli/studio/studio_album_export.cpp cmdExport | yes without `--exclude-muted` | `muted_parts` |
| `studio album export` | studio_album_export.cpp cmdAlbumExport, album::exportBundle (composer/album.cpp:1091) | yes | `muted_parts` with the album track id |
| `studio snapshot --out X.mid` | src/cli/studio/studio_commands.cpp cmdSnapshot (:93) | yes | `muted_parts` (format mid only) |
| `midigenesis_ws export --format mid` | src/cli_ws/ws_cli.cpp (:662) | yes | `muted_part:` lines, `muted_parts` with --json |
| MCP `export.midi` | src/mcp/tools/export_tools.cpp exportMidi (:85) | yes | `muted_parts` |
| MCP `export.musicxml` | export_tools.cpp exportMusicXml | yes | `muted_parts` ("the score") |
| MCP `song.export` | src/mcp/tools/song_workspace_tools.cpp exportSong (:183) | yes | `muted_parts` |
| `mgl compile --out` | src/cli/mgl_cli.cpp (:638) | only a locked base track (compiler.cpp:1166 copies it whole, mute included) | `muted_part:` lines |
| `midigenesis_ws album export` (II) | src/cli_ws/ws_cli.cpp cmdAlbum, album::exportBundle | yes | `muted_part:` lines, `muted_parts` with --json, with the album track id |
| `shape --out X.mid` (II) | src/cli/main.cpp cmdShape | yes | `muted_part:` lines |
| `beat-feel`, `harmonize`, `restyle` `--out X.mid` (II, 3 paths) | main.cpp saveAny | yes | `muted_part:` lines |
| `kick-lock --out X.mid` (II) | main.cpp cmdKickLock, saveAny | yes | `muted_part:` lines; with --json `muted_parts` |
| `pipeline --project P --out X.mid` (II) | main.cpp cmdPipeline | yes; without --project the song is new | `muted_part:` lines |
| `song-from-source --out X.mid` (II) | main.cpp cmdSongFromSource; the parts of the source keep their mute (song_from_source.cpp emptyLike) | yes | `muted_part:` lines |
| `av --dir` (II) | main.cpp cmdAv, composition.mid of the package (src/export/visual.cpp) | yes, while its pictures and audio leave the part out | `muted_part:` lines |

Decision: these 22 paths change. Rationale: each writes a muted part with sound and names nothing. Alternative
considered: one central hook in the MIDI writer; rejected because the writer has no output channel and must not change
(FR-006).

## R2 - Paths left as they are

- Library batch export (src/qt/library.cpp:217) and `recipes compose --out` (src/cli/recipes_cli.cpp:215): they write
  songs the generators just made, and no generator sets `Track::muted` (the only writers of the flag are the editors,
  the mixer, project reading and audition helpers; `git grep "\.muted"` in src/generators, src/composer, src/mgl). No
  muted part can be written, so no change and no test.
- `studio song create --out` (src/cli/studio/studio_song.cpp:819): compiles over the draft's current song
  (plan_bridge.cpp:107); a locked muted part is kept only when the brief's plan has a track of that name. Left for a later
  id (lead's choice), named in the report.
- Lanes export (CLI and MCP `export.lanes`): already names muted parts (lane_export.cpp:730, "muted in the song").
- WAV, `.mgproj`, `.json` and archive outputs: the mute flag is kept in the file or decided by the renderer.
- `midigenesis seam-preview` (II): its standard output is byte for byte its report file seam-preview.json, so a line there
  would change a written file (FR-006). Left for a later id.
- `campaign` and staged campaigns (best.mid of each job), `studio album boundaries` and `studio album transition` (short
  excerpts to listen to), `studio lab`, `studio range variants` (test variants of a list of songs) and the experiment records (II): unattended or test output, not an export of the
  person's song. Left for a later id.
- `generate`, `batch`, `preview`, `additive-compare`, the window's generator preview and `pipeline` without `--project`
  (II): new material; no generator sets the mute flag.
- Dragging one part out of the window (part_clip.cpp) (II): the person takes exactly that part.
- The blind listening pair A.mid and B.mid (audition_pair.cpp) (II): a line would tell the two apart.
- The MIDI file inside a portable archive (archive_renders.cpp) (II): it lies beside the project, which keeps the flag.
- `studio metrics --smf-roundtrip` (studio_album_export.cpp:681): builds a MIDI file in memory only, writes nothing.

## R3 - What studio_album_export.cpp does (read in full, 1661 lines)

It registers `studio export`, `studio export verify`, `studio analyze`, `studio metrics` and `studio album
create|add-track|order|check|export|lanes|export-lanes` (:1516-1658). `studio export` (cmdExport :210-508) writes one of
song.mid, song.musicxml, song.wav, song.mgproj, a bundle folder, a production MIDI folder or an archive, plus a manifest
(always), an optional export report and phrase lineage. It prints nothing itself: each command returns JSON. Muted parts:
`--exclude-muted` (mid, musicxml, package, production; refused for the others, :230) takes them out through
`withoutMutedTracks` (:269), refusing `studio.export.all_muted` when nothing is left; only then are they named, as
`muted_track` items of the export report copied into the reply's `notes` (:286-289, :341, :387, :426). Without the
option, the default, nothing names them. `album export` (:1096) writes album::exportBundle's files and a manifest and
returns `track_sources` (id, branch, song revision) with nothing about mutes; `album export-lanes` (:1189) passes
`--exclude-muted` to the lane builder, whose report already marks muted parts.

## R4 - The words

Decision: `mutedPartLines(song, leftOut, optionHint = true, where = "the MIDI files")`; MusicXML-only outputs pass
"the score". The hint is given only by `studio export` (it has `--exclude-muted`); the window, snapshot, ws, MCP and
mgl paths pass `optionHint = false`. With `--exclude-muted` (or the assistant's box) `leftOut = true`. Rationale: one
function keeps every path's words equal (FR-001). Alternative: a second function for scores; rejected as duplicate.

## R5 - Where the lines go in each reply

- Window: appended to the status bar message after the existing remarks, "; " between them (Clarifications).
- `studio` commands: a new top-level `muted_parts` array, only when not empty. It is not added to the declared output
  schemas: that would change the generated command catalog (tests/resources/generated/reference/cli/command-catalog.md),
  and the existing `notes` field is undeclared too. Alternative (declare it and regenerate the catalog) left to the lead.
- `midigenesis_ws export`: `muted_part: <line>` on standard output before the `exported version` line; with `--json`,
  `muted_parts` in the object.
- MCP: `muted_parts` in the structured result, only when not empty; no tool declares an output schema.
- `mgl compile --out`: `muted_part: <line>` on standard output before the `wrote` line.
- `midigenesis_ws album export`: as `midigenesis_ws export`, with `<album track id>: ` in front of each line.
- `shape`, `beat-feel`, `kick-lock`, `harmonize`, `restyle`, `pipeline`, `song-from-source`, `av`: `muted_part: <line>` on
  standard output just before the summary line. `kick-lock --json` prints one JSON object, so it gets `muted_parts`.
  `pipeline --json` prints text lines after its JSON today, so its line stands among them.
- Candidate export: a result member only; the manifest file is unchanged.
- Album: `<album track id>: <line>`, top-level `muted_parts` of the reply, never in `album` (which goes into the
  manifest).

## R6 - Public pages

docs/cli/README.md names `muted_part:` for `export` and `midi-export` (MG-4195); it gains sentences for `studio export`,
`studio snapshot`, `midigenesis_ws export`, `midigenesis_ws album export`, `mgl compile` and one for the commands of
`midigenesis` that write an existing song as MIDI. docs/mcp/README.md (export.midi, export.musicxml,
song.export, lines 871-872 and 1017) gains the field. The window's export page, docs/guides/professional.md (File >
Export production MIDI at :217, File > Export bundle at :365), gains one sentence. No page names this behaviour for those
paths today, so each sentence is new. Each
change is named in the checklist item "Which public page names this behaviour".

## R7 - Tests on the person's way

- Window: MainWindow with the test seams (as tests/gui/test_planned_midi_export.cpp), a song with Pad muted; the three
  exports read `statusBar()->currentMessage()`; the candidate panel as tests/gui/test_candidate_decisions_panel.cpp.
- studio: the in-process host of tests/cli/studio/album_export/studio_album_export_check.cpp (`st::run`), a workspace
  version with Pad muted.
- MCP: `McpWorkspaceFixture` (export.midi, export.musicxml) and the song-workspace harness of
  tests/core_standalone/mcp_authoring_check.cpp (song.export, the person's approval simulated through the service).
- ws and mgl: `midigenesis_ws import` of a hand-made .mgproj then `export`; `mgl compile --base` over a project whose
  muted Pad is locked.
- The other commands of `midigenesis`: the same CMake driver, each command once over a project with PAD muted and once over
  the same project with nothing muted (output, `.mid` bytes). `midigenesis_ws album export`: in process
  (backlog.mg_4292.ws_album_export), because only the studio or its service can mute a part of a song that has a plan.
- Planted faults: one patch per group that removes that group's lines (spec-handover/planted-4292-*.patch).
