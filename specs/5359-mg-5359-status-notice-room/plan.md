# Implementation Plan: The status bar keeps room for a short notice

**Branch**: `feat/mg-5359-status-notice-room` | **Date**: 2026-12-29 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/5359-mg-5359-status-notice-room/spec.md`

## Summary

The fit of the status bar (`status_bar_fit.cpp`, MG-536 and MG-5287) shortens fields until the fields fit. It now also counts the notice, at
most half of the bar. When the short words are not enough, three status labels step aside in a fixed order: they get the width 0 but stay visible
for Qt, so Tab and screen readers still reach them. They come back when the notice ends, after ten seconds, or with the keyboard focus.

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: Qt 6 Widgets (GUI only; `mg_core` is not touched)

**Storage**: none

**Testing**: Qt Test, offscreen: `test_text_scale`, `test_status_bar_settles`

**Target Platform**: Windows x64 first; the same code on Linux and macOS

**Project Type**: desktop program

**Performance Goals**: the bar settles: at most 5 layouts in one second when left alone

**Constraints**: no new visible words; no change without a notice, except that waiting approvals stay whole

**Scale/Scope**: one bar, about ten fields

## Constitution Check

| Principle | Judgement |
|---|---|
| I Native toolchains | Pass: standard Qt, no platform code |
| II Local-first, offline | Pass: nothing is sent or read |
| III Modular engines | Pass: GUI layer only |
| IV MIDI correctness | Pass: no song data |
| V Proportionate verification | Pass: a red test first (c28f9b81f5), then the code |
| VI Honest quality | Pass: measured offscreen, where letters are wider than on the screen; no real window was looked at |
| VII Provenance, privacy | Pass: no text of a person is stored or logged |

Judged again after the design: no change.

## Project Structure

### Documentation (this feature)

```text
specs/5359-mg-5359-status-notice-room/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md, tasks.md
├── contracts/notice-room.md
└── checklists/requirements.md, notice.md
```

### Source Code (repository root)

```text
src/gui/status_bar_fit.h, status_bar_fit.cpp   the room for the notice, stepping aside, the ten seconds
src/gui/text_scale.cpp                         clippedText leaves out a label that stepped aside
src/gui/mainwindow.cpp                         the backup label takes part unless a backup failed
src/gui/storage_status.cpp                     takes part unless space is low
src/gui/transport_status.cpp                   takes part, last
src/gui/ai_activity_view.cpp                   no short word while approvals wait
tests/gui/test_text_scale.cpp                  the notice at four sizes
tests/gui/test_status_bar_settles.cpp          stepping aside, coming back, settling
tests/gui/test_ai_activity_view.cpp            the summary with a notice; approvals waiting stay whole
```

**Structure Decision**: all in the existing files; no new file, no CMake change.

## Complexity Tracking

No deviation from the constitution.
