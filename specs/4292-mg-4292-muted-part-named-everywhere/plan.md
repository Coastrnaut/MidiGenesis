# Implementation Plan: Every export names the muted parts it writes

**Branch**: `fix/mg-4292-muted-everywhere` | **Date**: 2026-12-23 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4292-mg-4292-muted-part-named-everywhere/spec.md`

## Summary

MG-4195's `exporter::mutedPartLines` gives the words; this id calls it from every other export that writes MIDI or a
score: the studio window (status bar), the candidate panel, `studio export`, `studio snapshot --out`, `studio album
export`, `midigenesis_ws export`, the MCP tools `export.midi`, `export.musicxml` and `song.export`, and `mgl compile
--out`. The function gains one argument for where the part is ("the MIDI files" by default, "the score" for a score
alone); its MG-4195 callers stay as they are. After reader II (2026-12-23) `midigenesis_ws album export` and the commands of `midigenesis` that write an existing song as
MIDI (`shape`, `beat-feel`, `kick-lock`, `harmonize`, `restyle`, `pipeline`, `song-from-source`, `av`) call it too. The
lines go only into printed output, the window's message and a new
`muted_parts` reply field. No writer, file or manifest changes.

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets), Qt 6 Widgets for the window only.

**Primary Dependencies**: mg_core (exporter, midi), mg_studio_cli, mg_mcp, mg_gui; no new dependency.

**Storage**: none; no file format, schema or manifest changes.

**Testing**: CTest: one Qt offscreen test for the window and the candidate panel, one in-process studio check, one MCP
check (Qt-free), one CMake driver for `midigenesis_ws export` and `mgl compile --out`. Each has a planted fault "silent"
as a patch in C:/GIT/MidiGenesis-tmp/spec-handover/.

**Target Platform**: Windows x64 of record; Linux and macOS build the same code.

**Project Type**: desktop studio plus command line and MCP server.

**Performance Goals**: one pass over the tracks per export; nothing measurable.

**Constraints**: the bytes of every written or returned file stay as today (FR-006); a song without muted parts gives
today's output (FR-007); mg_core stays Qt-free; no MGL or schema change; files of other agents untouched
(candidate_flow.cpp, candidate_record.cpp, service.cpp, ai_connection.cpp, song_session_workspace.cpp).

**Scale/Scope**: 22 export paths in 12 source files, 5 test files, 3 public pages.

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

- I. Native toolchains: C++ and CMake only; the test driver is CMake script. Pass.
- II. Local-first, deterministic core: the lines come from the score alone; mg_core links no Qt (the window code stays
  in src/gui). Pass.
- III. Modular engines, safe integrations: MCP gains one reply field; no new tool, permission or side effect. Pass.
- IV. Verified MIDI correctness: no writer change; byte equality is tested on the person's way (SC-002). Pass.
- V. Proportionate, honest verification: one red test per group before its fix, each with a planted fault; tasks are
  ticked only from the integration builder's log. Pass.
- VI. Honest quality claims: the line states only the mute flag and the note count. Pass.
- VII. Provenance, privacy, licence: no data leaves the machine; no manifest change. Pass.
- Studio 2.0: no edit of the song; the export paths stay read-only on the workspace. Pass.

Post-design re-check: unchanged (contracts add output only).

## Project Structure

### Documentation (this feature)

```text
specs/4292-mg-4292-muted-part-named-everywhere/
├── spec.md
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/muted-parts.md
├── checklists/
└── tasks.md            (speckit-tasks)
```

### Source Code (repository root)

```text
include/midigenesis/export/package.h          mutedPartLines(song, leftOut, optionHint, where)
src/export/package.cpp                         the `where` words
src/gui/mainwindow.cpp                         exportBundleTo, exportProductionMidiTo, exportPlannedMidiTo
include/midigenesis/orchestration/candidate_export.h, src/orchestration/candidates/candidate_export.cpp
                                               CandidateExportResult::mutedParts (not in the manifest)
src/gui/candidate_decisions_panel.cpp          the result text
src/cli/studio/studio_album_export.cpp         cmdExport and cmdAlbumExport: `muted_parts`
src/cli/studio/studio_commands.cpp             cmdSnapshot --out: `muted_parts`
src/cli_ws/ws_cli.cpp                          export, album export: printed lines and `muted_parts`
src/cli/main.cpp                               shape, saveAny's commands, pipeline, song-from-source, av: printed lines
src/mcp/tools/export_tools.cpp                 export.midi, export.musicxml: `muted_parts`
src/mcp/tools/song_workspace_tools.cpp         song.export: `muted_parts`
src/cli/mgl_cli.cpp                            mgl compile --out: printed lines
tests/gui/test_mg4292_muted_part_window.cpp    (new, Qt offscreen)
tests/cli/studio/mg4292/mg4292_muted_part_studio_check.cpp  (new, in process, registered in tests/core/CMakeLists.txt)
tests/core_standalone/mg4292_muted_part_mcp_check.cpp       (new, Qt-free, tests/mcp/CMakeLists.txt)
tests/cli/ws_provider/test_mg4292_ws_album_export.cpp       (new, in process, tests/cli/CMakeLists.txt)
tests/cmake/mg4292_muted_part_cli.cmake        (new, tests/generators/CMakeLists.txt; honesty reason)
docs/cli/README.md, docs/mcp/README.md, docs/guides/professional.md
```

**Structure Decision**: one shared function in mg_core, called at each place that already builds the export's reply;
no new library or type beyond one result member.

## Complexity Tracking

No constitution violations.
