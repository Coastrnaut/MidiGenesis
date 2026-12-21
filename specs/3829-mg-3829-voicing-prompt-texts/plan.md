# Implementation Plan: The texts for the AI say that VOICING changes the chords

**Branch**: `feat/g-mgl-anchors` | **Date**: 2026-12-21 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/3829-mg-3829-voicing-prompt-texts/spec.md`

## Summary

Five registered texts get a new version, made from the older one by one exact replacement, so nothing else can differ. Plan prompt
versions 5, 6 and 7 put the new texts together the way versions 2, 3 and 4 do. The living MGL reference gets the right sentence about
VOICING.

## Technical Context

**Language/Version**: C++20, MSVC, CMake presets

**Primary Dependencies**: none new

**Storage**: none

**Testing**: CTest `core.prompt_voicing_text` and the existing prompt suites with their hash tables

**Target Platform**: every platform of the core

**Project Type**: library and command line

**Performance Goals**: none; the texts are built once

**Constraints**: older registered texts byte for byte; default version 2; 13,600 bytes for the longest composed text; no provider call

**Scale/Scope**: 5 texts, 3 plan prompt versions, 1 reference sentence

## Constitution Check

- I Native toolchains: C++20, CMake. Pass.
- II Local, offline, deterministic core: no request is sent; the default request changes only through the living reference. Pass.
- Preserved fixtures: older versions keep their hashes; the reference's own hash changes with a pin history line. Pass.
- After the design: unchanged, pass.

## Project Structure

```text
specs/3829-mg-3829-voicing-prompt-texts/
include/midigenesis/orchestration/llm_song_plan.h     versions 5 to 7
src/orchestration/prompt_kit.cpp                      the new texts and how they are put together
src/mgl/examples.cpp, include/midigenesis/mgl/examples.h   the reference sentence and its two hashes
src/cli/studio/studio_song.cpp, docs/cli/README.md    the range 1 to 7 of --plan-prompt
tests/core_standalone/prompt_voicing_text_check.cpp   the test
tests/core_standalone/{prompt_kit_check,songwriter_guide_check}.cpp, tests/cli/studio/song/plan_prompt_check.cpp   pins and range
```

**Structure Decision**: derived texts, not copies, because a copy could drift from the text it corrects.

## Complexity Tracking

No constitution violation.
