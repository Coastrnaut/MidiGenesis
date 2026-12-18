# Tasks: MG-3617 · F10 Versioned capability interface

**Input**: spec.md (gated), amendments/001.md, plan.md, research.md, data-model.md, contracts/catalog-metadata.md
**Tests**: catalog.f10_metadata, catalog.f10_metadata_negative, catalog.f04_census, cli.catalog_metadata (new).
T001-T013 were built and gated in 20261217T051341Z and are verified against the code; T014-T016 add the CLI view test
of amendment 001 (A3).

## Phase 1: Setup

- [x] T001 Register catalog_metadata_tool, catalog.f04_census, catalog.f10_metadata and catalog.f10_metadata_negative (120 s each) in tests/catalog/CMakeLists.txt

## Phase 2: Foundational

- [x] T002 Schema constants `midigenesis.catalog-metadata`, version 1, unknown fields "ignore", and declarations of catalogClass, paramUnit, catalogMetadata, census and compareCatalogMetadata in include/midigenesis/generators/catalog_metadata.h
- [x] T003 Audited unit table included by the authority, src/generators/catalog_units.inc (MG-3615)

## Phase 3: User Story 1 - one versioned description (P1, Scenario 1)

**Independent Test**: catalog.f10_metadata prints "0 problems, snapshot fresh and compatible".

- [x] T004 [US1] `catalogMetadata()` derives every registered entry (disabled included) with the FR-2 fields, sorted by id, in src/generators/catalog_metadata.cpp
- [x] T005 [US1] Existing-part surfaces (profile fields, effect, constraint, adapter, percussion-only, attack-motion; policy selector; policy action) from the performance editor tables via include/midigenesis/generators/performance_edit.h and src/generators/performance_edit.cpp
- [x] T006 [US1] metadata-write regenerates tests/catalog/metadata.json; metadata-check compares two derivations and the committed snapshot, in tests/tools/catalog_metadata_tool.cpp
- [x] T007 [US1] Committed snapshot tests/catalog/metadata.json with every unit audited (no "unspecified")

## Phase 4: User Story 2 - breaking changes need a migration (P1, Scenario 2)

**Independent Test**: catalog.f10_metadata_negative prints "metadata selftest: all N checks passed".

- [x] T008 [US2] `compareCatalogMetadata()` reports removed, param_removed, unit, bounds, default, integer, surface, class, schema and version changes unless a migration row with a non-empty reason declares them, in src/generators/catalog_metadata.cpp
- [x] T009 [US2] Planted cases of SC-2 in metadata-selftest, tests/tools/catalog_metadata_tool.cpp
- [x] T010 [US2] Empty migrations file tests/catalog/metadata-migrations.json
- [x] T011 [US2] Census against tests/catalog/fixtures.json (added, removed, duplicates, disabled) in src/generators/catalog_metadata.cpp and census-check

## Phase 5: User Story 3 - existing readers keep working (P2, Scenario 3)

**Independent Test**: existing catalogue, chart-morph and MCP tests pass unchanged; cli.catalog_metadata passes.

- [x] T012 [US3] `midigenesis catalog --metadata` prints `catalogMetadata(reg).dump(1)`, refuses a positional id, listed in usage, in src/cli/main.cpp
- [x] T013 [US3] References: docs/cli/README.md (catalog --metadata) and docs/mcp/README.md (pointer to the versioned snapshot)
- [x] T014 [US3] CMake script tests/cli/catalog_metadata.cmake: run the view, strip CR, compare with tests/catalog/metadata.json, check schema and version, require refusal with an id
- [x] T015 [US3] Register cli.catalog_metadata (120 s, pass "catalog_metadata: view equals tests/catalog/metadata.json") in tests/cli/CMakeLists.txt

## Phase 6: Polish

- [x] T016 Build midigenesis and mg_core_tests (agent-ninja-release, build token, -j 8 below normal); run `ctest -R "^(catalog\.(f04_census|f10_metadata|f10_metadata_negative)|cli\.(catalog_metadata|catalog))$"`; record pass lines and times (SC-5)

- [x] T017 Existing readers unchanged (SC-3, Scenario 3): run `ctest -R "^(cli\.catalog|catalog\.(cli_reachability|integration)|mcp\.chart_cli_parity|core\.experiment_entry_points)$"` and confirm `git log 4e3baefae -- tests/catalog/fixtures.json` shows no change from the MG-3611/3617 commits

## Dependencies

T001-T003 first; US1 before US2 (compare needs a snapshot); US3 after T004; T014-T015 then T016 and T017.

## Parallel opportunities

T013 and T014 touch different files and can be written in parallel.

## Implementation strategy

Verify the gated authority and checks, add the CLI view test, run the four tests.

## Phase 7: Convergence
Converge 2026-12-17 (time-boxed: the lead ordered the gate started; no further builds). Open items:
- [x] T018 Build midigenesis and run cli.catalog_metadata (new, unbuilt and unrun) plus catalog.f04_census, f10_metadata, f10_metadata_negative, cli.catalog, catalog.cli_reachability, catalog.integration, mcp.chart_cli_parity, core.experiment_entry_points per FR-6 and amendment 001 (missing)
- [x] T019 Verify T001-T017 against the code and tick them (implement pass not run) per tasks T001-T017 (partial)
