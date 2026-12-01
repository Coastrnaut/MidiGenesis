# Implementation Plan: MG-397 Global project header

**Branch**: `worktree-agent-ade5b958be22aaf8b` | **Date**: 2026-12-01 | **Spec**: [spec.md](spec.md)

## Summary

A Qt-free header model derives the song, branch, draft/accepted, revision, save-state, draft-checkpoint and provider
texts from the existing authorities (MG-337 save tracker view, MG-343 checkpoint view, the document's revision token,
the MG-484 routing table and MG-483 profile registry). A small Qt widget in the Studio 2.0 header renders it and
refreshes on document, save-state, routing and job changes. "Saved" is produced only from the tracker's Saved state and
always names a committed revision; uncommitted states never get a number.

Core (`include/midigenesis/shell/project_header.h`, `src/shell/project_header.cpp`, mg_core, Qt-free):
- `enum class HeaderSave { NoChanges, NotSaved, Saving, Saved, SaveFailed, ReadOnly, SavedToFile }`,
  `headerSaveLabel()` -> glossary labels ("No changes", "Not saved", "Saving...", "Saved", "Save failed",
  "Read-only", "Saved to file").
- `enum class StorageMode { Legacy, Attached, ReadOnly }`.
- `enum class ProviderBadge { Offline, Claude, LocalModel, Other, Unknown }`; `struct HeaderProvider {badge, label,
  routes}`; `providerBadges(RoutingTable, ProviderProfileRegistry)` -> distinct non-offline targets (default, roles,
  task overrides) grouped by badge; empty = offline.
- `struct HeaderInput {songTitle, branch, branchIsMain, mode, revisionToken (string), save (ws::SaveView),
  legacyDirty, legacyHasPath, checkpoint (optional ws::CheckpointView), providers, runningRequests}`.
- `struct HeaderElement {text, tooltip, accessibleName}`; `struct HeaderView {save, savedRevision, safeRevision,
  retryOffered, draft, song, branch, revision, saveState, drafts, providers}`; `buildProjectHeader(const HeaderInput&)`.

Qt:
- `src/gui/project_header_bar.{h,cpp}` `ProjectHeaderBar` (`projectHeader`): labels `headerSong`, `headerBranch`,
  `headerRevision`, `headerSaveState`, `headerDrafts`, `headerProviders` plus a `headerRetrySave` button that triggers
  the existing `actionRetrySave` (visible only when retry is offered). `refresh()` builds the HeaderInput from the
  window (document, routing, profiles, provider jobs queued or running) and applies the view; connected to the document's
  `changed` and `saveStateChanged`, job start/finish (provider job count) and routing/provider setting changes. No network object, no
  consent prompt.
- StudioShell: the bar is a header row above the workspace tabs (studio2 only). Classic unchanged.

## Technical Context

C++20 MSVC /W4 /WX, Qt 6 Widgets, mg_core Qt-free. Tests: `core.shell_header` (state table >= 12 rows; 200 random
SaveTracker event sequences: "Saved" iff the last event was a commit and always numbered; legacy and read-only;
checkpoint texts; provider grouping incl. unknown profile; long names elided in text but complete in tooltip);
`test_project_header` (studio2 window on a real temporary workspace: 5 committed edits -> revision equals head
sequence; pending edit shows Not saved with the safe revision; read-only second window; classic window has no header
and its badge is unchanged; building and refreshing creates no QNetworkAccessManager) RUN_SERIAL.
Regression: test_studio, test_shell_presentation, test_workspace_switcher, test_global_transport,
test_keyboard_action_map, test_accessible_naming, test_focus_traversal.

## Constitution Check

| Principle | Status |
|---|---|
| II Local-first, Qt-free core | Pass (model in mg_core; no network, no provider created) |
| V Test-first | Pass (red-phase log before implementation) |
| VI Honest claims | Pass ("Saved" only from a commit; no invented progress) |
| VII Privacy | Pass (profile labels and kinds only; no origin, key or path in header text) |
| Studio 2.0 human control | Pass (header derives, never owns or writes state) |

## Project Structure

```text
include/midigenesis/shell/project_header.h, src/shell/project_header.cpp
src/gui/project_header_bar.{h,cpp}, src/gui/studio_shell.{h,cpp}, src/gui/mainwindow.{h,cpp} (accessors)
tests/core_standalone/shell_header_check.cpp, tests/gui/test_project_header.cpp, tests/shell.cmake
docs/round3/ux/capability-map.md, docs/round3/ux/inventory.* (regenerated), docs/round3/research/project-header.md
docs/research/sources.json, docs/research/source-register.md, docs/round3/research/research-review.md (S720, S721)
```

## Complexity Tracking

None. Post-design re-check: all gates pass.
