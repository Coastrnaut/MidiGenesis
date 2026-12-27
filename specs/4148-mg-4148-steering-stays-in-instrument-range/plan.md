# Implementation Plan: "Lower" and "higher" stay in the range of the instrument

**Branch**: `fix/mg-4131-tuned-range` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4148-mg-4148-steering-stays-in-instrument-range/spec.md`

## Summary

`edit::regenerate` writes new notes into the usual range of the role. With a steering choice it now uses the range that the proposal
check uses (`theory::noteRangeInSong`, MG-4131), narrowed by the range of the role when both share an octave. The dialog's status line
names a refusal instead of "Nothing would change".

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets)

**Primary Dependencies**: Qt 6 Widgets (dialog only); theory, generators and orchestration are Qt-free

**Storage**: none; no record changes

**Testing**: CTest; Qt-free core check over the offline action (the same service as the dialog), Qt Test offscreen for the window

**Target Platform**: Windows x64 (record), Linux and macOS development

**Project Type**: desktop application with a Qt-free core

**Performance Goals**: one more lookup per regenerated track; nothing measurable

**Constraints**: `theory::instrumentForTrack` and every unsteered result stay as they are

**Scale/Scope**: 2 product source files plus one method, 2 test files

## Constitution Check

- I Native toolchains: unchanged. PASS
- II Local-first, deterministic core: a fixed rule, same seed gives the same notes. PASS
- III Optional integrations safe: nothing is sent; the model route only passes the choice on as before. PASS
- IV MIDI correctness: unsteered notes, lead parts and committed plans are the same (SC-003, SC-004). PASS
- V Proportionate verification: 30 cases, 50 pinned lead cases, the window, planted faults. PASS
- VI Honest claims: "not reached" stays in the preview when the instrument ends. PASS
- VII Provenance and privacy: no new data. PASS

Checked again after the design: no change.

## Project Structure

### Documentation (this feature)

```text
specs/4148-mg-4148-steering-stays-in-instrument-range/
├── plan.md, research.md, data-model.md, quickstart.md, tasks.md, analysis.md
├── contracts/steering-range.md
└── checklists/
```

### Source Code (repository root)

```text
src/generators/edit.cpp                                        range of a steered track
include/midigenesis/orchestration/contextual_actions.h, src/orchestration/contextual_actions.cpp   nothingText of a preview
src/gui/context_action_dialog.cpp                              the status line
tests/core_standalone/steering_range_check.cpp (in tests/ai_actions.cmake)
tests/gui/test_mg4148_steering_range.cpp (in tests/qt/CMakeLists.txt)
```

**Structure Decision**: the rule is a small function in `edit.cpp`, the only writer of steered notes. The sentence of the status line is
built in the Qt-free preview, so it can be checked without a window.

## Complexity Tracking

None.
