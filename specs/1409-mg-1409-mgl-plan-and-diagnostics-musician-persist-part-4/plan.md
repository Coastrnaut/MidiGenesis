# Implementation Plan: move a motif by scale steps

**Feature**: MG-1409 | **Date**: 2026-12-13 | **Spec**: spec.md

## Summary

A new move `DIATONIC n` stands beside `TRANSPOSE n` (text) and `{op: diatonic, steps: n}` (JSON). The step rule is the one that
DEVELOPMENT SEQUENTIAL already uses. A check in the theme resolver compares the notes before and after a move by semitones.

## Technical Context

C++20, Qt-free core library `mg_core`. No new dependency, no random numbers. Cost: one pass over the notes of a theme.

## Constitution Check

- Qt-free core: kept. Offline: nothing is sent. Same plan and seed give the same notes: yes.
- One score: the plan compiler makes the score as before; locked tracks and locked notes are not touched.
- Fixed hashes: the new code runs only when the new word is in the plan. Frozen plans, hashes and the grammar records of revisions 1 to 3 stay.

## Structure

- Language: include/midigenesis/mgl/ast.h, src/mgl/parser.cpp, src/mgl/ast_json.cpp, src/mgl/schema.cpp, src/mgl/format.cpp,
  src/mgl/grammar_export.cpp, src/mgl/coverage.cpp. The new words of MG-1409, 1478, 1519, 1465 and 1404 share one new grammar revision (4).
  No word becomes reserved, so old names stay allowed.
- src/mgl/motif.cpp, include/midigenesis/mgl/motif.h: the move, and the warning `mgl.motif.out_of_key`, switched on for compiling and preview only, so
  that it appears once. Neighbouring TRANSPOSE moves are judged by the notes before the first and after the last of them. The message names at
  most eight different notes and the number of the others.
- tests: tests/core_standalone/mgl_heard_words_check.cpp, registered in tests/mgl/CMakeLists.txt.
