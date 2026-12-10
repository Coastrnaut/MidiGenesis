# Implementation Plan: Recipes interface, validation, CLI and MCP tools

**Branch**: `round8/mg-1068-1069-recipes` | **Date**: 2026-12-10 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1068-mg-1068-recipes-interface-validation-cli-mcp/spec.md`

## Summary

1. **Contract first**: `include/midigenesis/generators/recipes.h` (namespace `mg::gen`) is written and committed before
   any implementation ([contracts/recipes-api.md](contracts/recipes-api.md)): `Recipe`, `RecipeRole`, `RecipeRange`,
   `RecipeFinding`, `RecipeMigration`, `RecipeCatalog` (`builtin()`, `make()`, `resolve()`), `parseRecipe`,
   `recipeToJson`, `validateRecipe`, `composeRecipe`, `recipeComposeManifest`.
2. **Core** (`src/generators/recipes.cpp`, mg_core, Qt-free, no I/O): the five first-sketch recipes (FR-003) built from
   the existing pop, rock, lofi_hiphop, rnb and trap presets' strategies and instruments, with explicit ranges inside
   instrument range and arrangement lane, short forms and tempo ranges inside the presets' ranges; strict
   `mg.recipe/1` reader/writer; validation returning every finding in field order; resolution with the explicit
   migration table (empty); composition through `composeSong`.
3. **Song engine opt-in seam** (`include/midigenesis/generators/song.h`, `src/generators/song.cpp`): `RoleSpec` gains
   `low`/`high` (default -1 = unchanged instrument-and-lane range); `ComposeRequest` gains `roleSpecs` (empty = today's
   path); `ComposeReport` gains `rangeMoves`. With `roleSpecs` the engine uses exactly those roles, passes each declared
   range to the engine, and after arrangement folds pitched notes outside the declared range by octaves, counting the
   moves (FR-007). Without `roleSpecs` nothing changes (byte-identical; proven by every existing song, pipeline, catalog
   and preset fingerprint test). `recipe` metadata is written by `composeRecipe` (FR-008).
4. **CLI** (`src/cli/recipes_cli.cpp`, added to the `midigenesis` executable; dispatched from `src/cli/main.cpp` like
   `judge`/`listen`): `recipes list|show|validate|compose` ([contracts/recipes-cli.md](contracts/recipes-cli.md)),
   bounded file read (256 KiB, `readText`), atomic writes (`midi::writeFileAtomic`), canonical exit codes.
5. **MCP** (`src/mcp/tools/recipe_tools.cpp`, registered in `builtinRegistry()` after the generator tools; declared in
   `music_tools.h`): `recipe.list`, `recipe.describe`, `recipe.validate`, read-only, `catalog.read`
   ([contracts/recipe-mcp-tools.md](contracts/recipe-mcp-tools.md)). Goldens regenerated through their update paths:
   `tests/fixtures/mcp/interop/tools.catalog.txt` (goldens_update class mcp), `docs/mcp/tool-catalog.md`, the MCP tool
   count in README/docs, the toolsafety census golden.
6. **Independent check**: new oracle target `mg_oracle_recipe` (`tests/oracles/fileformat/recipe_main.cpp`, standard
   library only, reuses the oracle SMF reader and oracle JSON reader) reads a written MIDI file and a hand-written
   expectation fixture (`tests/fixtures/recipes/first-sketch-expect.json`: per recipe the track names, declared ranges,
   tempo, meter and form labels and start bars, typed from the spec, not from product output) and checks them.
7. **Tests**: `core.recipes` (catalog valid, planted single-defect table, resolution/migration, determinism, compose
   of 5 recipes x seeds 1/7/42 with range and role checks), `cli.recipes_*` (list/show/validate/compose/refusals, oracle
   checks of composed files), `mcp.recipe_tools` (Qt-free, links mg_mcp: list/describe/validate parity with core,
   unknown id, closed schema, read-only, tool count equals the interop catalog).

## Technical Context

**Language/Version**: C++20 (MSVC of record; GCC/Clang dev)

**Primary Dependencies**: existing mg_core (`song.h`, `math.h` registry, `genre_profiles`, `theory` instruments and
scales, `core/json.h`, `core/project.h` readText/sha256Hex), mg_mcp tool registry; MG-1023 exit-code table

**Storage**: none in the product; the CLI writes the MIDI and manifest the user names

**Testing**: CTest entries above; regression: `core.generator_pipeline`, `core.strategy_browser`, song/preset golden
tests (`unit.*song*`, `catalog*`), `mcp.*` catalog tests, `^(governance|docs)\.`

**Target Platform**: Windows x64 (record), Linux, macOS (dev)

**Project Type**: core library + CLI + MCP server

**Performance Goals**: a first sketch (24-32 bars, 4-5 roles) composes and writes in < 10 s (SC-005); validation < 50 ms

**Constraints**: Qt-free core (no Qt, network or file I/O in recipes.cpp); no provider; MCP tools read-only and
typed; existing tool schemas and `tool_version` values unchanged; existing compose outputs byte-identical

**Scale/Scope**: 2 new headers/sources in core, 2 small edits (song.h/.cpp), 1 CLI source + main.cpp dispatch +
src/CMakeLists.txt executable list, 1 MCP source + registration, 1 oracle main, 3 tests, fixtures, goldens

## Constitution Check

| Principle | Check |
|-----------|-------|
| I Native toolchains | C++/CMake only; no Python added. Pass. |
| II Local-first, offline, deterministic | No network, no provider, no key; same seed gives same bytes (SC-004). Pass. |
| III Modular engines, safe integrations | Recipes reuse registered strategies only; MCP tools read-only, typed, closed schemas, no file/shell/network names. Pass. |
| IV Verified MIDI correctness | Independent oracle reads the written SMF; existing goldens unchanged. Pass. |
| V Test-first, evidence | Planted defect table and oracle fixture written before the implementation tasks. Pass. |
| VI Honest quality | Recipes carry no quality or listening claim; promotion is MG-1069. Pass. |
| VII Provenance, privacy, license | No copied music; recipe documents carry no secrets; MIT unchanged. Pass. |
| Qt-free core | recipes.cpp in mg_core, guarded by `governance.qt_free_core` and the configure-time link check. Pass. |

Post-design re-check: unchanged (pass); the song-engine seam is opt-in and proven byte-identical when unused.

## Project Structure

### Documentation (this feature)

```text
specs/1068-mg-1068-recipes-interface-validation-cli-mcp/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/recipes-api.md, recipes-cli.md, recipe-mcp-tools.md
└── tasks.md (speckit-tasks)
```

### Source Code (repository root)

```text
include/midigenesis/generators/recipes.h        (new, contract)
include/midigenesis/generators/song.h           (RoleSpec low/high, ComposeRequest roleSpecs, ComposeReport rangeMoves)
src/generators/recipes.cpp                      (new)
src/generators/song.cpp                         (opt-in roleSpecs path)
src/cli/recipes_cli.cpp                         (new) ; src/cli/main.cpp (dispatch, usage line) ; src/CMakeLists.txt
src/mcp/tools/recipe_tools.cpp                  (new) ; include/midigenesis/mcp/music_tools.h ; src/mcp/tool_registry.cpp
tests/core_standalone/recipes_check.cpp         (new, core.recipes)
tests/core_standalone/recipe_tools_check.cpp    (new, mcp.recipe_tools)
tests/oracles/fileformat/recipe_main.cpp        (new oracle) ; tests/oracles/CMakeLists.txt
tests/fixtures/recipes/*.json                   (expectation fixture, planted recipe documents)
tests/generators/CMakeLists.txt                 (registrations)
goldens: tests/fixtures/mcp/interop/tools.catalog.txt, docs/mcp/tool-catalog.md, toolsafety census, README count
```

**Structure Decision**: existing single-repo layout; recipes live beside the song engine in `generators`.

## Complexity Tracking

| Item | Why needed | Simpler alternative rejected because |
|------|------------|--------------------------------------|
| Song-engine opt-in seam | Declared ranges and recipe instruments must reach the engines (FR-007) | Post-hoc clamping only would hide that engines produced out-of-range material; preset-only roles cannot carry per-role ranges |
| New oracle target | Independent MIDI check (constitution IV) | Checking with the product reader would not be independent |
