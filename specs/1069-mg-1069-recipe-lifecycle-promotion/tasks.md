# Tasks: Recipe lifecycle and promotion (MG-1069)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/, quickstart.md
**Tests**: requested (constitution V; spec SC-001..SC-006 name planted defects).
Builds and tests only through the slot's build/test token, Release only, targeted tests (CLAUDE.md cycle-time rule 2).

## Phase 1: Setup

- [ ] T001 Merge MG-1044 (`origin/round8/mg-1042-1110-expkit` at 797df9a38) into `round8/mg-1068-1069-recipes` in one merge commit, committed at once; reconfigure (`cmake --preset windows-msvc-ninja`) and build Release through the token; confirm `^evidence\.r8_kit_rec_` passes before any MG-1069 code
- [ ] T002 Publish the contract header `include/midigenesis/generators/recipe_lifecycle.h` exactly as contracts/lifecycle-api.md (schemas, LifecycleEntry/Table, EntryStatus, EvidenceSong/Evidence, DecisionRequest/Outcome, decide, parse/serialize, gradeLabel, parseMigrationApproval, fileReferencesRecipe)

## Phase 2: Foundational

- [ ] T003 Implement table parse/serialize in `src/generators/recipe_lifecycle.cpp`: closed members; entries "sorted by (recipe, version, use_case); no duplicate key; at most 4096"; use_case "`[a-z][a-z0-9_]*`, 3..48"; roles "non-empty, unique, each a role of the recipe"; status in {candidate, promoted, demoted, retired}; grade in {technical, paired}; recipe_sha256 64 hex; refusals `recipe.lifecycle.bad_table`
- [ ] T004 Implement `recipeDocumentSha256` (sha256 of `recipeToJson(r).dump()`), `recipeStrategyVersions` (`role=strategy@version`, recipe order) and `gradeLabel` (verbatim labels of data-model.md) in `src/generators/recipe_lifecycle.cpp`
- [ ] T005 Write the planted-decision test skeleton `tests/core_standalone/recipe_lifecycle_check.cpp` (planted Evidence summaries built in code from the built-in catalog) and register `core.recipe_lifecycle` in `tests/generators/CMakeLists.txt`

## Phase 3: User Story 1 - Promote for one use, with its grade (P1)

**Goal**: promotion scoped to one use case and roles, technical grade labelled honestly, no score.
**Independent test**: `core.recipe_lifecycle` promote cases; `evidence.r8_kit_recipe_promote`.

- [ ] T006 [US1] Implement `decide` request checks and order of checks (contracts/lifecycle-api.md): bad_request (score, bad use case/roles, reviewer "`[a-z0-9_.-]{1,48}`", date "`YYYY-MM-DD`"), no_delete, no_listening_evidence, recipe.unknown, no_entry/retired transitions, no_evidence, evidence_integrity, checks_failed; build the full `mg.recipe.decision/1` record and the updated table in `src/generators/recipe_lifecycle.cpp`
- [ ] T007 [US1] Implement `entryStatus` (status, `stale`, `no decision`; use-case scoped) in `src/generators/recipe_lifecycle.cpp`
- [ ] T008 [US1] Implement `mg_evidence kit recipe-decide` in `tools/evidence/kit/recipes/recipe_decide.cpp`: options of contracts/kit-recipe-commands.md; MG-1044 `readIndex` + `escapesRoot` (exit 7 before opening) + size/sha256 per row + `readLedger` terminal check; manifests = indexed `mg.recipe.compose/1` JSON; MIDI re-read with the core SMF reader into per-track note counts and min/max pitch; table sha256 read at start and rechecked before replace (`table_changed`); record written with no overwrite (`exists`), table replaced atomically; register in `tools/evidence/kit/kit_commands.cpp` and `tools/evidence/CMakeLists.txt`
- [ ] T009 [US1] Add `midigenesis recipes status [--table FILE] [--use-case ID] [--json]` to `src/cli/recipes_cli.cpp` per contracts/recipes-status-cli.md (read only; no score member; without `--table` every built-in recipe is "no decision")
- [ ] T010 [US1] Add script test `tests/evidence/kit/recipes.cmake` mode `promote` (compose 3 seeds with the built `midigenesis` into a scratch run folder, write index.csv, promote, assert entry/grade/label, status scoped to use case, no "score" text in table, record or status output) and the refusal modes for changed MIDI byte, torn attempts, wrong manifest version, `--grade listening`, `--score`, `../x` index row (exit 7), existing `--out`; each asserts the table bytes unchanged; register `evidence.r8_kit_recipe_<mode>` in `tests/evidence/CMakeLists.txt`
- [ ] T011 [US1] Register `cli.recipes_status` and `cli.recipes_status_none` (no table) in `tests/generators/CMakeLists.txt`

## Phase 4: User Story 2 - Stale evidence blocks promotion (P1)

**Goal**: changed document or strategy version reads `stale`; promotion on old evidence refused.
**Independent test**: `core.recipe_lifecycle` stale cases.

- [ ] T012 [US2] Implement staleness (document sha256, strategy versions; build version reference only) and `version_unchanged` in `src/generators/recipe_lifecycle.cpp`; planted cases in `tests/core_standalone/recipe_lifecycle_check.cpp` using a catalog made with `RecipeCatalog::make` whose pop recipe differs by one range value

## Phase 5: User Story 3 - Retirement with caller audit (P2)

**Goal**: retire only with callers audited and an approved migration plus a regression map; nothing deleted.
**Independent test**: `evidence.r8_kit_recipe_retire`, `evidence.r8_kit_recipe_callers`.

- [ ] T013 [US3] Implement `parseMigrationApproval` ("from ≠ to; `to` must resolve; reason non-empty") and `fileReferencesRecipe` (manifest `recipe` object; project metadata `recipe` = `id@version`) and the retire rules (callers_unmigrated, unpaired regression map) in `src/generators/recipe_lifecycle.cpp`
- [ ] T014 [US3] Implement `mg_evidence kit recipe-callers` in `tools/evidence/kit/recipes/recipe_decide.cpp` ("at most 10000 files scanned, 8 MiB each", sorted, `*.json` and `*.mgproj`, no overwrite)
- [ ] T015 [US3] Add fixtures `tests/evidence/kit/recipes/callers/` (one manifest and one project referencing `rock_first_sketch@1`, one unrelated file) and `tests/evidence/kit/recipes/migration-rock.json`; script modes `callers` and `retire` (refused without migration, accepted with migration and paired run, `recipes show rock_first_sketch` still serves the document, `--delete` refused `no_delete`)

## Phase 6: User Story 4 - Version change pairs and demotion (P2)

**Goal**: new version decisions need a paired run and rationale; failing evidence demotes a promoted entry.
**Independent test**: `evidence.r8_kit_recipe_pair`, `core.recipe_lifecycle` demotion cases.

- [ ] T016 [US4] Implement pairs (key seed; equal tempo and title; new side = request, old side = `--pair-with`), `paired` grade rule, missing_rationale and promoted→demoted on failing checks in `src/generators/recipe_lifecycle.cpp`
- [ ] T017 [US4] Script mode `pair` in `tests/evidence/kit/recipes.cmake`: a v2 custom recipe file composed with `recipes compose --file` beside v1 on the same seeds; missing seed → unpaired; empty rationale → missing_rationale; demotion of a promoted entry with a planted out-of-range evidence song

## Phase 7: Polish

- [ ] T018 Cross-check the evidence MIDI of the promote mode with `mg_oracle_recipe` (MG-1068) inside `tests/evidence/kit/recipes.cmake`
- [ ] T019 Determinism: repeat the promote decision on a fresh copy and compare record and table bytes (SC-005); time a 15-song decision and the status listing (SC-006), recorded in the test output
- [ ] T020 Targeted tests after the final `git merge origin/round8/integ`: `recipe|r8_kit|^(governance|docs)\.` plus cli/mcp suites; regenerate any golden the `recipes status` usage line touches (command catalog) through `cmake/goldens_update.cmake`

## Dependencies

T001 → T002 → T003/T004 → T005 → US1 (T006..T011) → US2 (T012) → US3 (T013..T015) and US4 (T016..T017) → Polish.
US3 and US4 touch the same library source, so they run in sequence; fixtures (T015, T017) can be written in parallel.

## Implementation strategy

MVP = US1 (promotion with honest grade through the kit). US2 completes AC04; US3 and US4 deliver AC05 and AC06.
