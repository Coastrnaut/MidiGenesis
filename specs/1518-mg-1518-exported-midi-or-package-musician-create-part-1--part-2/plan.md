# Implementation Plan: the voicing of a song plan is heard

**Feature**: MG-1518 | **Date**: 2026-12-13 | **Spec**: spec.md

## Summary

The word VOICING is already read and stored, so the language does not change for this feature. The plan compiler gets one step: after the
engine, VARIATION and TENSION and before CADENCE it moves the voices of each chord into the named shape (`applyVoicing`,
src/mgl/directives.cpp). It uses no random numbers.

## Technical Context

C++20, Qt-free core library `mg_core`. No new dependency. Cost: one pass over the notes of a track in a section.

## Constitution Check

- Qt-free core: kept. Offline: nothing is sent. Same plan and seed give the same notes: yes.
- Fixed hashes: the step runs only when a harmony names a voicing. Frozen plans, hashes and grammar records are not edited.

## Structure

- include/midigenesis/mgl/directives.h, src/mgl/directives.cpp: `applyVoicing`; the warning before compiling only when no chord part plays the harmony.
- src/mgl/compiler.cpp: the call, and the warning when no chord was voiced.
- src/mgl/coverage.cpp: the five words are "compiled" instead of "recorded".
- The announcement: src/mgl/compiler.cpp gives the note `mgl.compile.voicing_heard` and stores `mgl.voicing` = `heard` with the song;
  src/mgl/transaction.cpp gives the note `mgl.tx.voicing_region`; src/mgl/replay.cpp (`buildMatch`) and
  src/cli/studio/studio_reproduce.cpp compare the mark; src/workspace/legacy_import.cpp and src/orchestration/workbench.cpp pass the notes on.
  The engine version text is the version of the program and is not raised for one word.
- src/orchestration/llm_song_plan.cpp: the finding about VOICING is removed.
- docs/mgl/grammar.md: the text. The note in the exported grammar changes with the new words of MG-1409 in one new grammar revision.
- tests: tests/core_standalone/mgl_heard_words_check.cpp (new), and the tests that expected the old warning.
