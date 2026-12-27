# Implementation Plan: Claude Code stays off while its settings file cannot be read

**Branch**: `feat/mg-4790-unreadable-files-kept` | **Date**: 2026-12-25 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4793-mg-4793-unreadable-cli-route-kept/spec.md`

## Summary

The Claude Code route keeps the reason why its settings file cannot be read. Every action that would write the file reads it again
first and is refused with that reason. The write itself looks once more, so a file that another program changed is not lost. The
studio window names the problem at the start, and the "is Claude Code chosen" question also says yes while the answer is unknown.

## Technical Context

**Language/Version**: C++20 (MSVC, GCC, Apple Clang)

**Primary Dependencies**: Qt 6 Core and Widgets; the Qt-free JSON reader of mg_core

**Storage**: `claude-cli/cli-route.json`, schema `mg.studio_cli_route/1`, format unchanged

**Testing**: QtTest offscreen: `test_claude_cli_settings_unreadable` (route), `test_mg4793_unreadable_cli_route` (window), and the
existing Claude Code tests; only the stand-in for the claude program is started

**Target Platform**: Windows x64; Linux and macOS as development platforms (no platform code)

**Project Type**: desktop application

**Performance Goals**: one more small file read for each action of the person; none while a song plays

**Constraints**: offline default; no silent switch to another AI; no credential is read or shown

**Scale/Scope**: 1 route class, 5 studio files with a few lines each, 2 new tests

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

| Principle | Result |
|---|---|
| I. Native toolchains | Pass: no platform code |
| II. Local-first, deterministic core | Pass: mg_core is not changed |
| III. Modular engines, safe integrations | Pass: the feature only refuses more; no silent switch |
| IV. Verified MIDI correctness | Pass: no musical data |
| V. Proportionate, honest verification | Pass: one plant for each guarded rule |
| VI. No unsupported claims | Pass |
| VII. Privacy | Pass: a path on this computer and a setting's name; a doubtful consent does not count |

After design: unchanged, no violation.

## Project Structure

### Documentation (this feature)

```text
specs/4793-mg-4793-unreadable-cli-route-kept/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md, tasks.md, converge.md
├── contracts/cli-route-refusals.md
└── checklists/requirements.md, money-guard.md
```

### Source Code (repository root)

```text
include/midigenesis/qt/cli_studio_route.h, src/qt/cli_studio_route.cpp   the reading, the refusals, the look before writing
src/gui/ai_connection_wiring.cpp                                         the notification at the start
src/gui/cli_route_settings_panel.cpp                                     the reason in the Claude Code settings
src/gui/cli_verb_transport.cpp                                           "chosen, or perhaps chosen"
src/gui/studio_shell.cpp, src/gui/factory_ask_view.cpp                   the reason in Create and in a song batch
tests/qt/test_claude_cli_settings_unreadable.cpp                         registered by the tests/qt file pattern
tests/gui/test_mg4793_unreadable_cli_route.cpp                           registered by the tests/gui file pattern
```

**Structure Decision**: all rules live in the route class, the only writer of the file; the window only shows its answer.

## Complexity Tracking

No violations.
