# Implementation Plan: Motif report finds returns and refuses distractors (MG-3046)

**Branch**: `feat/g-engines-6` | **Date**: 2026-12-21 | **Spec**: [spec.md](spec.md)

## Summary

Add CTest `core.theme_search.returns_and_distractors`: a Qt-free check builds one planted song (theme, three real returns,
six distractors), runs the unchanged theme search, and applies an oracle that lists missing returns and hits inside
distractor spans; it must pass on the song and fail on three planted runs. No product code changes.

## Technical Context

**Language/Version**: C++20, CMake
**Primary Dependencies**: mg_core (`analysis::searchTheme`, `analysis::themeSearchReportJson`)
**Storage**: none (the song is built in the check)
**Testing**: CTest in tests/generators/CMakeLists.txt beside core.theme_search.transforms_and_roles
**Target Platform**: Windows x64 of record; Linux and macOS CI
**Performance Goals**: under 5 s
**Constraints**: Qt-free, offline, deterministic; original theme; no detector tuning
**Scale/Scope**: one test program

## Constitution Check

- II Offline deterministic core: passes. V Proportionate verification: one focused check with planted runs: passes.
- VI Honest quality: a matched distractor fails the check; thresholds are not tuned (FR-005): passes.
- VII Provenance: original theme, no songs: passes. Post-design re-check: unchanged.

## Project Structure

```text
tests/core_standalone/theme_search_distractors_check.cpp   # theme_search_distractors_check
tests/generators/CMakeLists.txt                            # registration
```

## Complexity Tracking

None.
