# Implementation Plan: controller curves per section

**Feature**: MG-1465 | **Date**: 2026-12-13 | **Spec**: spec.md

## Summary

The block that a track has for one section (`IN name { ... }`) gets `CC n = a TO b`. The compiler writes the controller events into the track
before PATCH, and the MIDI export writes them as it does today.

## Technical Context

C++20, Qt-free core library `mg_core`. No new dependency, no random numbers. Cost: at most eight events per quarter note and curve.

## Constitution Check

- Qt-free core: kept. Offline: nothing is sent. Same plan and seed give the same notes: yes.
- One score: the plan compiler makes the score as before; locked tracks and locked notes are not touched.
- Fixed hashes: the new code runs only when the new word is in the plan. Frozen plans, hashes and the grammar records of revisions 1 to 3 stay.

## Structure

- Language: include/midigenesis/mgl/ast.h, src/mgl/parser.cpp, src/mgl/ast_json.cpp, src/mgl/schema.cpp, src/mgl/format.cpp,
  src/mgl/grammar_export.cpp, src/mgl/coverage.cpp. The new words of MG-1409, 1478, 1519, 1465 and 1404 share one new grammar revision (4).
  No word becomes reserved, so old names stay allowed.
- The rule: positions on a grid of an eighth of a quarter note from the section's start; the value at each is the rounded straight line from the start
  to the end value over the positions inside the section; an event is written when the value differs from the one before. The last position
  always has the end value. A section shorter than two positions has only the end value's event at its start.
- Step 7 of the compiler puts exact notes and events in afterwards: an exact event at the same beat replaces the one of the curve, and a PATCH
  that clears controls clears the curve in its bars. Making a region again replaces notes only and leaves controller events.
- src/mgl/directives.cpp: `controllerCurve`. src/mgl/compiler.cpp: the call before the patches, not for locked tracks. src/mgl/arrangement.cpp: the checks.
- tests: tests/core_standalone/mgl_heard_words_check.cpp, registered in tests/mgl/CMakeLists.txt.
