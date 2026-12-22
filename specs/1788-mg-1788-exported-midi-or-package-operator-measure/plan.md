# Implementation Plan: One folder rule for every export command (MG-1788)

**Branch**: `feat/spec-ahead-9` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

Move the MG-1520 folder helpers (`missingFolders`, `MadeFolders`, src/export/production_midi.cpp:851-878) into
include/midigenesis/core/paths.h as a shared, Qt-free helper, and use it in the five in-scope export commands: missing folders
of the destination are made after every refusal check and removed again if the export fails. Existing-destination refusals
stay exit 7 (they already are for these commands); the test proves both halves for each command and a planted failure.

## Technical Context

**Language/Version**: C++20; CMake 3.25 test script
**Primary Dependencies**: mg_core (paths.h), src/cli_ws (midigenesis_ws), src/cli/studio (mg_studio_cli); no Qt
**Storage**: export destinations only
**Testing**: CTest; one `cmake -P` script driving `midigenesis_ws` (workspace and studio commands), planted fault through the
existing host export faults (`inv.host->exportFaults.outputSave`, studio_album_export.cpp:344) for the studio commands and
`--fail-after` style test hook already used by ws exports, if present; else a read-only file in the target folder
**Target Platform**: Windows x64 of record; Linux, macOS CI
**Project Type**: CLI
**Performance Goals**: none
**Constraints**: refusal checks before folder creation; bytes unchanged; offline
**Scale/Scope**: about 60 lines product code, helper move, one script, edits to 4 existing tests

## Constitution Check

| Principle | Check | Result |
|---|---|---|
| I | no new tools | Pass |
| II | helper in mg_core, no Qt, deterministic | Pass |
| III | commands call one shared helper | Pass |
| IV | "exports are atomic": a failed export leaves no new folder | Pass |
| V | feature test plus the changed studio/ws export tests | Pass |
| VI | none | Pass |
| VII | none | Pass |

Post-design: pass.

## Design (real code)

1. include/midigenesis/core/paths.h: add `bool missingFolders(const fs::path& dir, std::vector<fs::path>& missing)` and
   `struct MadeFolders` (moved verbatim from src/export/production_midi.cpp:851-878; production_midi.cpp then uses them from
   paths.h, behaviour unchanged) plus `Status makeFolders(MadeFolders& made, const std::vector<fs::path>& missing)` that creates
   them outermost first and records each.
2. `midigenesis_ws export` (src/cli_ws/ws_cli.cpp `cmdExport`, line 580): replace the "the target folder does not exist; create
   it first" refusal by `missingFolders` + `makeFolders` after the inside-workspace and exists checks; keep the `MadeFolders`
   guard alive until `writeTextAtomic` succeeds (then `keep = true`); an archive export (`exportWholeSong`) gets the same guard.
3. `midigenesis_ws album export` (ws_cli.cpp ~1630): the same for the folder's parent.
4. Studio commands (src/cli/studio/studio_album_export.cpp): `outFolder` (line 107) gains a parameter `bool create`; `cmdExport`
   (line 257), `cmdAlbumExport` (1097) and `cmdAlbumExportLanes` (1190) pass `!inv.dryRun`; other callers (cues, transitions in
   studio_album_cues.cpp, validity, theory fixtures) keep `create = false`. Folders are made only after the inside-project check
   and `checkTargets`; the `MadeFolders` guard is returned with the path and kept on success.
5. Existing-destination behaviour: no change needed (`ws.cli.exists` and `studio.output.exists` already map to exit 7 via
   `studio::exitCodeFor`); the test pins it for all five.
6. Help and catalog: one sentence in the ws usage (ws_cli.cpp ~181) and in each studio command's catalog description
   ("missing folders of --out are created"); regenerate tests/resources/generated/reference/cli/command-catalog.md.
7. Test tests/cli/export_folder_rules.cmake (first line `cmake_minimum_required(VERSION 3.25)`): one workspace; for each of the
   five commands: (a) destination two levels under a missing folder: exit 0 and output present; (b) same destination again
   without `--overwrite`: exit 7, `*.exists`, sha256 of every file unchanged; (c) planted failure after the folders were made
   (studio: `exportFaults.outputSave` through the test host env used by tests/cli/studio/export/export_take_check.cpp; ws: a
   destination whose parent chain ends in a read-only folder made by the test) leaves no created folder. Prints
   `export_folder_rules: OK`. Registered as `backlog.cap_0301.ac01_export_folder_rules_aligned` in tests/cli/CMakeLists.txt
   inside `if(TARGET midigenesis_ws)`.

### Tests that change (named)
- tests/cli/studio/export/export_take_check.cpp:176,185 and tests/cli/studio/album_export/studio_album_export_check.cpp:389,399
  expect `studio.io.output` exit 3 from write cuts, not from a missing folder: re-read at implement time; they stay unless they
  rely on a missing `--out`.
- tests/core/r6_archive/archive_replace_check.cpp:213,248,268 (`studio.io.output`, exit 3): checked the same way.
- tests/ai/audit/r6_audit_export_check.cpp:257 (audit export, not in scope) and tests/cli/studio/validity/r6_validity_outcomes.cmake:37
  (validity, not in scope) must stay unchanged and keep passing (FR-006).
- Recorded evidence (tests/evidence/entries/*/real/help.json) is historical and is not edited.

### Stored data and goldens
No stored field; projects replay unchanged; no MIDI golden changes; command-catalog.md regenerated.

## Project Structure

```text
include/midigenesis/core/paths.h; src/export/production_midi.cpp (helper moved out)
src/cli_ws/ws_cli.cpp; src/cli/studio/studio_album_export.cpp
tests/cli/export_folder_rules.cmake; tests/cli/CMakeLists.txt; tests/resources/generated/reference/cli/command-catalog.md
```

**Structure Decision**: existing layout.

## Complexity Tracking

None.

## Notes

Split MG-1788b (older `midigenesis` CLI: `export`, `midi-export`, `export-planned`) is not planned here: its exit table
(src/cli/studio/studio_core.cpp lines ~56-62, the second table) has no 7, so an existing destination there would need a new
public exit code. Proposed for allocation by the lead.
