# Implementation Plan: a velocity curve for a section

**Feature**: MG-1519 | **Date**: 2026-12-13 | **Spec**: spec.md

## Summary

A section gets the item `VELOCITY a TO b`. After ENERGY the compiler moves the velocities of each bar of each track so that their mean is the
value of the curve.

## Technical Context

C++20, Qt-free core library `mg_core`. No new dependency, no random numbers. Cost: one pass over the notes of a track in a section.

## Constitution Check

- Qt-free core: kept. Offline: nothing is sent. Same plan and seed give the same notes: yes.
- One score: the plan compiler makes the score as before; locked tracks and locked notes are not touched.
- Fixed hashes: the new code runs only when the new word is in the plan. Frozen plans, hashes and the grammar records of revisions 1 to 3 stay.

## Structure

- Language: include/midigenesis/mgl/ast.h, src/mgl/parser.cpp, src/mgl/ast_json.cpp, src/mgl/schema.cpp, src/mgl/format.cpp,
  src/mgl/grammar_export.cpp, src/mgl/coverage.cpp. The new words of MG-1409, 1478, 1519, 1465 and 1404 share one new grammar revision (4).
  No word becomes reserved, so old names stay allowed.
- The rule per track and bar: the value of the curve is a + (b - a) * i / (bars - 1) for bar i, a for one bar. The distances of the notes to their
  mean stay; when one would pass 1 or 127 all distances of the bar are made smaller by the same factor. Equal notes stay equal and the order stays.
  Notes before the section's first bar (an upbeat, MG-1478) are a group of their own with the start value.
- The call comes after ENERGY, VARIATION and DEVELOPMENT and before locked notes and patches are put in, so these keep their velocity.
- src/mgl/directives.cpp: `applyVelocityCurve`. src/mgl/compiler.cpp: the call after ENERGY. src/mgl/semantic.cpp: the range 1 to 127.
- tests: tests/core_standalone/mgl_heard_words_check.cpp, registered in tests/mgl/CMakeLists.txt.
