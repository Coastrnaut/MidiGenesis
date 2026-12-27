# Implementation Plan: An oversized view is refused and the song is still saved

**Branch**: `feat/spec-ahead-4` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

Both size limits already refuse: `encodeViewSession` (shell.view.too_large, more than 256 hidden tracks or more than 4096 bytes) and
`WorkspaceService::setViewPreference` (ws.service.view_value, more than 4096 bytes). The gap is the studio: `StudioShell::saveViewSession`
returns false without a word when encoding fails (src/gui/studio_shell.cpp:2429-2430). Plan: (A, this slot, Qt-free) add
`shell::viewNotSavedMessage(code)` giving the one message text, and a core check that proves both refusals, the message, the kept earlier
view and that song versions are saved around the refusal; (B, studio window slot split) `saveViewSession` shows that message on an encode
failure, once per oversized view.

## Technical Context

**Language/Version**: C++20 | **Primary Dependencies**: mg_core (src/shell, src/workspace) | **Storage**: workspace view_preferences table
(unchanged) | **Testing**: `mg_test_program(mg_core_tests ...)` in tests/shell.cmake | **Target Platform**: Windows x64 (CI Linux, macOS) |
**Project Type**: library + GUI split | **Performance Goals**: n/a | **Constraints**: Qt-free core; no stored field | **Scale/Scope**: one
function, one test; one GUI split

## Code read

- src/workspace/service.cpp:401-406 `checkViewPreference`: scope 1..64, key 1..128, value at most 4096 bytes ("ws.service.view_value");
  416-428 `setViewPreference` writes only the view row (no revision, event or decision).
- include/midigenesis/shell/view_session.h:21-22 `kViewSessionMaxBytes` 4096, `kViewSessionMaxTracks` 256; 38-40 `encodeViewSession`
  errors shell.view.too_large; src/shell/view_session.cpp:22 and 49 raise it.
- src/gui/studio_shell.cpp:2426-2450 `saveViewSession`: encode failure returns false silently (2429-2430); a refused service write shows
  "The view of this song was not saved (%1); the song itself is not affected." (2437-2440); untitled songs use the studio settings key.
- tests/core_standalone/shell_view_session_check.cpp (MG-404) already checks the limits one by one; tests/shell.cmake:121-125 registers
  `core.shell_view_session`.

## Design

A. `std::string viewNotSavedMessage(std::string_view code)` in include/midigenesis/shell/view_session.h / src/shell/view_session.cpp, text
   "The view of this song was not saved (<code>); the song itself is not affected." (the studio's existing words). New check
   `view_oversize_check`:
   1. workspace song (MemoryWorkspaceStore), version 1 saved; view V1 saved under `viewScopeForBranch(main)` and `kViewSessionKey`;
   2. a view with 257 hidden tracks: `encodeViewSession` fails shell.view.too_large; a raw 4097-byte value: `setViewPreference` fails
      ws.service.view_value; each message from `viewNotSavedMessage` contains "view" and "the song itself is not affected";
   3. after the refusals: head, history length and event count unchanged; the view reads back as V1;
   4. version 2 saved by the person: stored; history grew by exactly 1; a 4096-byte value is accepted (inclusive limit).
B. (split, studio window slot) src/gui/studio_shell.cpp:2429: on an encode failure set `viewMessage_ = QString::fromStdString(
   shell::viewNotSavedMessage(code))` and show it in the status bar unless `lastOversized_` equals the same encoded attempt; the service
   path at 2437 uses the same function.

## Constitution Check

One workspace service; refusal stores nothing. PASS. Qt-free core for part A. PASS. Song kinds: workspace songs (service path) and untitled
or classic songs (studio settings path, part B only). PASS. Offline; no provider, spend or metric rows. PASS. GUI part split to the studio
window slot. Post-design: PASS.

## Project Structure

```text
include/midigenesis/shell/view_session.h
src/shell/view_session.cpp
tests/core_standalone/view_oversize_check.cpp
tests/shell.cmake
src/gui/studio_shell.cpp            (split B, studio window slot)
```

## Complexity Tracking

Part A about 1 h; part B about 30 min in the studio window slot.
