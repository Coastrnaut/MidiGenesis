# Implementation Plan: Empty start state of a new song

**Branch**: `feat/g-lab-2` | **Date**: 2026-12-20 | **Spec**: [spec.md](spec.md)

## Summary

A new Qt-free composer unit builds the start state of a song from its brief (zero notes, brief structure only), hashes
it, and checks a given start state against the brief with three typed refusals. One mg_core_tests check program
compares the recorded brief's hash with the fixture and runs the planted refusals.

## Technical Context

**Language/Version**: C++20
**Primary Dependencies**: mg_core (composer, core score JSON, sha256)
**Storage**: one fixture, tests/fixtures/song_start/empty-start.json (brief + recorded hash)
**Testing**: `backlog.cap_0511b.ac01_empty_song_start_state` (mg_core_tests song_start_core_check)
**Target Platform**: Windows x64 (record), Linux, macOS
**Project Type**: core library function + test
**Performance Goals**: microseconds per call
**Constraints**: Qt-free, no I/O, deterministic
**Scale/Scope**: one header, one source, one check program, one fixture

## Constitution Check

- II Local-first deterministic core: pure functions in mg_core. PASS
- IV Verified MIDI correctness: no MIDI written; the song model is the existing one. PASS
- V Proportionate verification: recorded hash plus three planted refusals. PASS
- Qt-free core rule: composer is an mg_core module. PASS

## Project Structure

```text
include/midigenesis/composer/song_start.h      # songStartState, songStateHash, checkSongStart
src/composer/song_start.cpp
tests/core_standalone/song_start_check.cpp      # check program
tests/fixtures/song_start/empty-start.json     # recorded brief + hash
tests/generators/CMakeLists.txt                # program + test registration
tests/governance/gate_core_step/core-step-dropped-tests.tsv  # row for the backlog.* test
```

**Structure Decision**: a new small unit beside brief.cpp keeps brief.cpp unchanged.

## Complexity Tracking

None.
