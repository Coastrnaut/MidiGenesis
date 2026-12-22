# Implementation Plan: Genre catalogue blocks and energy-threshold role entry (MG-2964)

**Branch**: `feat/g-engines-6` | **Date**: 2026-12-21 | **Spec**: [spec.md](spec.md)

## Summary

Add CTest `core.genre_profiles.blocks_and_energy_entry`: one Qt-free check over `gen::genreProfiles()` that proves the
four named blocks (10 + 42 + 5 + 2 = 59; the first 57 = the MG-635 catalogue), the MG-635 ids, family and descriptor
distance (`gen::descriptorHamming`), and, for every profile's default song (`gen::profileRequest(p, 1)` then
`gen::composeSong`), that every role with a minimum energy above 0 rests below it and first enters at or above it.
Planted lists and planted notes are rejected. No product code changes.

## Technical Context

**Language/Version**: C++20, CMake
**Primary Dependencies**: mg_core (genre_profiles.h, song.h)
**Storage**: none
**Testing**: CTest in tests/core/CMakeLists.txt beside core.genre_presets
**Target Platform**: Windows x64 of record; Linux and macOS CI
**Performance Goals**: 59 songs; under 120 s (TIMEOUT 600)
**Constraints**: Qt-free, offline, deterministic; no profile, song or golden change
**Scale/Scope**: one test program

## Constitution Check

- II Offline deterministic core: passes. V Proportionate verification: passes (one check, planted faults).
- VI Honest quality: a role sounding below its threshold fails the check; nothing is tuned: passes.
- VII Provenance: profiles are general genre traits only, no new data: passes. Post-design re-check: unchanged.

## Project Structure

```text
tests/core_standalone/genre_blocks_energy_check.cpp   # genre_blocks_energy_check
tests/core/CMakeLists.txt                             # registration
```

## Complexity Tracking

None.
