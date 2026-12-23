# Implementation Plan: Corrupt switcher preference with a pending project (MG-2483)

**Branch**: `feat/spec-ahead-2` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

Core part, test-only: a new Qt-free program tests/core_standalone/shell_switcher_pending_check.cpp, registered in
tests/shell.cmake after core.shell_switcher (~14) as `backlog.r8_210.ac01_corrupt_preference_pending_project`, linking mg_core.
It mirrors the studio startup order of src/gui/studio_shell.cpp ~2086-2096 without Qt:

1. `PresentationModel m; CommandDispatcher d(m);` add the five workspace commands exactly as the studio does
   (studio_shell.cpp:1625: `{workspaceActionId(w), label + " workspace", false, false}`) plus one song command
   `{"actionUndo", "Undo", true, true}` with a counting handler.
2. Nothing is published (serial 0: the pending project).
3. For each damaged kind (spec Clarifications) x {workspace only, level only, both}: `restoreLevel(savedLevel)`,
   `restoreWorkspace(savedWorkspace)`, `m.setLevel(level)`, `d.dispatch(workspaceActionId(ws), CommandSource::Script)`:
   ok; `m.workspace()` (and `m.level()`) is the fallback or the saved valid one; flags are exactly the damaged ones.
4. From each of the five sources, every workspace command is accepted with nothing published; `actionUndo` gives
   shell.command.no_song and its handler count stays 0.
5. `m.publish("w1-7-abc", &song)`: the workspace is unchanged; the view's revision is "w1-7-abc", the serial is the publish's,
   read-only false; then one dispatch per workspace still changes it in one interaction.

No product change is expected (restoreWorkspace/restoreLevel already fall back; workspace commands need no song). A failing
case is a finding fixed in src/shell/switcher.cpp or src/shell/commands.cpp.

Split **MG-2483-gui** (studio window slot): an offscreen QtTest that sets a damaged `shell/workspace` in a scratch QSettings,
starts StudioShell with no song, checks the status message "The saved workspace was not recognised; showing Compose." appears
once, the stored value is now "compose" after the restore applies, and opening a song afterwards keeps the workspace.

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: mg_core (shell presentation, dispatcher, switcher)

**Storage**: none (settings are simulated as text)

**Testing**: `^backlog\.r8_210\.`; rerun `^core\.shell_switcher$`

**Target Platform**: Windows x64 record; Linux, macOS

**Project Type**: library test

**Performance Goals**: under 10 s

**Constraints**: Qt-free; the gated shell_switcher_check.cpp is not edited

**Scale/Scope**: one test source, one CMake edit (core); one Qt test in the split

## Constitution Check

- Qt-free core test. PASS.
- Settings stay outside the song; switching never changes the song. PASS.
- No stored song data touched. PASS.

Re-check after design: PASS.

## Project Structure

```text
tests/core_standalone/shell_switcher_pending_check.cpp
tests/shell.cmake
```

## Complexity Tracking

None.
