# Implementation Plan: The usage is shown before a send (MG-4439)

**Branch**: `feat/mg-4436-4438-shown-offline` | **Date**: 2026-12-23 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4439-mg-4439-usage-is-shown-before-send/spec.md`

## Summary

The send window reads the usage on a thread of its own when it is shown for the first time, if the song has a consent. A press of **Send** never
sends on a reading it took itself. The reader of the route can be told to stop. The guard is not touched.

## Technical Context

**Language/Version**: C++20, Qt 6 Widgets

**Primary Dependencies**: none added

**Storage**: a stopped reading is one line in the usage log, as every reading; no new file

**Testing**: `test_cli_send_preview` (the window), `test_verb_reply_kept` (the main window, the person's way), `test_claude_cli_usage_reader` (the
reader); the program behind Claude Code is a stand-in

**Target Platform**: Windows x64 is of record; Linux and macOS share the code

**Project Type**: desktop program

**Performance Goals**: the window stays usable while the usage is read; a stop takes at most 5 seconds

**Constraints**: consent before the first start of Claude Code; readings of one login take turns; the consent text stays

**Scale/Scope**: one window, one function of the route, one guide

## Constitution Check

*GATE: checked before Phase 0 and again after Phase 1.*

- II, Qt-free core: the core is not touched. PASS
- III, offline default and consent: no program starts before the consent; Offline and Local only end a reading as before. PASS
- V, honest verification: stand-ins only; every behaviour has a planted fault. PASS
- VI, no unsupported claims: what the consent promises becomes true. PASS

## Project Structure

### Documentation (this feature)

```text
specs/4439-mg-4439-usage-is-shown-before-send/
├── plan.md  research.md  data-model.md  quickstart.md
├── contracts/send-window.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
src/gui/cli_send_preview.h, src/gui/cli_send_preview.cpp                    the window
include/midigenesis/qt/cli_studio_route.h, src/qt/cli_studio_route.cpp      a reading can be stopped; one at a time per route
docs/guides/privacy-security.md
tests/gui/test_cli_send_preview.cpp, tests/gui/test_verb_reply_kept.cpp, tests/gui/test_proof_d_cases.cpp
tests/qt/test_claude_cli_usage_reader.cpp
```

**Structure Decision**: no new file. The window uses the same pattern for the reading as for the send (a thread and a timer that looks for its end).

## Complexity Tracking

None.
