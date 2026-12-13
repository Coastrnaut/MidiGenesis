# Implementation Plan: Rebuilding the song library keeps a damaged list

**Branch**: `feat/b1000-commands` | **Date**: 2026-12-13 | **Spec**: [spec.md](spec.md)

## Summary

Before the new library file is written, a damaged old one is copied beside it under a name that no file has.

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: none new

**Storage**: the files named in the contract

**Testing**: CTest: `backlog.cap_0228.ac07_library_rebuild_keeps_corrupt_copy`; written and compiled, not run in this build phase

**Target Platform**: all; Windows x64 is the record platform

**Project Type**: desktop application with command lines

**Performance Goals**: none

**Constraints**: the damaged file stays in place when the copy fails; Qt-free core; no network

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
include/midigenesis/workspace/library_index.h, src/workspace/library_index.cpp   # keepDamagedLibrary
src/cli_ws/ws_cli.cpp                          # library rebuild
tests/workspace_qt/test_ws_cli_library.cpp     # the named test
docs/cli/README.md
```

## Complexity Tracking

No violation.
