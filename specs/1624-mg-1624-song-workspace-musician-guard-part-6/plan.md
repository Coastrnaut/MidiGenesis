# Implementation Plan: Rescuing a song into one file says what is left behind

**Branch**: `feat/spec-ahead-4` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

One Qt-free function computes the rescue note for an export of one version; the workspace command line (`midigenesis_ws export`) and the
studio command family (`snapshot --project ... --out`) print it and add `not_kept` to their JSON. The studio window shows it after a
project copy was written.

## Technical Context

**Language/Version**: C++20 | **Primary Dependencies**: mg_core (src/workspace), mg_ws_cli, studio CLI | **Storage**: read-only |
**Testing**: core standalone check (new) plus the CLI run in workspace.rescue_procedure | **Target Platform**: Windows x64 (CI Linux,
macOS) | **Constraints**: exported bytes unchanged; stdout unchanged without --json

## Code read

- src/cli_ws/ws_cli.cpp:554-620 `cmdExport`: formats mid, mgproj, json, archive; archive goes to `exportWholeSong` (unchanged); otherwise
  opens read-only, takes `snapshot`/`snapshotAt`, writes bytes atomically, prints the MG-830 MIDI report to `c.err`, then JSON
  {ok, revision, scoreHash, format, bytes, export_report} or the text line "exported version #...".
- src/cli/studio/studio_commands.cpp:62-104 `cmdSnapshot`: `--out` writes mid, mgproj or json; JSON gets `output`.
- include/midigenesis/workspace/service.h:273 `branches()`, :308 `history(branch, limit)`; store.h:50-58 `BranchRecord{kind, head, archived}`;
  store.h:393 `proposals(status, limit)`.
- src/gui/mainwindow.cpp:164 recovery dialog "Export..." picks a .mgproj path (RecoveryAction::Export).
- tests/workspace_qt/mg3070_rescue_procedure.cpp:196-210 runs `export ... --out rescue.mgproj --json`; registered as
  `workspace.rescue_procedure` (tests/workspace_cli.cmake:18-21).

## Design

(as built on the base of 2026-12-31; the code read above names older line numbers)

- include/midigenesis/workspace/rescue_note.h + src/workspace/rescue_note.cpp: `RescueNote` (data-model.md); `Result<RescueNote>
  rescueNote(WorkspaceService&, const RevisionId& exported)`: the versions of `service.graph()` (no page limit) minus the exported one; a
  parent that is not stored makes the count incomplete; branches other than main, not archived; saved drafts per branch through
  `draftReopenReport` (MG-1638); damaged drafts through the new read `StoreReader::checkpointDrafts()`; pending proposals up to 10000.
  Texts in contracts/rescue-note.md. `rescueNoteJson`, `rescueNoteFailedText`, `rescueNoteResultJson` (never silent).
- `StoreReader::checkpointDrafts()` (store.h, store.cpp, sqlite_store.cpp): each draft that a checkpoint names, once, with the newest
  checkpoint that names it. Read-only; a store without it answers ws.store.not_supported and the note is then incomplete. No schema change.
- ws_cli.cpp `cmdExport` after a successful one-version write: `not_kept: <text>` to `c.err`; JSON adds `not_kept`. studio_commands.cpp
  `cmdSnapshot` with `--out` on a project: `j["output"]["not_kept"]`, and the field in the command's output schema.
- document.cpp: `rescueNoteText()` for the version shown; the note of the recovery question's Export is kept in `recoveryExportNote()`.
  mainwindow.cpp: `saveProjectAs` and `announceExportFailure` show it in the status line and as one notice.

## Constitution Check

Read-only open; exported bytes unchanged. PASS. Song kinds: workspace songs (classic .mgproj has nothing left behind). PASS. Qt-free core
function; offline; no provider, spend or metric rows. PASS. Post-design: PASS.

## Project Structure

```text
include/midigenesis/workspace/rescue_note.h
src/workspace/rescue_note.cpp
include/midigenesis/workspace/store.h, src/workspace/store.cpp, src/workspace_qt/sqlite_store.cpp
src/cli_ws/ws_cli.cpp
src/cli/studio/studio_commands.cpp
tests/core_standalone/rescue_note_check.cpp
tests/workspace/CMakeLists.txt
tests/workspace_qt/mg3070_rescue_procedure.cpp
tests/gui/test_mg1624_window_note.cpp
src/gui/document.h, src/gui/document.cpp, src/gui/mainwindow.cpp
docs/cli/README.md
```

## Complexity Tracking

None.
