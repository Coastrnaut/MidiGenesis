# Implementation Plan: MG-386 Revision restore

**Branch**: `worktree-agent-aec94cfe4f4226745` | **Date**: 2026-12-01 | **Spec**: [spec.md](spec.md)

## Summary

Qt-free `include/midigenesis/workspace/revision_restore.h` / `src/workspace/revision_restore.cpp`:
`previewRestore(service, branch, target)` resolves the target (revision id, branch head, named version through MG-383's
`resolveVersionRef`), compares head and target (`diffEnvelopes`, summary) and flags equal content; writes nothing.
`restoreVersion(person, target, reason)` refuses unknown targets (`ws.restore.unknown`) and equal content
(`ws.restore.nothing`), then calls the new `DocumentBridge::restoreTo(snapshot, label)`: one ChangeRequest of kind
restore with `restoreTarget` (MG-378: the service verifies the content equals the target) and a restore decision,
prepared against the bridge's observed head (stale refused), as the person. Lock rule: as for undo, restore kinds may
change the lock state (service rule); locked material locked in both versions cannot change.

Studio: `StudioDocument::previewRestore(target, summary*, error*)`, `restoreVersion(target, error*)` (pending edit stored
first), `historyEntries()` for the list; MainWindow "Res&tore version..." in the Edit menu: a list of the active branch's
versions (newest first, with sequence, reason and named-version names) -> a confirmation showing the preview summary ->
restore (3 primary actions). UX inventory regenerated.

## Technical Context

C++20, MSVC /W4 /WX | Storage: none new; no migration | Testing: `core.workspace_revision_restore_standalone` (five
versions; restore v2: hash equal, one version and one decision more, metadata target, all versions loadable, graph
check with content clean; undo/redo; restore v5 again; by name; from another branch with the source unchanged; preview
equals the diff and writes nothing; nothing/unknown/stale/read-only refused with nothing written; lock state follows
the target) and `test_studio_restore` (real files: restore by id and name with equal hashes, preview summary, undo,
equal content refused, every version loadable after reopen, graph clean; window command present with access key).

## Constitution Check

Pass on all principles; nothing rewritten or deleted.

## Project Structure

```text
include/midigenesis/workspace/revision_restore.h; src/workspace/revision_restore.cpp     (new, mg_core)
include/midigenesis/workspace/document_bridge.h + .cpp                                  (restoreTo)
src/gui/document.{h,cpp}; src/gui/mainwindow.{h,cpp}
tests/core_standalone/workspace_revision_restore_check.cpp; tests/gui/test_studio_restore.cpp
docs/round3/architecture/edit-paths.md (restore row: studio restore); docs/round3/ux/inventory.*; research note
```
