# Implementation Plan: No request without a record of its end

**Branch**: `feat/mg-5228-claude-code-send-record` | **Date**: 2026-12-29 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `/specs/5228-mg-5228-claude-code-send-record/spec.md`

## Summary

The Claude API route keeps a record line that couldn't be saved, saves it before the next send, and refuses the send while it can't. The Claude Code route saves a start record directly before the
start, and its call record names that start. When a song is opened, a start without an end that isn't running is named once.

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: Qt 6 in the Claude Code route and the studio; no new one

**Storage**: a new file `started.jsonl` beside `calls.jsonl` of the Claude Code route; one new field `start_id` in its call record

**Testing**: the standalone route test of the Claude API; QtTest offscreen for the window; a child process ended by force for the real stop; stand-ins only

**Target Platform**: Windows x64 (record), Linux x64, macOS arm64

**Project Type**: desktop application

**Performance Goals**: one more line per Claude Code call; at the opening of a song the start records of all songs are read, one small file each, to find calls without a song folder, and the call records only when it holds a start

**Constraints**: the route of the Claude API stays free of Qt; no new kind of line in `calls.jsonl`, because `studio proof-d record` refuses it

**Scale/Scope**: about 60 lines in the Claude API route, about 130 in the Claude Code route, about 40 in the studio

## Constitution Check

*GATE: passed before research and after the design.*

| Principle | How it is met |
|---|---|
| I Toolchains | C++ and CMake only |
| II Local-first, Qt-free core | nothing is sent; the kept lines are in the Qt-free route |
| III Privacy and no silent send | the start record holds no text; nothing is sent again; the notice says so |
| V Honest verification | a real stop by force; nothing is called red or green without a log |

## Project Structure

### Documentation (this feature)

```text
specs/5228-mg-5228-claude-code-send-record/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md, tasks.md
├── contracts/records-and-words.md
└── checklists/
```

### Source Code (repository root)

```text
include/midigenesis/ai/api_verb_route.h, src/ai/api_verb_route.cpp      kept lines: keep, save, refuse
src/gui/api_verb_transport.cpp                                          the look before the questions; the word beside the answer
include/midigenesis/qt/cli_studio_route.h, src/qt/cli_studio_route.cpp  start record, running mark, reader and text of the notice
src/gui/ai_connection.h, .cpp, ai_connection_wiring.h, .cpp             the folder of the Claude Code route; its kept record at the opening
src/gui/mainwindow.h, src/gui/mainwindow.cpp                            the notice at the opening; the last try at the close
tests/ai/budget/api_verb_route_check.cpp                                kept lines
tests/gui/test_mg5228_send_records.cpp, tests/qt/CMakeLists.txt         window, start record, real stop
docs/guides/privacy-security.md, docs/guides/ai-composer.md             the new file; what a person sees
```

**Structure Decision**: each route keeps its own records. No shared layer is added for two callers with different files.

## The change, step by step

1. Claude API route: every line about a call after its send goes through one function. It saves the kept lines of that record first, then the new one; what fails is kept in the program, by record file.
2. `send` and `resend` save the kept lines first. A line that still can't be saved refuses with `route.api.record_unwritable`. The transport asks before its questions, so no consent question comes either.
3. Claude Code route: at the start of `send` a new id and a named lock for it; in the last step before the start the start record; at the end `start_id` in the call record. A refusal between the two writes
   "not started".
4. Opening a song: save what is kept, read the starts, take off those with an end, take off those whose lock is held, read the ends once more, show the rest, note "told".

## Complexity Tracking

No violation to justify.
