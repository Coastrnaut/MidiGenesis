# Implementation Plan: MG-635 Genre presets

**Branch**: `feat/mg-635-genre-presets` | **Date**: 2026-12-03 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/635-mg-635-genre-presets/spec.md`

## Summary

Append five genre profiles (`pop`, `rock`, `lofi_hiphop`, `rnb`, `trap`) to the Qt-free genre profile catalogue,
each built only from registered engines, catalogued instruments and existing groove templates, with sources from the
research register (new S1250..S1258 plus S1120/S1121) and a new appended field of calibrated metric bands. Append
five matching weight profiles. Add one original MGL fixture per preset and a Qt-free core check (`core.genre_presets`)
that lints, compiles and hard-gates each fixture, composes each preset for seeds 1..8, checks the bands and the
weight profiles, and resolves every cited source id in `docs/research/sources.json`. Update counts (52 to 57), the
genre guide, the catalogue integration report and the research registers.

## Technical Context

**Language/Version**: C++20 (MSVC, /W4 /WX), Python 3 for the research checker

**Primary Dependencies**: mg_core (generators, analysis, mgl); no Qt, no network in the new code

**Storage**: N/A (static tables in code; fixtures as text files under tests/fixtures/mgl/genres/)

**Testing**: CTest; new Qt-free check `core.genre_presets` (every preset incl. core-only); existing
`test_genre_profiles`, `test_analysis`, `catalog.integration`, `docs.*`, `planner_forms_check`, `cli.presets`

**Target Platform**: Windows x64

**Project Type**: desktop application with a Qt-free core library

**Performance Goals**: each compose under the existing 20 s bound in `test_genre_profiles`; the core check under 120 s

**Constraints**: existing 52 profiles, 10 weight profiles, strategy fixtures and hashes unchanged; descriptor
distinctness >= 4 of 12 for every new profile; rights-safe text

**Scale/Scope**: 5 profiles, 5 weight profiles, 5 fixtures, 9 sources

## Constitution Check

| Principle | Status |
|---|---|
| I. Native Windows toolchain | Pass: C++20/CMake presets only |
| II. Local-first, offline, deterministic core | Pass: static tables in mg_core, deterministic per seed, no network |
| III. Modular engines, safe integrations | Pass: only registered engines; no new engine |
| IV. Verified MIDI correctness | Pass: compose path validated, MIDI round-trip in existing test, hard gate |
| V. Test-first | Pass: core check written first, red-phase log recorded |
| VI. Honest quality, no unsupported claims | Pass: bands described as fitted to the preset's own synthetic output; no listening or authenticity claim |
| VII. Provenance, privacy, license | Pass: original fixtures; sources paraphrased with locators; no artist imitation |

Post-design re-check: unchanged (all pass).

## Project Structure

### Documentation (this feature)

```text
specs/635-mg-635-genre-presets/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/genre-presets.md
├── checklists/requirements.md, checklists/presets.md
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/generators/genre_profiles.h   # + struct GenreBand, GenreProfile::bands (appended field)
src/generators/genre_profiles.cpp                  # + 5 profiles appended at the end of newProfiles()
src/analysis/analysis.cpp                          # + 5 weight profiles appended in genreWeightProfiles()
tests/fixtures/mgl/genres/{pop,rock,lofi_hiphop,rnb,trap}.mgl
tests/core_standalone/genre_presets_check.cpp      # Qt-free check
tests/CMakeLists.txt                               # register core.genre_presets
docs/guides/genre-profiles.md, docs/guides/engines.md, docs/guides/tutorial.md, docs/catalog/README.md,
README.md (count markers), docs/catalog/integration.md (regenerated)
docs/research/sources.json, docs/research/source-register.md, docs/round5/research/genre-presets.md
```

**Structure Decision**: Data lives where the existing catalogue lives; the bands are an appended field of the
existing record so every caller of `genreProfiles()` sees them without a new lookup API.

## Data migration

None: no persisted format changes. Existing projects referencing the 52 ids behave identically; the new ids are
only reachable when chosen.

## Complexity Tracking

None.
