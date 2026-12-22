# Implementation Plan: MG-3329 Brief read-back with field sources

**Branch**: `feat/r7-g004-studio-cli` | **Date**: 2026-12-21 | **Spec**: [spec.md](spec.md)

## Summary

A Qt-free read-back (`ai::briefReadBack`) runs the same offline reading the CLI prompt route uses (compilePrompt,
applyTempoWords, planFromConstraints, then the edit flags as requestFrom applies them) and reports six fields with value,
source, span and preset, plus the unsupported words. `midigenesis generate --prompt TEXT --read-back [--json]` prints it
and writes nothing. The tempo grammar gains number words before a tempo unit.

## Technical Context

**Language/Version**: C++20 | **Primary Dependencies**: mg_core (ai, generators) | **Storage**: none |
**Testing**: CTest: `mg_core_tests brief_readback_check` (Qt-free), CLI tests on `midigenesis generate` |
**Target Platform**: Windows x64 (Linux/macOS dev) | **Project Type**: library + CLI |
**Performance Goals**: n/a (a read-back is one compile and one plan) | **Constraints**: offline, no file written, no provider object |
**Scale/Scope**: 1 new header + 1 new source, 1 tempo grammar edit, 1 CLI branch, 1 new check, CMake test rows

## Constitution Check

- Qt-free core: new code in src/ai under mg_core; no Qt include. PASS.
- Offline default: no provider is built on this path; a counting mock proves 0 sends. PASS.
- Fixtures: no golden file changes. Prompts with number-word tempos now state their tempo (FR-008); no existing test prompt uses one (checked by grep in research). PASS.
- New public literal `mg.brief_readback/1` and a new CLI flag: the interface index is regenerated. PASS.

## Project Structure

```text
include/midigenesis/ai/brief_readback.h   ReadBackField, BriefReadBack, ReadBackEdits, briefReadBack, readBackJson, readBackText
src/ai/brief_readback.cpp                 the read-back
src/ai/ai.cpp                             number-word tempo values (unit after only); ai.h grammar comment
include/midigenesis/composer/brief.h      numberWordsAt exported (MG-886 body unchanged, src/composer/brief.cpp)
src/cli/main.cpp                          generate --read-back [--json] (before the --out check); usage line
tests/core_standalone/brief_readback_check.cpp   draft AC-1..AC-5 cases, planted faults
tests/core/CMakeLists.txt                 backlog.mg3329.ac01..ac05 rows
tests/cli/CMakeLists.txt                  cli.mg3329.read_back_text, cli.mg3329.read_back_json, cli.mg3329.read_back_writes_nothing
```

**Structure Decision**: a new header beside ai.h keeps ai.h from growing; the CLI only formats.

## Complexity Tracking

None.
