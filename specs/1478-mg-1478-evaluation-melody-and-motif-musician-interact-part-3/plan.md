# Implementation Plan: a theme starts with its upbeat

**Feature**: MG-1478 | **Date**: 2026-12-13 | **Spec**: spec.md

## Summary

A theme gets the item `PICKUP n/d`. The compiler splits its first notes off as the upbeat. In the first section the first statement starts
before bar 1 by that length when the pickup bar is long enough; everywhere else the first statement leaves its upbeat out.

## Technical Context

C++20, Qt-free core library `mg_core`. No new dependency, no random numbers. Cost: no extra pass.

## Constitution Check

- Qt-free core: kept. Offline: nothing is sent. Same plan and seed give the same notes: yes.
- One score: the plan compiler makes the score as before; locked tracks and locked notes are not touched.
- Fixed hashes: the new code runs only when the new word is in the plan. Frozen plans, hashes and the grammar records of revisions 1 to 3 stay.

## Structure

- Language: include/midigenesis/mgl/ast.h, src/mgl/parser.cpp, src/mgl/ast_json.cpp, src/mgl/schema.cpp, src/mgl/format.cpp,
  src/mgl/grammar_export.cpp, src/mgl/coverage.cpp. The new words of MG-1409, 1478, 1519, 1465 and 1404 share one new grammar revision (4).
  No word becomes reserved, so old names stay allowed.
- src/mgl/compiler.cpp: where the first statement starts. src/mgl/pickup.cpp: the two warnings. src/mgl/motif.cpp: the rule that the upbeat ends with a
  note and is shorter than the theme.
- tests: tests/core_standalone/mgl_heard_words_check.cpp, registered in tests/mgl/CMakeLists.txt.
