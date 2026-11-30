# Tasks: MG-252 Catalog integration

**Input**: Design documents from `specs/252-mg-252-catalog-integration/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/catalog-integration.md, quickstart.md
**Tests**: requested (test-first; constitution principle V).

## Phase 1: Setup

- [X] T001 Record the start baseline (292 strategies, 36 categories, 118 baseline, `cli.catalog` "292 strategies") in `.autonomy/evidence/MG-252/` notes of the feature-check log (FR-008)

## Phase 2: Foundational (test-first)

- [X] T002 Register CTest entries `catalog.integration`, `catalog.integration_negative` (catalog_tool subcommands) and `catalog.cli_reachability` (CMake script) plus `cli.catalog_describe`, `cli.catalog_describe_unknown`, `cli.generate_strategy_*` in `tests/CMakeLists.txt` before the implementation exists (FR-002..FR-005, FR-009, FR-010)
- [X] T003 Write the integration-check driver and self-test in `tests/tools/catalog_tool.cpp` against the not-yet-existing header `midigenesis/generators/catalog_integration.h`; build and record the failing (red) build in `.autonomy/evidence/MG-252/red-phase-build.log` (constitution V)

## Phase 3: User Story 1 - Every strategy is complete and counted (P1)

**Goal**: >= 250 strategies, each with complete metadata from closed vocabularies. **Independent test**: `catalog_tool integration-check` and `integration-selftest`.

- [X] T004 [US1] Declare `kCatalogStrategyTarget = 250`, `CatalogGap`, `catalogCategoryVocabulary()`, `isCatalogId()`, `isCatalogParamName()`, `validateCatalogMetadata()` in `include/midigenesis/generators/catalog_integration.h` (contract: id `^[a-z][a-z0-9_]{0,63}$`, param name `^[a-z][a-z0-9_]{0,31}$`) (FR-001, FR-003)
- [X] T005 [US1] Implement them in `src/generators/catalog_integration.cpp`: unique id/name, version >= 1, category in the 36-name vocabulary, >= 1 role without duplicates, description >= 20 chars, non-empty provenance, parameters with unique valid names, finite min < max, min <= default <= max, non-empty description; count gap below target (FR-001, FR-003)
- [X] T006 [US1] Implement run checks in `tests/tools/catalog_tool.cpp`: two fixture runs identical, non-empty, in span/register/velocity, fingerprint equals `docs/catalog/fixtures.json`, unique fingerprints across ids (FR-002, FR-003)
- [X] T007 [US1] Implement `integration-selftest` in `tests/tools/catalog_tool.cpp` with hand-built defective registries (short registry, empty provenance, unknown category, default outside range, bad id, duplicate role, bad parameter name, non-deterministic strategy) each required to be detected (FR-010)
- [X] T008 [US1] Implement genre-profile reference checks (every `genreProfiles()` role strategy exists and declares that role) in `tests/tools/catalog_tool.cpp` (FR-006)

## Phase 4: User Story 2 - Reachable by id from every path (P1)

**Goal**: CLI describe/run/compose and MGL reach every id. **Independent test**: `catalog.cli_reachability`, `cli.generate_strategy_*`, MGL section of `catalog.integration`.

- [X] T009 [US2] Add `midigenesis catalog <id>` (metadata + `fixture_sha256=` + `notes=`; unknown id exit 5) and update usage in `src/cli/main.cpp` (FR-005)
- [X] T010 [US2] Add `--strategy ROLE=ID[,ROLE=ID]` to `generate` in `src/cli/main.cpp`, populating `strategyOverride`; unknown role/id or malformed item -> `cli.strategy` exit 5 (FR-005)
- [X] T011 [US2] Write `tests/cli/catalog_reachability.cmake`: list ids, describe each, compare fingerprints with the committed fixtures via `string(JSON)` (FR-005, SC-002)
- [X] T012 [US2] Implement MGL reachability in `tests/tools/catalog_tool.cpp`: semantic validation and compile of `MGL 1 / KEY D_MINOR / TEMPO 128 / SECTION S 2 BARS / TRACK T { ENGINE <id>; ROLE <role> }`, track with the engine has >= 1 note (FR-004)

## Phase 5: User Story 3 - Documented results (P2)

- [X] T013 [US3] Generate `docs/catalog/integration.md` via `catalog_tool integration-report` (counts vs target, per category/role, path table, profile references, gaps found and fixed); check compares ignoring CR (FR-007)

## Phase 6: Polish & verification

- [X] T014 Fix any integration gaps found with minimal metadata/registration changes; record them in the report; confirm no fixture hash or baseline change (FR-008)
- [X] T015 Configure, build Debug and Release (`-j 16`, /W4 /WX), run `ctest --preset windows-msvc-release -R "catalog|baseline|cli"`, core-only configure/build/`ctest -R "core|catalog"`; save to `.autonomy/evidence/MG-252/feature-check.log` with timings (SC-001..SC-005)
- [X] T016 Commit `feat(mg-252): ...` with spec artifacts, code, docs and evidence

## Dependencies

T001 -> T002 -> T003 -> (T004, T005) -> T006..T008 -> T009..T012 -> T013 -> T014 -> T015 -> T016.
Parallel: T009/T010 (CLI) with T011 (script) once T004/T005 exist; T007 with T008.

## Implementation strategy

MVP = US1 (target enforced and metadata complete). US2 adds the CLI gap fix and per-path reachability; US3 the report.

## Phase 7: Convergence

- [X] T017 Align the self-test output line in specs/252-mg-252-catalog-integration/contracts/catalog-integration.md and quickstart.md with the implemented `integration selftest: all N defects detected` per plan: contracts (partial)
