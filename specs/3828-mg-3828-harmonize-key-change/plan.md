# Implementation Plan: Harmonize a melody whose key changes

**Branch**: `feat/g-engines-5` | **Date**: 2026-12-21 | **Spec**: [spec.md](spec.md)

## Summary

The shared step behind the command `harmonize` and the tool `melody.harmonize` splits the melody's bars into key stretches and runs
the existing harmonizer once per stretch, each in its own key. One stretch is the old path. The command and the tool name the keys
when a change matters.

## Technical Context

**Language/Version**: C++20, no Qt

**Primary Dependencies**: none new

**Storage**: none new; key changes are already stored in the song

**Testing**: CTest `core.harmony.harmonize_key_change` (new); `core.harmony.harmonize_melody`, `cli.harmonize` and `mcp.melody_harmonize` (existing)

**Target Platform**: Windows x64 first; Linux and macOS as they are

**Project Type**: core library, command line and tool server

**Performance Goals**: as before, linear in bars

**Constraints**: songs with one key keep chords, notes and summary; the tool's schema does not change

**Scale/Scope**: two core functions, one line in the command, one sentence in the tool, one test

## Constitution Check

| Rule | Result |
|---|---|
| Qt-free core | Pass: core only |
| Offline | Pass: no network |
| Locks and approval | Pass: protected spans and candidate storage untouched |
| Old output unchanged | Pass: one stretch calls the old function with the old arguments; compared in the new test |

Checked again after the design below: no change.

## Project Structure

### Documentation (this feature)

`spec.md`, `plan.md`, `research.md`, `data-model.md`, `quickstart.md`, `contracts/harmonize-keys.md`, `checklists/`, `tasks.md`

### Source Code (repository root)

```text
include/midigenesis/generators/harmonize.h, src/generators/harmonize.cpp   key stretches
src/cli/main.cpp                                    the line "keys:"
src/mcp/tools/melody_tools.cpp                      the same in the tool's note
tests/core_standalone/harmonize_key_change_check.cpp, tests/generators/CMakeLists.txt
```

**Structure Decision**: extend existing files; one new test file.

## Complexity Tracking

None.
