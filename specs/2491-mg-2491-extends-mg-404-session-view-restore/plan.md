# Implementation Plan: Session view restore keeps the selection, the saved viewport and the music (MG-2491)

**Branch**: `feat/spec-ahead-2` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

All core changes are in include/midigenesis/shell/view_session.h and src/shell/view_session.cpp (mg_core, Qt-free):

1. `ViewSession` gains `std::vector<StableId> selectedNotes;` (sorted, unique, at most `kViewSessionMaxTracks` = 256).
   `encodeViewSession` writes `"selected": [...]` only when it is non-empty, so an empty selection encodes byte-identically to
   MG-404 (FR-002); `decodeViewSession` reads it when present (missing key = empty, the old route); more than 256 or id 0 →
   shell.view.too_large / shell.view.out_of_range.
2. `std::size_t reconcileViewSession(ViewSession&, const std::vector<StableId>& trackIds, const std::vector<StableId>& noteIds)`:
   the existing track reconcile (including the never-hide guard at ~111) plus dropping selected notes not in `noteIds`; the
   two-argument overload stays unchanged for existing callers.
3. `enum class OpeningViewport { Saved, FitSong }; OpeningViewport openingViewport(const std::optional<std::string>& stored)`:
   Saved when `stored` decodes, FitSong otherwise (FR-003).
4. `struct RestoredView { std::optional<ViewSession> view; std::string code; /* "" | "missing" | decode error */ }` and
   `Result<RestoredView> readViewForBranch(ws::WorkspaceService&, std::string_view branchId)`: the read the studio does today
   at studio_shell.cpp ~2400-2404 (`viewPreference(viewScopeForBranch(...), kViewSessionKey)`) moved into core so it is
   testable; reads only (FR-004).
5. `void clampViewSession(ViewSession&, std::int64_t lengthTicks, int rows, int viewportW, int viewportH)`: scrollX into
   [0, max(0, lengthTicks*zoomNum/zoomDen - viewportW)], scrollY into [0, max(0, rows*rowHeight - viewportH)]; zoom and row
   height unchanged (FR-005).

Tests: a new program `view_session_restore_check` (tests/core_standalone/view_session_restore_check.cpp) in tests/shell.cmake
after `shell_view_session_check` (~121), with four CTest names `backlog.r8_218.ac01..ac04_*`, each a case argument with its own
OK line, and planted copies per FR-007. The existing `core.shell_view_session` stays and is rerun.

Split MG-2491-gui: `captureViewSession` (~2271) stores the roll's selected note ids; `applyViewSession` (~2293) selects them
after reconcile with the current note ids, uses `openingViewport` instead of an unconditional fit, and calls `clampViewSession`
on resize; the restore path calls `readViewForBranch`.

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: `mg::Json`, MG-408 viewport validation, `ws::WorkspaceService::viewPreference`

**Storage**: unchanged (view_preferences, scope "branch:<id>", key "shell.view", 4096 bytes)

**Testing**: CTest `^backlog\.r8_218\.`; rerun `^core\.shell_view_session$`

**Target Platform**: Windows x64 record; Linux and macOS

**Project Type**: mg_core library (GUI in the split)

**Performance Goals**: reconcile is linear in tracks + notes

**Constraints**: Qt-free; stored views decode unchanged; the view never enters a revision

**Scale/Scope**: one header, one source, one test program

## Constitution Check

- Qt-free core, offline. PASS.
- Stored projects replay unchanged; a missing stored field takes the old route (FR-002). PASS.
- A view is a preference: no revision, no competing score; restore reads only (FR-004). PASS.

Re-check after design: PASS.

## Project Structure

```text
include/midigenesis/shell/view_session.h
src/shell/view_session.cpp
tests/core_standalone/view_session_restore_check.cpp   # new
tests/shell.cmake                                      # four backlog.r8_218.* tests
```

## Complexity Tracking

`readViewForBranch` makes mg_core's shell code call the workspace service; both are mg_core, so no new link edge outside mg_core. src/shell has no workspace include today; if a layering check refuses it, `readViewForBranch` moves to a new src/workspace/view_session_read.cpp with the same signature.
