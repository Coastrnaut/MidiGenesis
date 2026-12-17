# Implementation Plan: Song factory prompt sheet and assembly (MG-3654)

**Branch**: `feat/mg-3653-factory-core` | **Date**: 2026-12-17 | **Spec**: [spec.md](spec.md)

## Summary

This feature adds a Qt-free prompt-sheet module next to the MG-3653 brief module, in namespace `mg::factory`. It has four parts:

- Six built-in sheets, written for the product: funk and industrial, each for chart versions 1, 2 and 3.
- Sheet JSON in and out, the sheet hash and the sheet checks.
- The generated parts: brief block, lanes, scale, metre and tuning.
- Assembly into the system text and user text, plus the manifest `mg.factory.prompt/1`.

The `midigenesis factory` command gains `sheets` and `prompt`. MG-3589 Create (`ai::buildVerbRequest`) is not edited; a test pins its text hash.

## Technical Context

**Language/Version**: C++20 (MSVC, GCC, AppleClang)
**Primary Dependencies**: mg_core only:
- `orchestration/factory_brief.h`: brief, speller, notePitch, metre steps;
- `mgl/chart.h`: `dialectInfo` for the lane table;
- `core/json.h`;
- `core/project.h`: sha256Hex;
- `ai/verbs.h`: for the Create pin test only.

**Storage**: sheet files (JSON, read only); an output folder holding system.txt, user.txt and prompt.json
**Testing**: `core.factory_prompt` (mg_core_tests program), `cli.factory_prompt` (CMake script)
**Target Platform**: Windows x64 (record), Linux and macOS (development)
**Project Type**: library plus CLI
**Performance Goals**: one assembly in under 50 ms
**Constraints**:
- Qt-free core;
- LF and UTF-8 bytes;
- the system text is at most 24,000 bytes and the user text at most 400,000 bytes;
- std::stable_sort only;
- no network.

**Scale/Scope**: about 600 lines in the core, 120 in the CLI, 2 tests

## Constitution Check

| Principle | Status |
|-----------|--------|
| Qt-free core | Pass: src/orchestration, core/mgl/ai only |
| Offline default | Pass: no network and no call; the batch runner and route send |
| No copied music or corpora | Pass: the built-in texts are written for the product; harness and PM texts are never copied (owner Q4 open) |
| Preserve historical bytes | Pass: Create is untouched and its hash is pinned |
| C++/CMake tooling | Pass |
| Spec Kit | Pass |

## Project Structure

```text
include/midigenesis/orchestration/factory_prompt.h  # new: sheet, manifest, API
src/orchestration/factory_prompt.cpp                # new: built-in sheets, checks, generated parts, assembly
include/midigenesis/orchestration/factory_brief.h   # expose spelledScaleOf and stepsPerBar for reuse
src/orchestration/factory_brief.cpp                 # the two helpers made public (no behaviour change)
src/cli/factory_cli.cpp                             # sheets, prompt
tests/core/test_factory_prompt.cpp                  # new: core.factory_prompt
tests/core/CMakeLists.txt                           # register
tests/cli/factory_prompt.cmake                      # new: cli.factory_prompt
tests/cli/CMakeLists.txt                            # register
docs/cli/README.md                                  # sheets and prompt
```

**Structure Decision**: a module separate from the brief module, so twists (MG-3667) extend the sheet without touching the brief.

## Complexity Tracking

None.
