# Implementation Plan: A length in time, a flag for every brief field, and notes that count in the metre

**Branch**: `feat/b1000-commands` | **Date**: 2026-12-13 | **Spec**: [spec.md](spec.md)

## Summary

`generate` gets `--duration` and the missing brief flags. A new opt-in switch of the song request makes the pattern engines count dotted beats in 6/8, 9/8 and 12/8; the command switches it on with `--beats dotted`, and the song keeps it for notes made later.

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: none new

**Storage**: the files named in the contract

**Testing**: CTest: `backlog.cap_0232.ac02_generate_meter_and_duration_flags` (command) and `generators.compound_metre_grouping` (note positions); written and compiled, not run in this build phase

**Target Platform**: all; Windows x64 is the record platform

**Project Type**: desktop application with command lines

**Performance Goals**: none

**Constraints**: every song without the switch is identical, byte for byte; Qt-free core; no network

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
include/midigenesis/generators/generators.h, song.h        # Context::compoundBeats, ComposeRequest::compoundBeats
src/generators/rhythm_arrangement.cpp, song.cpp            # the four pattern families
src/export/package.cpp                                     # stored only when on; variations
src/generators/pipeline.cpp, edit.cpp, src/evolution, src/arrange, src/ai, src/orchestration/specialists  # context read from the song
include/midigenesis/ai/ai.h, src/ai/ai.cpp                 # instrument words and part choice, shared with prompts
src/cli/brief_options.h, brief_options.cpp, main.cpp       # flags, checks, lines
tests/cli/generate_meter_duration.cmake
tests/core_standalone/compound_metre_check.cpp
docs/cli/README.md
```

A brief field without an option does not compile: `readBriefOptions` names every field of `SongBrief` (FR-006).

## Complexity Tracking

No violation.
