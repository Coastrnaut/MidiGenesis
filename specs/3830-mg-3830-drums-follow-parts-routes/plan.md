# Implementation Plan: Drums that follow the parts in the tools and the window

**Branch**: `feat/g-engines-4` | **Date**: 2026-12-21 | **Spec**: [spec.md](spec.md)

## Summary

The rule exists as one field of the song request (MG-2073). This feature sets that field on two more routes: the tool
`song.compose_draft` and the studio's composition dialog, including the dialog's two model-planned ways. No musical code changes.

## Technical Context

**Language/Version**: C++20, Qt 6 Widgets for the window only

**Primary Dependencies**: none new

**Storage**: the existing stored request (`drumsFollowParts`, written only when on)

**Testing**: CTest. `backlog.cap_0477c.drums_follow_parts_routes` (tool, runs without Qt) and `backlog.cap_0477c.drums_follow_parts_routes_window` (offscreen window with mock model adapters)

**Target Platform**: Windows x64 first; Linux and macOS as they are

**Project Type**: desktop program with command line and tool servers

**Performance Goals**: none; one extra pass over the notes, as with the command

**Constraints**: unchanged output without the rule; nothing sent to a model changes

**Scale/Scope**: one tool field, one switch, two function parameters, two tests, two doc pages

## Constitution Check

| Rule | Result |
|---|---|
| Qt-free core | Pass: the tool part lives in the Qt-free tool library, the switch in the window library |
| Offline by default, no silent resend | Pass: no request to a model is added or changed; the tests use mock adapters |
| Proposals only | Pass: the tool still writes draft candidates only, with the same permission |
| Old output unchanged | Pass: the field is off by default on both routes and tested |
| Evidence is honest | Pass: tests compare notes with the engine's own song and include a planted route that ignores the switch |

Checked again after the design below: no change.

## Project Structure

### Documentation (this feature)

`spec.md`, `plan.md`, `research.md`, `data-model.md`, `quickstart.md`, `contracts/routes.md`, `checklists/`, `tasks.md`

### Source Code (repository root)

```text
src/mcp/tools/song_workspace_tools.cpp    field drums_follow_parts, result note
src/gui/panels.h, panels.cpp              switch in the composition dialog, set in request()
src/gui/mainwindow.h, mainwindow.cpp      the two model-planned ways take the switch
tests/core_standalone/drums_follow_parts_tool_check.cpp   tool route
tests/revision_route.cmake                its registration
tests/gui/test_provider_entrypoints.cpp          window route (three ways)
tests/qt/CMakeLists.txt                   its registration
tests/cli/studio/toolsafety/census.golden.json            the tool's schema hash
docs/mcp/README.md, docs/cli/README.md, docs/guides/ai-composer.md, docs/guides/engines.md
```

**Structure Decision**: extend existing files; the only new source file is the tool test.

## Complexity Tracking

None.
