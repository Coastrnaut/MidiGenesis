# Tasks: Recipes interface, validation, CLI and MCP tools (MG-1068)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/, quickstart.md in this folder.
**Tests**: required (constitution V; spec SC-001..SC-005).

## Phase 1: Setup

- [X] T001 Publish the contract header `include/midigenesis/generators/recipes.h` exactly as contracts/recipes-api.md (types, constants `kRecipeSchema` "mg.recipe/1", `kRecipeComposeSchema` "mg.recipe.compose/1", `kMaxRecipeDocumentBytes` 256 KiB, `kMaxRecipeRoles` 12; function declarations; no implementation) and commit it on its own

## Phase 2: Foundational (blocks every story)

- [X] T002 Song-engine opt-in seam in `include/midigenesis/generators/song.h`: `RoleSpec::low/high` (default -1 = unchanged), `ComposeRequest::roleSpecs` (empty = unchanged path), `ComposeReport::rangeMoves` (track name -> count)
- [X] T003 Implement the seam in `src/generators/song.cpp`: with non-empty `roleSpecs` (and empty `roles`, else `song.bad_roles`) use exactly those roles; a role with low/high >= 0 passes them to its engine instead of instrument-and-lane range; after `orchestrate` and the template role filter, fold every pitched note outside the declared range by octaves and count it in `rangeMoves`; nothing else changes
- [X] T004 Byte-identity proof: build and run the existing fingerprint tests (`core.generator_pipeline`, `core.strategy_browser`, song/preset/catalog goldens) unchanged

## Phase 3: User Story 2 - Validation (P1)

- [X] T005 [P] [US2] Planted recipe documents: a table of single-defect mutations of the pop_first_sketch document, kept in code in `tests/core_standalone/recipes_check.cpp` (one or more per code of FR-006 except recipe.bad_migration and recipe.unknown, with its expected code and field; disabled_strategy built through a registry copy with the strategy disabled), plus the CLI fixtures `tests/fixtures/recipes/bad_pairing.json` (one planted recipe.role_pairing) and `tests/fixtures/recipes/custom_valid.json` (a valid user-written recipe). Implement note: an in-code table replaced one file per code, so each case states its mutation next to its expectation.
- [X] T006 [US2] Implement in `src/generators/recipes.cpp`: `parseRecipe` (closed members, "schema" must be "mg.recipe/1", wrong type/unknown/missing member -> recipe.bad_json with the member path), `recipeToJson` (round-trip identity), `validateRecipe` with every rule of data-model.md ("id `[a-z][a-z0-9_]{2,47}`", "version 1..999", "name 1..80 / use_case 1..160 / description 1..512 printable ASCII 0x20..0x7E", "40 <= min <= default <= max <= 200", "tonic 0..11", "N 1..32, D in {1,2,4,8,16,32}", form via template/inline/non-historical arrangement template, "1..12 roles", one per role, strategy registered/enabled/declares role, instrument known, "0 <= low, high <= 127, high - low >= 12", inside instrument range and default lane, drums/percussion without range, params declared/in range/integer, "min_energy 0..1", silent role), findings in field order, `validateRecipeDocument`
- [X] T007 [US2] Core test `tests/core_standalone/recipes_check.cpp` part 1 (`core.recipes`): every planted document gives exactly its expected code and field; multi-defect document reports all findings in order; round-trip of every built-in

## Phase 4: User Story 1 - List, show, compose (P1)

- [X] T008 [US1] Built-in catalog in `src/generators/recipes.cpp`: the five recipes of the data-model.md table, in that order, migration table empty; `RecipeCatalog::builtin()` returns a validated catalog
- [X] T009 [US1] `composeRecipe` (validate first, tempo override inside the recipe range else recipe.tempo_range, request with roleSpecs, preset, tempo, key, meter, form, seed, title; metadata `recipe` = `<id>@<version>`) and `recipeComposeManifest` (members of data-model.md, generator version, sha256 of the MIDI bytes) in `src/generators/recipes.cpp`
- [X] T010 [US1] `src/cli/recipes_cli.cpp` (`runRecipesCommand`): list/show/validate/compose per contracts/recipes-cli.md, file read bounded by kMaxRecipeDocumentBytes via `readText`, strict JSON parse, atomic writes, exit codes from `core/exit_codes.h`; dispatch and usage line in `src/cli/main.cpp`; add the source to the `midigenesis` executable in `src/CMakeLists.txt`
- [X] T011 [P] [US1] Independent oracle `tests/oracles/fileformat/recipe_main.cpp` (`mg_oracle_recipe MIDI EXPECT.json RECIPE_ID`, standard library + oracle smf/json readers only) registered with `mg_add_oracle_target` in `tests/oracles/CMakeLists.txt`; hand-written `tests/fixtures/recipes/first-sketch-expect.json` from the data-model table (track names, ranges, tempo, meter, form labels and start bars)
- [X] T012 [US1] `core.recipes` part 2: all five built-ins valid; compose each with seeds 1, 7, 42: tracks = roles, sections = form, tempo = default, every pitched note in range, same seed twice gives identical SMF bytes, tempo override inside/outside range
- [X] T013 [US1] CLI tests in `tests/generators/CMakeLists.txt`: `cli.recipes_list`, `cli.recipes_show`, `cli.recipes_validate_ok`, `cli.recipes_validate_bad` (exit 5, code line), `cli.recipes_compose_<genre>` for all five plus `cli.recipes_oracle_<genre>` (fixtures chain), `cli.recipes_compose_bad_tempo`, `cli.recipes_usage`, `cli.recipes_unknown_id`

## Phase 5: User Story 3 - Stable ids and migration (P1)

- [X] T014 [US3] `RecipeCatalog::make` (unique ids, migration `from` not a recipe id, `to` an existing id, non-empty reason, else recipe.bad_migration) and `resolve` (exact id, migration source -> target with note, else recipe.unknown; no case folding or trimming) in `src/generators/recipes.cpp`; CLI prints the migration line
- [X] T015 [US3] `core.recipes` part 3: synthetic catalog with one migration; near misses (`Pop_first_sketch`, `pop_first_sketch `, `pop_first`, empty) refused; bad catalogs refused; composed metadata records `recipe` and exact strategy ids per track

## Phase 6: User Story 4 - MCP tools (P2)

- [X] T016 [US4] `src/mcp/tools/recipe_tools.cpp`: `recipe.list`, `recipe.describe`, `recipe.validate` per contracts/recipe-mcp-tools.md (read-only, `catalog.read`, tool_version 1, closed bounded schemas); declare `registerRecipeTools` in `include/midigenesis/mcp/music_tools.h`; register after the generator tools in `src/mcp/tool_registry.cpp`
- [X] T017 [US4] `tests/core_standalone/recipe_tools_check.cpp` (`mcp.recipe_tools`, links mg_mcp): list equals the core catalog, describe known/unknown (`/id`), validate equals `validateRecipeDocument`, unknown property refused, read-only class, tool count equals the interop catalog
- [X] T018 [US4] Goldens through their update paths: `tests/fixtures/mcp/interop/tools.catalog.txt` (goldens_update class mcp), `docs/mcp/tool-catalog.md`, MCP tool count in README.md/docs/mcp/README.md, toolsafety census golden; diff shows only the three new tools

## Phase 7: Polish

- [X] T019 Targeted tests after the final `git merge` of the branch base: `recipe|^(governance|docs)\.`, CLI/MCP/studio suites and the generator area tests; record results in the commit
- [X] T020 SC-005 timing of `recipes compose pop_first_sketch --seed 7 --out` recorded in the commit message

## Dependencies

T001 -> T002 -> T003 -> T004; T005 || T006 -> T007; T006 -> T008 -> T009 -> T010 -> T013; T011 || T009; T012 after T009; T014 after T008; T016 after T006/T008/T014; T017/T018 after T016; T019/T020 last.

## Parallel examples

- T005 (fixtures) and T011 (oracle) alongside T006.
- US3 (T014) alongside US1 CLI (T010) once the catalog (T008) exists.

## Implementation strategy

MVP: Phases 1-4 (validation + compose + CLI). Then US3, US4, polish. Commit after each phase.

## Phase 8: Convergence

- [X] T021 Reword FR-003 in spec.md: the built-in table starts from each genre preset's roles and departs from it where the preset's strategy does not declare the role (rock guitar, lofi bass, rnb strings), as recorded in the data-model.md implement note, per FR-003 (contradicts)

## Phase 9: Research rulings 2026-12-10 section 21 (a7 item 3; branch round8/r8-rulings-a5a7)

- [ ] T022 Product text matches FR-003: the `rock_first_sketch`, `lofi_first_sketch` and `rnb_first_sketch` descriptions in `src/generators/recipes.cpp` say "based on the <genre> preset; ... to pass the role pairing check" instead of "over the preset's engines", and the lo-fi text names a root-fifth bass, not a laid-back bass; `tests/core_standalone/recipes_check.cpp` asserts it. No RC1 disclosure is needed (recipes are new in Round 8 and the presets are unchanged). The rock, lofi_hiphop and rnb preset role-pairing gap is a follow-up under a new id (lead allocates), never a silent preset change.
