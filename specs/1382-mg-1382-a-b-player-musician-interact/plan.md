# Implementation Plan: Compare and accept with the keyboard alone

**Branch**: `feat/b1000-studio-1` | **Date**: 2026-12-12 | **Spec**: [spec.md](spec.md)

## Summary

Give the A/B panel a play, a stop and an accept shortcut beside the existing switch shortcut, an accept button, a line that names the keys, and an outcome line. The Compare dock does the acceptance with the existing whole-song selective acceptance on the person's branch, after a question.

## Technical Context

**Language/Version**: C++20 (MSVC)

**Primary Dependencies**: Qt 6 Widgets for the panels only; every rule and calculation is Qt-free

**Storage**: one new version and one decision through the existing acceptance; no new record kind

**Testing**: Qt Test (offscreen) and Qt-free check programs; written, run deferred to the final test run

**Target Platform**: Windows x64; the code holds no platform branch

**Project Type**: desktop application

**Performance Goals**: no noticeable wait in the studio window; long work runs off the window's thread

**Constraints**: offline; keys act only inside the panel; nothing is written before Yes

**Scale/Scope**: four shortcuts, one button, two lines of text

## Constitution Check

- I (native toolchains): C++ only, in existing targets. Pass.
- II (offline, deterministic core): no provider call; equal input gives equal output. Pass.
- III (modules): rules and calculations in `mg_core`, widgets in the studio library. Pass.
- IV (MIDI correctness, locks): the acceptance uses the existing checks for locks, newer edits and conflicts. Pass.
- V (test first): tests are written with the code; the run is deferred by the owner's rule of 2026-12-12. Pass, run open.
- VI (honest results): the question and the outcome state what was found, not more. Pass.
- VII (privacy, provenance): nothing leaves the computer; the decision is recorded as the person's. Pass.

Re-checked after design: no violation.

## Project Structure

```text
src/gui/ab_audition_panel.h/.cpp     # shortcuts, accept button, key line, outcome line
src/gui/compare_dock.h/.cpp          # person's branch, question, acceptance, signal after a new version
src/gui/studio_shell.cpp             # supplies the person's branch and shows the new version
tests/gui/test_ab_audition.cpp       # keyboardAccept and refusals
tests/qt/CMakeLists.txt              # registers gui.ab_audition.keyboard_accept
docs/lab/engineering/rounds/round3/ux/keyboard.md   # three new shortcut rows
```

**Structure Decision**: extend the existing panel and dock; no new file.

## Complexity Tracking

No violation.
