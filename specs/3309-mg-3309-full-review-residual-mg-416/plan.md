# Implementation Plan: MG-3309 Full-review residuals near MG-416

**Branch**: `feat/r7-g114-studio-window` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

Offscreen checks that a Space-held audition stops on focus loss and destruction, that the late release sends nothing
and that the next press auditions again, on the layered roll's piano keyboard and on the key audition strip; a planted
keyboard with the focus-loss stop reverted must fail. Product code changes only if a check fails.

## Technical Context

**Language/Version**: C++20, Qt 6.11 Widgets (test only)
**Primary Dependencies**: gui::PianoKeyboardWidget with roll::RecordingAudition (MG-416 rig); gui::KeyAuditioner and the
studio's key strip through MainWindow (MG-520 rig)
**Storage**: none
**Testing**: new `tests/gui/test_held_space_stop.cpp`, registered as backlog.mg_3309.*
**Target Platform**: Windows x64 offscreen
**Project Type**: desktop application
**Performance Goals**: n/a
**Constraints**: no menu item, shortcut or stored format change; mg_core untouched
**Scale/Scope**: 1 test file, registration

## Constitution Check

- Qt-free core: untouched. PASS
- Offline, no provider: audition is local; offscreen, no audio device. PASS
- Evidence honesty: planted variant reverts the stop in a subclass only inside the test. PASS

## Project Structure

```text
tests/gui/test_held_space_stop.cpp   slots heldSpaceStops, heldSpaceStopsPlanted
tests/qt/CMakeLists.txt              backlog.mg_3309.ac01, ac01_planted
```

## Complexity Tracking

None.
