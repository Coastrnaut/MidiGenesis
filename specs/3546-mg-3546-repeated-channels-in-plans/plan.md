# Implementation Plan: Repeated channels in song plans

**Branch**: `feat/b1000-midi-export` | **Date**: 2026-12-12 | **Spec**: [spec.md](spec.md)

## Summary

One optional statement and one optional JSON field; the channel assignment of plans and of "song from source" honour it.

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: none new

**Storage**: none new; the plan text and its JSON form

**Testing**: CTest: `core.mgl_repeat_channels`, and the recorded plans of `core.r6_mgl_version_corpus`; written and compiled, not run in this build phase

**Target Platform**: all; Windows x64 is the record platform

**Project Type**: desktop application with command lines

**Performance Goals**: none; the assignment stays one pass over the tracks

**Constraints**: older plans byte-identical; Qt-free core; no network

**Scale/Scope**: up to the plan language's limit of tracks

## Constitution Check

- I (native toolchains, Qt-free core): core code uses no Qt. Pass.
- II (offline, deterministic): no network, no clock in any output. Pass.
- III, IV (modules, MIDI correctness): the written files are read back by the independent reader. Pass.
- V (test first): each test has a planted or refused case; running them is left to the final test run. Pass.
- VI (honest results): nothing is claimed about a DAW, a notation program or a device. Pass.
- VII (privacy, provenance): no new data is stored or sent. Pass.

Re-checked after design: no violation.

## Project Structure

```text
include/midigenesis/mgl/ast.h                                     # Document::repeatChannels
src/mgl/{parser,format,ast_json,schema}.cpp                       # the statement and the field "channels"
src/mgl/arrangement.cpp                                           # the assignment rule, its warning and the hint
src/mgl/{grammar_export,grammar_fuzz,coverage,examples}.cpp       # the published description
include/midigenesis/arrange/song_from_source.h, src/arrange/song_from_source.cpp, src/cli/main.cpp   # the section plan
docs/mgl/, tests/r6/mgl/versions, tests/r6/mgl/versions-v2        # the new language revision and its recorded plan
tests/core_standalone/mgl_repeat_channels_check.cpp
```

**Structure Decision**: No new module; the statement follows GENRE (MG-1396) in every place.
