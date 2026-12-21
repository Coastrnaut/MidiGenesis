# Implementation Plan: Theme and hook recurrence read from the notes (MG-3831)

**Branch**: `feat/g-open-points` | **Date**: 2026-12-21 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/3831-mg-3831-theme-recurrence-from-notes/spec.md`

## Summary

A new read-only report, `mg.hook_recurrence/1`, finds the places where a recorded theme, the declared hook or an unnamed figure is played, from the notes alone. A hand mark of the hook is stored in the song's metadata. Two studio commands (one reads, one marks) and two window actions reach it. No metric, no existing report and no stored song changes.

## Technical Context

**Language/Version**: C++20 (MSVC, GCC, Apple Clang)

**Primary Dependencies**: `mg_core` (score, theory, findings); the studio command registry; Qt Widgets for the two window actions only

**Storage**: one metadata entry of the song, `hook.mark`

**Testing**: CTest; one Qt-free check program with one case per acceptance point; a studio command test; a window test

**Target Platform**: Windows x64 (record), Linux x64 and macOS arm64 (development)

**Project Type**: desktop application with command line and core library

**Performance Goals**: a 200-bar song with 16 parts in under one second

**Constraints**: Qt-free core, offline, deterministic, no change of CHART-read metrics (decision 325)

**Scale/Scope**: one core module (about 350 lines), two commands, two actions

## Constitution Check

- I Native toolchains: no platform code. Pass.
- II Local-first, deterministic: the report uses the song only; no random numbers, no clock. Pass.
- III Modular engines: the module sits in analysis and reads core and theory. Pass.
- IV Verified MIDI: nothing is written to MIDI. Pass.
- V Honest verification: one test per acceptance point, each with its planted failure run. Pass.
- VI Honest quality: the report counts and compares; it gives no judgement. Pass.
- VII Provenance: no third-party code or data. Pass.

Checked again after the design: unchanged.

## Project Structure

### Documentation (this feature)

```text
specs/3831-mg-3831-theme-recurrence-from-notes/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md, tasks.md
├── contracts/hook-recurrence.md
└── checklists/requirements.md, recurrence.md
```

### Source Code (repository root)

```text
include/midigenesis/analysis/hook_recurrence.h   # new: report, mark, JSON
src/analysis/hook_recurrence.cpp                 # new
src/cli/studio/studio_song_measure.cpp           # `studio melody recurrence` (read)
src/cli/studio/studio_edit.cpp                   # `studio edit hook` (writes the mark)
src/gui/mainwindow.cpp                           # Edit > Mark selection as hook, Edit > Remove hook mark
tests/core_standalone/hook_recurrence_check.cpp  # new: ac02..ac06
tests/core/CMakeLists.txt                        # registration
docs/cli/README.md                               # the two commands
```

**Structure Decision**: the existing single project; one new analysis module.

## Complexity Tracking

No violation to justify.
