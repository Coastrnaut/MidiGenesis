# Implementation Plan: Rescuing a song into one file says what is left behind

**Branch**: `feat/spec-ahead-4` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

One Qt-free function computes the rescue note for an export of one version; the workspace command line (`midigenesis_ws export`) and the
studio command family (`snapshot --out`) print it and add `not_kept` to their JSON. The studio dialogs show it (split, studio window slot).

## Technical Context

**Language/Version**: C++20 | **Primary Dependencies**: mg_core (src/workspace), mg_ws_cli, studio CLI | **Storage**: read-only |
**Testing**: core standalone check (new) plus the CLI run in workspace.rescue_procedure | **Target Platform**: Windows x64 (CI Linux,
macOS) | **Constraints**: exported bytes unchanged; stdout unchanged without --json | **Scale/Scope**: about 2 h core and CLI, 30 min GUI split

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

- include/midigenesis/workspace/rescue_note.h + src/workspace/rescue_note.cpp: `struct RescueNote { std::size_t otherVersions, otherBranches,
  pendingProposals; std::string text; }`; `Result<RescueNote> rescueNote(WorkspaceService&, const RevisionId& exported)`: distinct revision
  ids over `history(b, kRescueHistoryLimit)` of every non-archived branch, minus the exported one; branches other than main, not archived;
  `store().read()->proposals(ProposalStatus::Pending, ...)` size. Text: "This file holds only this version's music. <a> other versions, <b>
  drafts or other branches and <c> pending proposals stay only in the song workspace; export a whole-song archive (.mgarchive) to keep
  them." or "This file holds this version's music; the workspace holds nothing else." `Json rescueNoteJson(const RescueNote&)` ->
  {other_versions, other_branches, pending_proposals, text}.
- ws_cli.cpp `cmdExport` after a successful one-version write: print `text` to `c.err`; JSON adds `not_kept`. studio_commands.cpp
  `cmdSnapshot` with `--out`: `j["output"]["not_kept"]`.
- Split (studio window slot): mainwindow.cpp recovery "Export..." and "Export song" show the note text in the dialog before the save picker.

## Constitution Check

Read-only open; exported bytes unchanged. PASS. Song kinds: workspace songs (classic .mgproj has nothing left behind). PASS. Qt-free core
function; offline; no provider, spend or metric rows. PASS. GUI part split. PASS. Post-design: PASS.

## Project Structure

```text
include/midigenesis/workspace/rescue_note.h
src/workspace/rescue_note.cpp
src/cli_ws/ws_cli.cpp
src/cli/studio/studio_commands.cpp
tests/core_standalone/rescue_note_check.cpp
tests/workspace/CMakeLists.txt
tests/workspace_qt/mg3070_rescue_procedure.cpp
src/gui/mainwindow.cpp            (split, studio window slot)
```

## Complexity Tracking

About 2 h without the split; no further split.
