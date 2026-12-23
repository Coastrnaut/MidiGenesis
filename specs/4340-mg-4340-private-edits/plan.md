# Implementation Plan: Marked music stays marked (MG-4340)

**Branch**: `spec/mg-4303-private-marks` | **Date**: 2026-12-23 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4340-mg-4340-private-edits/spec.md`

Shared documents, not repeated here: [research](../4303-mg-4303-private-marks/research.md), [data model](../4303-mg-4303-private-marks/data-model.md),
[marks](../4303-mg-4303-private-marks/contracts/private-marks.md), [send gate](../4303-mg-4303-private-marks/contracts/send-gate.md),
[tests and planted faults](../4303-mg-4303-private-marks/contracts/route-tests.md), [the person's way](../4303-mg-4303-private-marks/quickstart.md).

## Summary

One function compares a song before and after a step. Notes keep their numbers when they move, so the marked range follows them. New notes that repeat marked music (same
steps and rhythm) get a mark. It runs where a version is stored, so every editor is covered. The two places that copy into another song call the same function with
the source song. A change of a marked part by an AI, role or assistant is refused at the same place.

## Technical Context

As in the [plan of MG-4303](../4303-mg-4303-private-marks/plan.md): C++20, Qt 6 for window and provider chain, CTest, no new dependency, no database table. A song without marks leaves the function at once.

## Constitution Check

Checked before and after the design; no violation. I and II: no new toolchain, core parts without Qt or network. III and VII: less leaves the program, and a
refusal starts nothing else. IV: MIDI bytes don't change. V: each test has a planted fault with a named log, stand-in providers only. VI: public texts change with
MG-4342 in the same batch.

## Project Structure

| File | Change |
|---|---|
| `include/midigenesis/core/private_marks.h`, `src/core/private_marks_follow.cpp` | follow moved music, mark copies, find changes of marked parts |
| `src/workspace/service.cpp`, `src/gui/document.cpp` | call it for each new version, in a workspace and in a song file |
| `src/arrange/song_from_source.cpp`, `src/gui/pianoroll_raster.cpp` | copies into another song |
| `src/mgl/format.cpp`, `src/mgl/decompiler.cpp`, `src/workspace/chart_project.cpp` and the chart export | the fixed line |
| export commands and the export window | the message; present marks for older versions and candidates |
| `src/workspace/midi_reimport.cpp` with its window and command | the question at import |
| `tests/core_standalone/private_marks_edits_check.cpp`, `private_export_check.cpp`, `private_answer_check.cpp` | tests |

## Complexity Tracking

Nothing to justify.
