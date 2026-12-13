# Implementation Plan: names from files are plain names for the AI

**Branch**: `feat/b1000-import-2` | **Date**: 2026-12-13 | **Spec**: [spec.md](spec.md)

## Summary

The cleaning of the title moves from the MIDI reader to the shared text helpers. One function makes the name for the AI: one line, private words
and secrets replaced, then cut. The overview, the chosen part of a song and the critic's summary use it.

## Technical Context

**Language/Version**: C++20, standard library only
**Primary Dependencies**: none
**Storage**: nothing saved changes
**Testing**: `backlog.mg_3551.ac01_names_are_plain_for_ai` (core)
**Target Platform**: Windows x64, Linux, macOS
**Project Type**: core library
**Performance Goals**: none
**Constraints**: the overview of a song with plain names stays letter for letter
**Scale/Scope**: three places that write names

## Constitution Check

*GATE: passed before research and again after design.*

- Qt-free core, no network: kept. Privacy: redaction stays and comes before the cut. Notes are not taken from the AI.

No violation to justify.

## Project Structure

```text
include/midigenesis/core/text.h                          readableText, oneLine, cutBetweenLetters
src/midi/song_open.cpp                                   title uses them
include/midigenesis/ai/privacy.h, src/ai/consent/*.cpp   nameForProvider; overview and chosen part
src/ai/ai.cpp                                            critic's summary
tests/core_standalone/plain_names_check.cpp, tests/orchestration/CMakeLists.txt
```

**Structure Decision**: one function for all places, so that a new place cannot clean differently.

## Complexity Tracking

None.
