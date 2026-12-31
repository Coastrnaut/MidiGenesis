# Implementation Plan: Cancel says when a request had already been sent

**Branch**: `feat/mg-4802-paid-answers-kept` | **Date**: 2026-12-26 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `/specs/4784-mg-4784-cancel-says-what-was-sent/spec.md`

## Summary

Each connection of the AI verbs reports, for a cancelled send, whether its request had left. The verb page and the sentence window put the sentence in front of today's words when it had. The sentence window also records the fact with the send, so that closing it later can say it. The AI song flow reads the same fact from the answer of its connection.

## Technical Context

**Language/Version**: C++20, Qt 6 Widgets for the windows

**Primary Dependencies**: `failedBeforeSending` (the existing rule for "nothing left"), the verb transports, the send events of the sentence window

**Storage**: one more field in the existing outcome event of a send; older events without it stay valid

**Testing**: window tests, offscreen, with stand-in connections in a temporary folder

**Target Platform**: Windows x64 of record; Linux and macOS development builds

**Project Type**: desktop program over a Qt-free core

**Performance Goals**: none

**Constraints**: requests, booking, outcome codes and texts before a send unchanged

**Scale/Scope**: about ten source files with small edits, three existing test files

## Constitution Check

- I Native toolchains: standard C++ and Qt. Pass.
- II Local-first, offline, deterministic core: no connection is added; the core part has no Qt. Pass.
- V Proportionate, honest verification: one test per window, planted faults. Pass.

Re-checked after the design: unchanged.

## Project Structure

### Documentation (this feature)

```text
specs/4784-mg-4784-cancel-says-what-was-sent/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/texts.md
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/ai/verbs.h                       # the sentence
include/midigenesis/ai/api_verb_route.h, src/ai/api_verb_route.cpp
src/gui/ai_verb_transport.h, api_verb_transport.cpp, cli_verb_transport.cpp
src/gui/ai_verb_panel.cpp                            # the verb page
src/gui/brief_editor.cpp                             # the sentence window
include/midigenesis/orchestration/chart_patch.h, src/orchestration/chart_repair.cpp
include/midigenesis/orchestration/sentence_song.h, src/orchestration/sentence_song.cpp
src/gui/ai_song_flow.h, ai_song_flow.cpp             # the plan request
tests/gui/test_mg4805_last_look.cpp, test_proof_e_gui.cpp, test_ai_song_flow.cpp; tests/qt/CMakeLists.txt
```

**Structure Decision**: existing files; the tests join the test programs that already hold the stand-ins for each window.

## Complexity Tracking

None.
