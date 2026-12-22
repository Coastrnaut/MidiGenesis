# Implementation Plan: Reopen a song that is no longer in the recent list (MG-2575)

**Branch**: `feat/spec-ahead-2` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

Core (include/midigenesis/shell/start_screen.h, src/shell/start_screen.cpp; mg_core, Qt-free, std::filesystem):

- `StartItem openOtherItem()`: id "open_other", label "Open another song…", mnemonic 'N', not recommended, a description.
  `startItems()` (~72) is NOT changed: the passed MG-586 check asserts three items (shell_start_screen_check.cpp:80).
- `std::vector<StartItem> startChoices()`: `startItems()` followed by `openOtherItem()` (the screen order).
- `enum class OpenTargetKind { SongWorkspace, ProjectFile, NotFound, NotASong }` and
  `struct OpenTarget { OpenTargetKind kind; std::string location; std::string message; }`,
  `OpenTarget classifyOpenTarget(std::string_view path)`: a directory holding "workspace.sqlite" → SongWorkspace; a regular file
  ending ".mgproj" (case-insensitive) → ProjectFile; a missing path → NotFound ("No song was found at <path>."); anything else →
  NotASong ("<path> is not a MidiGenesis song (no song workspace or project file)."). Reads only.
- The recent list update is the existing `RecentSongs::add`.

Tests:

- Core program `start_reopen_check` (tests/core_standalone/start_reopen_check.cpp) in tests/online_offer.cmake after
  `core.shell_start_screen` (~21), cases ac01 (classification of 4 kinds on temp paths, recent list with 8 entries plus the new one
  → first, oldest dropped, refused paths leave it unchanged; planted chooser offering only `startItems()` cannot produce
  "open_other") and ac03 (`startChoices()` order compose_ai, compose_offline, open_recent, open_other; only the first recommended;
  `connectionStateText(OfferMode::Fallback, ..., announcement)` contains the announcement and Connected does not claim fallback).
- Qt program `start_reopen_open_check` (tests/qt/start_reopen_open_check.cpp) with `mg_add_backlog_qtest` in tests/qt/CMakeLists.txt,
  linking mg_workspace_qt and Qt6::Sql, for ac02: build a song folder through `openWorkspaceDirectory` with one track of notes, close,
  classify → SongWorkspace, open again through `openWorkspaceDirectory` (the normal entry the studio uses), the head score has a
  track with notes, and the request_journal and provider_audit row counts are 0; the ActionJourney after the path is chosen is
  at most `kMaxActionsToCompose` (3).

Split MG-2575-gui: src/gui/start_screen.cpp adds the "Open another song…" button from `openOtherItem()` and a folder/file picker;
the chosen path goes through `classifyOpenTarget`; refusals show `message`; success opens through the existing open path and calls
`RecentSongs::add`.

## Technical Context

**Language/Version**: C++20 (std::filesystem in core), Qt 6 in the Qt test only

**Primary Dependencies**: `RecentSongs`, `connectionStateText`, `ActionJourney`, `openWorkspaceDirectory` (workspace_qt/project_lock.h:94)

**Storage**: per-user recent list setting (unchanged format)

**Testing**: `^backlog\.r8_302\.`; rerun `^core\.shell_start_screen$`

**Target Platform**: Windows x64 record; Linux and macOS

**Project Type**: mg_core rules + test programs (GUI in the split)

**Performance Goals**: classification is one or two filesystem stats

**Constraints**: Qt-free and network-free core; nothing sent (offline default)

**Scale/Scope**: header, source, two test programs

## Constitution Check

- Qt-free core; offline default, zero sends asserted. PASS.
- Stored settings unchanged; MG-586's three choices unchanged. PASS.
- Planted negative for AC-1. PASS.

Re-check after design: PASS.

## Project Structure

```text
include/midigenesis/shell/start_screen.h
src/shell/start_screen.cpp
tests/core_standalone/start_reopen_check.cpp
tests/online_offer.cmake                 # backlog.r8_302.ac01_*, ac03_*
tests/qt/start_reopen_open_check.cpp
tests/qt/CMakeLists.txt                  # backlog.r8_302.ac02_*
```

## Complexity Tracking

The database file name "workspace.sqlite" is repeated in core (workspace_qt/project_lock.h:22 `kDatabaseFileName` is not visible to mg_core); the Qt test asserts the two are equal.
