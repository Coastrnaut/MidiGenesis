# Implementation Plan: A typed limit is stored when the typing is finished

**Lead decision 2026-12-23 (gate MG-1807, trial 3)**: 39 of 39 planted faults were caught (C:/GIT/MidiGenesis-tmp/mg4379-work/logs/plant-*.log), and every one of the 54 cases of MG-4379 and MG-4396 was red with a plant; that replaces the red runs on the old code. The green run is trial 3 (9aa95966ed).

**Branch**: `feat/mg-4379-lost-setting-is-no-permission` | **Date**: 2026-12-23 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4396-mg-4396-typed-limit-is-stored-when-finished/spec.md`

## Summary

Six number fields store at every key press: three in the Provider studio, three on the Models page. One small helper makes such a field report
its number only at the end of the typing, and keeps a switch to another program or a message box from ending it. The three buttons beside
the Provider studio's limits first take the number that is still in the field. All other number fields are read at a button press already;
[research.md](research.md) lists each of them.

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: Qt 6.11.1 Widgets; no new dependency

**Storage**: the person's settings, unchanged in form

**Testing**: Qt Test in `mg_studio_tests`, one CTest name for each case (`backlog.mg_4396.*`); real key presses into the field

**Target Platform**: Windows x64; Linux and macOS build the same code

**Project Type**: desktop program

**Performance Goals**: fewer writes than today (one for each number instead of one for each key)

**Constraints**: no network and no provider in a test; never the person's settings

**Scale/Scope**: 6 fields changed, 3 buttons, 1 helper file

## Constitution Check

| Rule | Result |
|---|---|
| Core never links Qt | Kept: only `src/gui` changes |
| Offline by default, no silent fallback, no resend | Not touched; a limit is never looser for a moment |
| Credentials | Not touched |
| Specs, tests, evidence | Test first, red on the old code, one planted fault for each repair |

No violation. After the design: unchanged.

## Project Structure

```text
specs/4396-mg-4396-typed-limit-is-stored-when-finished/
├── spec.md  plan.md  research.md  quickstart.md  tasks.md
└── checklists/requirements.md, limits.md

src/gui/typed_limit.h                    # new: the helper
src/gui/provider_studio.cpp, .h          # three limits, the transcript time, takeTypedLimits before the buttons
src/gui/panels.cpp                       # three limits of the Models page
tests/gui/test_mg4396_typed_limits.cpp   # the cases
docs/guides/ai-composer.md               # one sentence
```

No data model (nothing stored changes its form) and no contract (no outer interface changes).

**Structure Decision**: the helper is a file of its own beside `typed_again.h` (MG-4318), which handles the same number typed again.

## Complexity Tracking

No violation to justify.
