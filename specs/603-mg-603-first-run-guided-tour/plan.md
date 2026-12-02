# Implementation Plan: MG-603 First-run guided tour

**Branch**: `603-mg-603-first-run-guided-tour` | **Date**: 2026-12-02 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/603-mg-603-first-run-guided-tour/spec.md`

## Summary

A seven-step, describe-only tour. The rules (steps, per-user state codec, offer and transition rules, step
navigation) live in the Qt-free core (`include/midigenesis/shell/guided_tour.h`, `src/shell/guided_tour.cpp`) and are
tested by a core-standalone check in every preset. The Studio 2.0 shell gets a non-modal `GuidedTourDialog`
(`src/gui/guided_tour.{h,cpp}`), a Help > Guided tour... command (`actionGuidedTour`) and a one-time opt-in "Take a
short tour" button on the MG-586 start screen. An offscreen keyboard-only Qt test covers completion, skipping, no
repeat across restarts, Help restart, the start-screen offer and declining, accessible names and no network object.

## Technical Context

**Language/Version**: C++20 (MSVC, /W4 /WX), Qt 6 Widgets for the dialog

**Primary Dependencies**: mg_core (Qt-free rules), Qt Widgets/Test (dialog and test), existing StudioShell settings and theme palette

**Storage**: per-user QSettings key `ui/guidedTour/state` (values `not_seen | declined | skipped | completed`)

**Testing**: `core.shell_guided_tour` (core-standalone, all presets) and `test_guided_tour` (tests/gui glob, offscreen, RUN_SERIAL); existing `test_start_screen` must stay green

**Target Platform**: Windows x64

**Project Type**: desktop application feature

**Performance Goals**: none claimed (no timing benchmark)

**Constraints**: describe only (no song, layout, provider or network change); mg_core stays Qt-free; minimal studio_shell hook (one command, one factory, one accessor); classic shell unchanged

**Scale/Scope**: 7 steps; 3 new source files, 1 new header, 2 test files; small edits to studio_shell and start_screen

## Constitution Check

| Principle | Status |
|---|---|
| I Native Windows toolchain | Pass: MSVC/CMake/Qt 6 Widgets |
| II Offline deterministic core | Pass: rules in mg_core without Qt; the tour creates no network object (asserted) |
| III Safe optional integrations | Pass: the tour never runs the connection flow; it only names how to connect |
| V Test-first evidence | Pass: red-phase build/test log before implementation; offscreen keyboard-only tests |
| VI Honest claims | Pass: no usability claim; automation is not user research |
| VII Privacy | Pass: state is a per-user preference, never in the song workspace or archive |
| Studio 2.0 durable composition | Pass: no workspace write |

Re-check after design: unchanged (pass).

## Project Structure

### Documentation (this feature)

```text
specs/603-mg-603-first-run-guided-tour/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/guided-tour.md
├── checklists/requirements.md, checklists/review.md
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/shell/guided_tour.h          # Qt-free rules (new)
src/shell/guided_tour.cpp                        # (new, globbed into mg_core)
src/gui/guided_tour.h, src/gui/guided_tour.cpp   # GuidedTourDialog (new)
src/gui/studio_shell.{h,cpp}                     # Help command, openGuidedTour(), guidedTour()
src/gui/start_screen.{h,cpp}                     # opt-in offer button, decline on close
tests/core_standalone/shell_guided_tour_check.cpp
tests/round4_docs.cmake                          # core test registration + RUN_SERIAL for test_guided_tour
tests/gui/test_guided_tour.cpp
```

**Structure Decision**: follows the MG-586 split (Qt-free rules + dialog + shell hook).

## Complexity Tracking

None.
