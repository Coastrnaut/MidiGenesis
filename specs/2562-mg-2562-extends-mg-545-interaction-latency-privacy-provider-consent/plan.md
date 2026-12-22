# Implementation Plan: Panning a dense chord passage stays within the interaction budget (MG-2562)

**Branch**: `feat/r7-g006-privacy` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

A QtTest program `mg2562_pan_dense_chord` (mg_studio_tests) builds the dense chord song in code (7 tracks x 16 bars x 16
sixteenths x 8-note chords = 14,336 notes, pitches 36..91), shows it like the MG-545 bench (StudioDocument +
LayeredRollEditor + LayeredRollWidget, 1200 x 600, row height 8, zoom 1/13, top row 96), sends real `QWheelEvent`s through
`QCoreApplication::sendEvent` (Shift + angle delta for horizontal, plain for vertical) and times each until
`QWidget::render` has drawn the frame (a paint counter proves one frame per sample). The view's `viewport()` scroll
position proves the movement. A pure oracle judges samples (movement, frames, p95 <= 100 ms); planted inputs check the
oracle. The report is written as JSON into the working folder. No product change is planned.

## Technical Context

**Language/Version**: C++20, Qt 6 (Widgets, Test)

**Primary Dependencies**: mg_gui (LayeredRollWidget, LayeredRollEditor, StudioDocument), mg_core (stressFingerprint for the
content hash)

**Storage**: report file `mg2562_pan_dense_chord.json` in the CTest working folder (build tree)

**Testing**: CTest `backlog.r8_289.ac01`, runner mg_studio_tests, RUN_SERIAL, offscreen, TIMEOUT 300

**Target Platform**: Windows x64 of record; Linux, macOS dev

**Project Type**: desktop application; test-only change

**Performance Goals**: p95 <= 100 ms per pan step, frame drawn

**Constraints**: real events and the real paint path; no estimate; no network

**Scale/Scope**: one test program, one CTest name; Qt-only, so no core-step row

## Constitution Check

- V Proportionate verification and honest measurement: real events, real paint, measured times, effect checks. PASS
- II Qt-free core: the test lives in the Qt suite; no core change. PASS
- Offline: no network. PASS

Post-design re-check: PASS.

## Project Structure

```text
tests/gui/mg2562_pan_dense_chord_test.cpp   # new QtTest
tests/privacy_provider_r7.cmake             # backlog.r8_289.ac01 (Qt guard, RUN_SERIAL)
```

**Structure Decision**: beside the group's other Qt test; registered in the group's file.

## Complexity Tracking

None.
