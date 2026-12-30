# Implementation Plan: Earlier sends from every place

**Branch**: `feat/mg-5354-earlier-sends-everywhere` (on feat/mg-5228-claude-code-send-record) | **Date**: 2026-12-29 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `/specs/5354-mg-5354-earlier-sends-every-place/spec.md`

## Summary

One Qt-free function collects the earlier sends of a song from its store, its folder and the studio's data folder. A place that can't be read is added by name instead of ending the search. The window and
the command line give it the data folder. The New song window notes in the start record of Claude Code which song its calls went into.

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: no new one; the readers are Qt-free

**Storage**: reads the song's store, `calls.jsonl` and `started.jsonl` of Claude Code, `calls.jsonl` and `song-stored` of the Claude API; adds one event `song_stored` to `started.jsonl`

**Testing**: a Qt-free check of the readers; QtTest offscreen for the window and the New song window; the command line check; stand-ins only

**Target Platform**: Windows x64 (record), Linux x64, macOS arm64

**Project Type**: desktop application with a command line

**Performance Goals**: at the opening of the dialog and after each change of a mark: the records of this song, and one small look into each other song's folder for calls of the New song window

**Constraints**: `mg_core` stays free of Qt; nothing is written while reading

**Scale/Scope**: about 150 lines in the core, about 40 in the studio, 3 on the command line

## Constitution Check

*GATE: passed before research and after the design.*

| Principle | How it is met |
|---|---|
| I Toolchains | C++ and CMake only |
| II Local-first, Qt-free core | the readers are in `mg_core` without Qt; nothing is sent |
| III Privacy and no silent send | the notice becomes truer; the new line holds a song number only |
| V Honest verification | stand-ins; nothing is called red or green without a log |

## Project Structure

### Documentation (this feature)

```text
specs/5354-mg-5354-earlier-sends-every-place/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md, tasks.md
├── contracts/notice.md
└── checklists/
```

### Source Code (repository root)

```text
include/midigenesis/workspace/private_present.h, src/workspace/private_present.cpp   the collector and the notice
include/midigenesis/ai/api_verb_route.h, src/ai/api_verb_route.cpp                   the recorded calls of one song, also those of the New song window
include/midigenesis/qt/cli_studio_route.h, src/qt/cli_studio_route.cpp               the line that names the stored song
src/gui/document.h, src/gui/document.cpp, src/gui/mainwindow.cpp                     the data folder; a song without a folder
src/gui/ai_new_song_window.cpp                                                       names the stored song in both records
src/cli/studio/studio_private.cpp                                                    the data folder of the command line
tests/core_standalone/earlier_sends_check.cpp, tests/private_marks.cmake             readers and gaps
tests/gui/test_mg5354_earlier_sends.cpp, tests/qt/CMakeLists.txt                     sends of the panel and of the New song window
tests/gui/test_private_marks_panel.cpp, tests/cli/studio/private_marks_cli_check.cpp existing tests with a data folder of their own
docs/cli/README.md (or the page of `studio private`)                                 which folders the command reads
```

**Structure Decision**: the reader of Claude Code's records is in the core, because the command line has no Qt. It knows the two file forms only; writing stays in the route.

## Complexity Tracking

No violation to justify.
