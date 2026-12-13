# Implementation Plan: A tempo stated in another beat unit

**Branch**: `feat/b1000-commands` | **Date**: 2026-12-13 | **Spec**: [spec.md](spec.md)

## Summary

A small reader recognises a note value with its number. Both tempo readers call it first at every position and take its converted value; all other texts go the old way.

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: none new

**Storage**: the files named in the contract

**Testing**: CTest: `core.brief.tempo_beat_unit`; the existing `prompt_tempo_check` and `composer_brief_check` stay unchanged; written and compiled, not run in this build phase

**Target Platform**: all; Windows x64 is the record platform

**Project Type**: desktop application with command lines

**Performance Goals**: none

**Constraints**: every text without a note value keeps its tempo; the older prompt reading stays as it is; Qt-free core; no network

**Scale/Scope**: the files below

## Constitution Check

- I (native toolchains, Qt-free core): core code uses no Qt. Pass.
- II (offline, deterministic): no network; the same input gives the same notes. Pass.
- III, IV (modules, MIDI correctness): existing modules are extended. Pass.
- V (test first): each test has a planted or refused case; running them is left to the final test run. Pass.
- VI (honest results): what is not done is named in the spec. Pass.
- VII (privacy, provenance): nothing new is sent or collected. Pass.

Re-checked after design: no violation.

## Project Structure

```text
include/midigenesis/ai/beat_unit.h, src/ai/beat_unit.cpp   # the reader
include/midigenesis/ai/ai.h, src/ai/ai.cpp                 # prompt reader, tempo note
include/midigenesis/composer/brief.h, src/composer/brief.cpp  # brief text
tests/core_standalone/tempo_beat_unit_check.cpp            # core.brief.tempo_beat_unit
```

## Complexity Tracking

No violation.
