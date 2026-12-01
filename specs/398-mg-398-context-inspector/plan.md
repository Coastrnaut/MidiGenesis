# Implementation Plan: MG-398 Context inspector

**Branch**: `worktree-agent-ade5b958be22aaf8b` | **Date**: 2026-12-01 | **Spec**: [spec.md](spec.md)

## Summary

A Qt-free inspector derives what is selected (notes, else range, else active track, else nothing) from the window's
single `tl::SharedSelection` and the published song, with properties and lock lines. Inspector edits are Qt-free
operations on a Composition that refuse locked material with a reason; the Qt dock applies each through
`StudioDocument::apply` (one undo step; attached = one compare-and-commit version: manual_edit, or lock_change when a
lock flag changes, chosen by the existing MG-327 bridge), so the workspace service's own lock and stale checks stay in
force.

Core (`include/midigenesis/shell/inspector.h`, `src/shell/inspector.cpp`, mg_core):
- `struct InspectorSelection {tracks, activeTrack, range (optional tl::RangeScope), notes}` (copied from the shared
  selection; no ownership).
- `enum class InspectKind {Nothing, Track, Notes, Range}`; `struct InspectorRow {id, label, value, locked}`;
  `struct Inspection {kind, title, rows, lockLines, notes (existing ids), missingNotes, lockedNotes, trackId,
  trackLocked, rangeLine, canEditNotes, canEditTrack, reason}`; `Inspection inspect(const Composition&, const
  InspectorSelection&)`.
- `enum class InspectorEditKind {SetVelocity, Transpose, LockNotes, UnlockNotes, RenameTrack, SetInstrument, LockTrack,
  UnlockTrack}`; `struct InspectorEdit {kind, notes, track, value, text}`; `Status applyInspectorEdit(Composition&,
  const InspectorEdit&)` (all-or-nothing; codes inspector.empty, inspector.range (velocity 1..127, transpose -24..+24,
  pitch 0..127, program 0..127), inspector.missing, inspector.note_locked, inspector.track_locked,
  inspector.region_locked (region lock violation via regionLockViolations), inspector.no_change, plus the MG-438 track
  op codes for rename and instrument); `std::string inspectorEditLabel(const InspectorEdit&)`.

Qt:
- `src/gui/context_inspector.{h,cpp}` `ContextInspectorPanel` in dock `dockInspector` ("Inspector"): title label, a
  property table (`inspectorProperties`, 2 columns Property/Value, lock text in the value), lock lines label, note
  edits (velocity spin + Apply, transpose spin + Apply, Lock notes, Unlock notes) and track edits (name field + Apply,
  instrument spin + Apply, Lock track, Unlock track); refreshes on the shared selection's listener and the document's
  `changed`; edits call `StudioDocument::apply`; refusals shown in a status label with the reason; read-only workspace
  disables edits with the reason.
- StudioShell: creates the dock (shell only), adds it to `panelCatalog()` ("dockInspector", "Inspector", Right,
  shell-only) and to the Professional Edit and Arrange layouts; View > Panels > Inspector (`actionShowInspector`).

## Technical Context

C++20 MSVC /W4 /WX, Qt 6 Widgets. Tests: `core.shell_inspector` (300 random selections over random songs vs an
independent oracle; kind precedence; missing notes; lock lines incl. region locks; every edit kind applied and refused
on locked notes/tracks/region locks with the song unchanged; ranges); `core.shell_layout` updated (22 panels);
`test_context_inspector` (studio2 on a real workspace: selection set through the roll/timeline shared selection shows
in the inspector with no further action; each of 6 edit kinds = exactly one stored version; locked cases = zero
versions with the reason; undo reverts; read-only window disables edits; spoken names) RUN_SERIAL.
Regression: test_professional_mode, test_workspace_switcher, test_track_manager, test_region_locks,
test_keyboard_action_map, test_focus_traversal, test_accessible_naming.

## Constitution Check

| Principle | Status |
|---|---|
| II Qt-free core | Pass |
| V Test-first | Pass |
| Studio 2.0 single authority | Pass (selection shared, edits only via document/workspace commit; no copy of the song) |
| Locks and human control | Pass (two checks: inspector op and workspace commit) |

## Project Structure

```text
include/midigenesis/shell/inspector.h, src/shell/inspector.cpp, src/shell/layout.cpp (catalog + layouts)
src/gui/context_inspector.{h,cpp}, src/gui/studio_shell.{h,cpp}
tests/core_standalone/shell_inspector_check.cpp, tests/core_standalone/shell_layout_check.cpp,
tests/gui/test_context_inspector.cpp, tests/shell.cmake
docs/round3/ux/keyboard.md, capability-map.md, inventory (regenerated), docs/round3/research/context-inspector.md
sources S722 (+ register, research review)
```

## Complexity Tracking

None. Post-design re-check: all gates pass.
