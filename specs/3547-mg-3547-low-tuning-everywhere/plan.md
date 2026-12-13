# Implementation Plan: Low tunings everywhere

**Branch**: `feat/b1000-album-app` | **Date**: 2026-12-12 | **Spec**: [spec.md](spec.md)

## Summary

One function gives the range of a track in its song: the tuning's, else the role's as before. The places that used the role alone call it.

## Technical Context

**Language/Version**: C++20 | **Primary Dependencies**: none new | **Storage**: none

**Testing**: CTest `core.low_tuning_everywhere`; written and compiled, not run in this build phase

**Target Platform**: all | **Constraints**: byte-identical without a tuning; Qt-free core

## Constitution Check

I Qt-free core: pass. II deterministic: pass. III modules: theory is already used by every module that changes: pass. V test first: each case is also run without the tuning: pass.
VI honest results: pass. VII privacy: no data: pass.

## Project Structure

```text
include/midigenesis/theory/low_tuning.h, src/theory/low_tuning.cpp   # roleRangeInSong
src/ai/ai.cpp                              # phrase from the AI
src/evolution/{evolution,mutation_catalog,crossover_catalog}.cpp
src/export/package.cpp                     # variations
src/generators/edit.cpp                    # regeneration uses the same function
src/arrange/register_planner.cpp, src/mgl/register_plan.cpp
src/theory/checkers_voice.cpp, src/cli/studio/studio_theory.cpp
src/orchestration/orchestrator.cpp
tests/core_standalone/low_tuning_everywhere_check.cpp
```

**Structure Decision**: No new file in the product.
