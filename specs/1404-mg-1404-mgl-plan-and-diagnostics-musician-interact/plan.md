# Implementation Plan: bar levels, promises of a track and the scale

**Feature**: MG-1404 | **Date**: 2026-12-13 | **Spec**: spec.md

## Summary

Sections get `BAR n` or `BARS a..b` followed by `INTENSITY x` and/or `POLYPHONY n`. Tracks get `DRUM_MAP` with note numbers and `MAX_LEAP n`. The plan
gets `SCALE name`. The promises are checked on the finished song, after the patches.

## Technical Context

C++20, Qt-free core library `mg_core`. No new dependency, no random numbers. Cost: one pass over the notes of a track in the named bars; one pass over the finished tracks for the promises.

## Constitution Check

- Qt-free core: kept. Offline: nothing is sent. Same plan and seed give the same notes: yes.
- One score: the plan compiler makes the score as before; locked tracks and locked notes are not touched.
- Fixed hashes: the new code runs only when the new word is in the plan. Frozen plans, hashes and the grammar records of revisions 1 to 3 stay.

## Structure

- Language: include/midigenesis/mgl/ast.h, src/mgl/parser.cpp, src/mgl/ast_json.cpp, src/mgl/schema.cpp, src/mgl/format.cpp,
  src/mgl/grammar_export.cpp, src/mgl/coverage.cpp. The new words of MG-1409, 1478, 1519, 1465 and 1404 share one new grammar revision (4).
  No word becomes reserved, so old names stay allowed.
- Levels: after ENERGY and the velocity curve, before locked notes and patches. Intensity e multiplies velocities by (0.6 + 0.4 e) / 0.8, the rule of
  ENERGY. Polyphony n: the notes that start in the bar are read by start; where more than n would sound, the middle notes end or fall away
  first, so that the highest and lowest stay.
- Promises: after the patches, on the finished track. One warning per broken note, the first 20 per track and kind, then one with the total.
- Scale: the song's key gets the named scale when the song is laid out; numerals come from the plan's key and are not touched. The key map
  compares a span with the plan's key and then uses the song's key, so a plan without a key change keeps the scale.
- src/mgl/directives.cpp: `applyBarLevel` and `trackPromiseDiagnostics`. src/mgl/compiler.cpp: the calls. src/mgl/arrangement.cpp: the song's scale.
  src/mgl/semantic.cpp: ranges, unknown scale, drum map on a part without drums.
- tests: tests/core_standalone/mgl_heard_words_check.cpp, registered in tests/mgl/CMakeLists.txt.
