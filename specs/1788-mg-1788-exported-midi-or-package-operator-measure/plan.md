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
**Testing**: CTest; one test, a `cmake -P` driver that runs (1) `midigenesis_ws` for the two workspace commands and (2)
the in-process Qt-free check `export_folder_rules_check` (mg_core_tests program linking mg_studio_cli, as export_take_check at
tests/core/CMakeLists.txt:1171) for the three studio commands. Planted failures use existing seams only: ws, an unknown
`--revision` (refused after the folders were made); studio, the test-only `Host::exportFaults.outputSave` (studio_core.h:148)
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
7. Test, one CTest `backlog.cap_0301.ac01_export_folder_rules_aligned`:
   - tests/cli/export_folder_rules.cmake (first line `cmake_minimum_required(VERSION 3.25)`, `-DWS=$<TARGET_FILE:midigenesis_ws>`
     `-DCORE_TESTS=$<TARGET_FILE:mg_core_tests>`): for `midigenesis_ws export` and `album export`: (a) `--out` two levels under a
     missing folder: exit 0, output present; (b) the same `--out` again without `--overwrite`: exit 7, `ws.cli.exists`, sha256
     of every file unchanged; (c) planted: `export --revision no-such-revision` into a missing folder fails and no created
     folder remains. Then runs `CORE_TESTS export_folder_rules_check studio <fixture> <work>` and requires its OK line.
   - tests/cli/studio/export/export_folder_rules_check.cpp (in process, Qt-free, Host as export_take_check.cpp): the same
     (a), (b), (c) for `studio export`, `studio album export` and `studio album export-lanes`, the planted failure being
     `host.exportFaults.outputSave = SaveStep::Write`; also `--dry-run` into a missing folder creates nothing (FR-005) and
     `studio validity` keeps refusing a missing `--out` with `studio.io.output` (FR-006). Prints
     `export_folder_rules_check: OK studio`.
   - The driver prints `export_folder_rules: OK`; registered in tests/cli/CMakeLists.txt inside `if(TARGET midigenesis_ws AND
     TARGET mg_core_tests)` with PASS_REGULAR_EXPRESSION `export_folder_rules: OK`, TIMEOUT 600; the program is registered in
     tests/core/CMakeLists.txt next to export_take_check (`mg_test_program`, link mg_studio_cli mg_core, `mg_apply_flags`).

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
