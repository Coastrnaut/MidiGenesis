# Implementation Plan: One creation path for every new song (MG-2179)

**Branch**: `feat/spec-ahead-1` (spec ahead; a build agent implements later) | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

Add one Qt-free shared step, `composer::createNewSong(store, NewSongRequest{title, route}, ids, clock)`, that trims the
title (empty → `composer::kUntitledFolder`), calls `WorkspaceService::create` and adds the new-song mark
(`newSong: {route}`) to the `workspace.created` event. The wizard (src/gui/quick_start_wizard.cpp:306), the AI window
on Apply (src/gui/ai_new_song_window.cpp:115), `midigenesis_ws create` (src/cli_ws/ws_cli.cpp:859) and `studio song
create --input` (src/cli/studio/studio_core.cpp:1136) create songs only through it. A Qt-free
`composer::initialWorkspaceSummary(StoreReader&)` and `compareInitialWorkspaces` describe and compare the song as
created; one GUI test drives all routes and compares.

## Technical Context

**Language/Version**: C++20 (MSVC primary; GCC/Clang dev builds)
**Primary Dependencies**: mg_core composer (src/composer, Qt-free), mg_core workspace (`service.h` create), mg_gui
(`StudioDocument`, `QuickStartWizard`, `AiNewSongWindow`), mg_ws_cli (`cmdCreate`), mg_studio_cli (`studio_core.cpp`)
**Storage**: no schema change; the mark is an added field in the existing `workspace.created` event payload (JSON)
**Testing**:
- Qt-free `composer_new_song_check` (tests/core_standalone/composer_new_song_check.cpp, in tests/composer.cmake as
  `core.composer_new_song`): title rule, summary, comparison names an extra track, a planted bypass (direct
  `WorkspaceService::create`) has no mark, studio input route through an extracted mg_studio_cli function.
- GUI `test_new_song_routes` (tests/gui/test_new_song_routes.cpp, picked up by the tests/qt/CMakeLists.txt gui glob,
  offscreen) aliased as `backlog.cap_0542b.ac01_one_new_song_creation_path` in tests/composer.cmake with the glob test's
  ENVIRONMENT (the MG-1632 pattern in tests/workspace_saving.cmake:266-271): wizard, AI window Apply (chart from a
  fixture string, no provider) and the `midigenesis_ws` binary (path in the `MG_WS` environment variable,
  `$<TARGET_FILE:midigenesis_ws>`, as tests/composer.cmake:143; run with QProcess) in three temporary folders, then compare.
- Regression: `test_quick_start_wizard`, `test_simple_mode`, `cli.pad_bass_guard_new_songs`.
**Target Platform**: Windows x64 of record; Linux/macOS dev builds
**Project Type**: desktop app with a Qt-free core and CLI
**Performance Goals**: none new (creation is one call either way)
**Constraints**: mg_core Qt-free; no provider contact during creation; existing refusals and messages unchanged
**Scale/Scope**: ~120 lines core, ~30 lines across four callers, one optional parameter on `WorkspaceService::create`

## Constitution Check

- Qt-free core: shared step and summary in src/composer (mg_core). PASS
- Studio 2.0 single durable service: creation still goes through `WorkspaceService::create`; no competing score. PASS
- Offline default: no route contacts a provider while creating; the AI route's call is before Apply, consent unchanged,
  never resent. PASS
- Honest claims: the changed default title for `studio song create --input` is documented. PASS
Post-design re-check: PASS.

## Project Structure

```text
include/midigenesis/composer/new_song.h, src/composer/new_song.cpp   # NewSongRequest, NewSongRoute, createNewSong, InitialWorkspaceSummary, compareInitialWorkspaces
include/midigenesis/workspace/service.h, src/workspace/service.cpp  # create(..., const Json& createdEventExtra = {}) merged into the workspace.created payload
src/gui/document.h, src/gui/document.cpp        # StudioDocument::createNewSong(dir, title, route): attach path whose create step is composer::createNewSong
src/gui/quick_start_wizard.cpp:306              # call doc_->createNewSong(..., Wizard)
src/gui/ai_new_song_window.cpp:115              # call doc->createNewSong(..., AiWindow)
src/cli_ws/ws_cli.cpp:859                       # composer::createNewSong(..., Cli)
src/cli/studio/studio_core.cpp:1136             # extract createInputSong(store, title, ids, clock) calling composer::createNewSong(..., Cli)
tests/core_standalone/composer_new_song_check.cpp, tests/gui/test_new_song_routes.cpp, tests/composer.cmake
docs/cli/README.md (studio song create: an untitled input file now gives "Untitled song")
```

**Structure Decision**: core step in src/composer next to quickstart (which already owns `kUntitledFolder` and the
folder rule). The generic `attachWorkspace` keeps its create fallback for other callers (opening an empty folder); only
the three routes change.

## Splits

One split for the studio window slot (the standing rule: GUI parts in src/gui are splits): the GUI part, tasks T005,
T006, T007, T010 and T012 (StudioDocument::createNewSong, the wizard and AI window call sites, tests/gui/test_new_song_routes.cpp
and its alias `backlog.cap_0542b.ac01_one_new_song_creation_path`). It needs a new id; the AC passes only when both parts
have landed. This id keeps the Qt-free step, the summary, the two CLI routes and `core.composer_new_song` (T002-T004,
T008, T009, T011, T013 core half, T014).

## Shared files

- src/gui/document.cpp, quick_start_wizard.cpp, ai_new_song_window.cpp: studio window slot.
- src/workspace/service.cpp create: MG-2178 also edits `create` (root `recordHash` before `insertRevision`); different
  lines, expect a nearby-lines merge only.
- src/cli_ws/ws_cli.cpp: MG-2178 edits validate; this edits cmdCreate.
- tests/composer.cmake: append-only.

## Complexity Tracking

None.
