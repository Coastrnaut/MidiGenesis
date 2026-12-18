# Implementation Plan: A fair-pair setting that really listens to the other tracks

**Branch**: `feat/mg-3556-3560` | **Date**: 2026-12-18 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/3560-mg-3560-setting-listens-to-other-tracks/spec.md`

## Summary

Selective regeneration gets two opt-in steps (`RegenSpec::listen`, `RegenSpec::songMotif`, both off by default, so every existing caller is byte-identical): the song's motif opens every section start of the region, transposed as a whole by the smallest shift that fits; then every other fresh note that clashes with a listened-to track moves to the nearest pitch that does not clash, or is left out. The functions live in a new Qt-free module (`generators/listen_context`). The native variant generator passes the two options on; the fair pair gets two settings (`FairSetting::Listens`, `ListensMotif`) with their own record labels, methods, refusals and verdict rules; the A/B panel offers them and allows the whole song for them.

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets)
**Primary Dependencies**: none new
**Storage**: job records carry the setting's label (existing model field)
**Testing**: new `tests/core_standalone/fair_listen_check.cpp` (Qt-free) as `core.fair_listen`; existing `fair_ab_check` unchanged; `tests/gui/test_ab_audition.cpp` panel expectations updated for the whole song
**Target Platform**: Windows x64 of record; Linux and macOS build the same code
**Project Type**: Qt-free core plus the A/B panel
**Constraints**: Qt-free core; offline; existing settings and generation without the options unchanged; the branch is never written
**Scale/Scope**: listen_context.h/.cpp (new), edit.h/.cpp, variant_jobs.h/.cpp, fair_ab.h/.cpp, fair_pair_panel.cpp, two tests

## Constitution Check

- I. Native toolchains: C++ and CMake. Pass.
- II. Deterministic, Qt-free core: the new steps are pure functions of the song and the fresh notes. Pass.
- Studio 2.0 human control: offline candidates only; nothing is promoted or written. Pass.
- V. Proportionate verification: one case per label that fails before and passes after. Pass.
- Honesty (no invented claims): the labels' claims are measured (clash count, motif statements); left-out statements are counted and shown. Pass.

Post-design re-check: unchanged, pass.

## Project Structure

### Documentation (this feature)

```text
specs/3560-mg-3560-setting-listens-to-other-tracks/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md
├── contracts/listening-settings.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/generators/listen_context.h   # clashes, fitToOtherTracks, songMotif, placeSongMotif
src/generators/listen_context.cpp
include/midigenesis/generators/edit.h              # RegenSpec::listen, songMotif; RegenReport counts
src/generators/edit.cpp                            # the two steps in regenerateRegion
include/midigenesis/orchestration/variant_jobs.h   # NativeVariantOptions::listen, songMotif
src/orchestration/variants/variant_jobs.cpp
include/midigenesis/orchestration/fair_ab.h        # FairSetting / SideMethod values
src/orchestration/fair_ab.cpp                      # labels, refusals, pairing, verdict
src/gui/fair_pair_panel.cpp                        # the two choices, their reasons
tests/core_standalone/fair_listen_check.cpp
tests/gui/test_ab_audition.cpp
```

**Structure Decision**: the musical rule sits in the generator layer (pure, testable alone); the fair pair only chooses it.

## Complexity Tracking

No violations.
