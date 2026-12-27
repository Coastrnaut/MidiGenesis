# Implementation Plan: A network mode that was not chosen is not shown as Offline (MG-4436)

**Branch**: `feat/mg-4436-4438-shown-offline` | **Date**: 2026-12-23 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4436-mg-4436-mode-not-chosen-is-not-shown-as-offline/spec.md`

## Summary

The list has no selected entry before a choice and shows a text of its own. One function decides what the list shows. The messages that call an
unchosen mode "offline" get true words. Nothing that decides about a send is touched.

## Technical Context

**Language/Version**: C++20, Qt 6 Widgets

**Primary Dependencies**: none added

**Storage**: unchanged; `network/mode` is stored by the first pick, as today

**Testing**: `test_unchosen_network_mode` (main window, stand-in for Claude Code); the tests of the areas around it

**Target Platform**: Windows x64 is of record; Linux and macOS share the code

**Project Type**: desktop program

**Performance Goals**: none

**Constraints**: display only; must fit MG-4379, which is not merged here

**Scale/Scope**: one list, six messages, two guides

## Constitution Check

*GATE: checked before Phase 0 and again after Phase 1.*

- II, Qt-free core: the core is not touched. PASS
- III, offline default and consent: unchanged; the display becomes true. PASS
- V, honest verification: stand-ins only; the tests also check what is sent and refused. PASS
- VI, no unsupported claims: a claim that was untrue goes away. PASS

## Project Structure

### Documentation (this feature)

```text
specs/4436-mg-4436-mode-not-chosen-is-not-shown-as-offline/
├── plan.md  research.md  data-model.md  quickstart.md
├── contracts/texts.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
src/gui/panels.h, src/gui/panels.cpp        the list, the sentence above it, three messages
src/gui/mainwindow.cpp                      "Offline stopped the run" only for a chosen Offline
src/gui/ai_connection.cpp                   one message
src/qt/netpolicy.cpp                        one message
docs/guides/ai-composer.md, docs/guides/privacy-security.md
tests/gui/test_unchosen_network_mode.cpp, tests/gui/test_offline_stops_claude_code.cpp, tests/gui/test_studio.cpp
```

**Structure Decision**: no new file. The state "a mode was chosen" exists already (MG-4110) and is used.

## Complexity Tracking

None.
