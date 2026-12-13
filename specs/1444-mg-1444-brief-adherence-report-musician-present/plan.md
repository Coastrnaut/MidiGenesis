# Implementation Plan: Recipe descriptions state how they differ from their base preset

**Branch**: `platform/macos-arm64` (macOS music lane) | **Date**: 2026-12-12 | **Spec**: [spec.md](spec.md)

## Summary

`src/generators/recipes.cpp` gains `recipePresetDifferences(recipe, preset)` (the named differences) and
`checkRecipeDescription(recipe)` / `checkRecipeCatalogDescriptions(catalog)` (findings
`recipe.description_copies_preset`, `recipe.description_no_difference`), declared in
`include/midigenesis/generators/recipes.h`. The pop and trap built-in descriptions gain one sentence naming their tempo
range. One core test, written and compiled, not run.

## Technical Context

**Language/Version**: C++20 | **Primary Dependencies**: `mg_core` only (recipes, genre presets) | **Storage**: N/A

**Testing**: `recipe_description_check` (CTest `core.recipes.differs_from_preset_stated`, registered in
`tests/generators/CMakeLists.txt`); written and compiled, not run

**Target Platform**: every preset incl. Qt-free core | **Constraints**: deterministic; compose output unchanged;
`validateRecipe` unchanged | **Scale**: tens of recipes

## Constitution Check

| Principle | Status |
|---|---|
| I. Native toolchains | Pass |
| II. Local-first, deterministic | Pass: pure function over recipe and preset |
| III. Modular engines | Pass: a separate check; no engine change |
| IV. MIDI correctness | Pass: no note output changes (descriptions only) |
| V. Test-first | Deviation by owner direction: written and compiled, run in the final test run |
| VI. Honest quality claims | Pass: descriptions state factual differences, keep "no listening claim" |
| VII. Provenance | Pass |

## Project Structure

```text
include/midigenesis/generators/recipes.h     declarations
src/generators/recipes.cpp                   differences, checks, two built-in descriptions
tests/core_standalone/recipe_description_check.cpp
tests/generators/CMakeLists.txt              registers core.recipes.differs_from_preset_stated
```

**Structure Decision**: beside the recipe validation it resembles, in the unit that owns the built-in catalogue.

## Requests to other lanes

- Lead: test-audit and dispositions rows for the new test. Optionally a CLI or catalogue governance hook calling the
  check (not required by AC-1; the core test is the catalogue check).
