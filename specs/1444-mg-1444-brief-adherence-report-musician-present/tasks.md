# Tasks: Recipe descriptions state how they differ from their base preset

**Tests**: written and compiled, never run (owner 2026-12-12). T008 is the deferred run.

## Phase 1: User Story 1 (P1) MVP

- [X] T001 [US1] Declare `PresetDifference`, `recipePresetDifferences()`, `checkRecipeDescription()`, `checkRecipeCatalogDescriptions()` in `include/midigenesis/generators/recipes.h` (contract)
- [X] T002 [US1] Implement them in `src/generators/recipes.cpp` (FR-001..FR-004; whole-word role names, strategy ids and "<min>-<max> BPM", case-insensitive; unknown preset: no finding)
- [X] T003 [US1] Add one sentence naming the tempo range to the pop_first_sketch ("100-120 BPM") and trap_first_sketch ("130-150 BPM") descriptions in `src/generators/recipes.cpp`; nothing else changes (FR-005)
- [X] T004 [P] [US1] Write `tests/core_standalone/recipe_description_check.cpp` (quickstart 1-7) and register `core.recipes.differs_from_preset_stated` in `tests/generators/CMakeLists.txt`; compiles

## Phase 2: Requests and polish

- [X] T005 Post the audit-row request in docs/lab/macos.md
- [X] T006 Build both macOS trees with warnings as errors
- [X] T007 Read the whole diff of the feature
- [x] T008 Deferred to the owner's final test run: run `core.recipes.differs_from_preset_stated`; until then "written, not run" (done: gate of 3175dfeb66, 2026-12-20, full Release suite 3084 of 3084 passed)

## Dependencies
T001 before T002 and T004; T003 independent; T006 after T001-T004; T007 after T006.

## Phase 3: Convergence

- [X] T009 Add a part to `tests/core_standalone/recipe_description_check.cpp` that plants a recipe with an empty description on the pop preset and expects exactly `recipe.description_no_difference` (no copy finding), written and compiled, not run, per amendment 001 edge case (partial)
