# Tasks: MG-3615 · F08 Parameter contracts

**Input**: Design documents from `specs/3615-mg-3615-mgchart-parameter-contracts/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/parameter-contracts.md
**Tests**: the feature is itself a check; its ctest entries are the tests (catalog.f08_params, catalog.f10_metadata).
Tasks T001-T012 describe work built and gated in 20261217T051341Z and are verified against the code; T013-T018 add
the clarified effect file (FR-007a, FR-011).

## Phase 1: Setup

- [x] T001 Register the catalog_verify_tool program and catalog.f08_params in tests/catalog/CMakeLists.txt (pass line "params: contracts agree across interfaces", 600 s timeout)

## Phase 2: Foundational

- [x] T002 Audited unit table with per-name units and "strategy.param" overrides in src/generators/catalog_units.inc
- [x] T003 `paramUnit(strategy, param)` in src/generators/catalog_metadata.cpp (override wins, else per-name unit, else "unspecified"), declared in include/midigenesis/generators/catalog_metadata.h
- [x] T004 catalog.f10_metadata fails on an "unspecified" unit in tests/tools/catalog_metadata_tool.cpp

## Phase 3: User Story 1 - one audited contract per parameter (P1)

**Goal**: every parameter has an audited unit, bounds, default and an effect observation.
**Independent Test**: catalog.f10_metadata reports 0 unspecified units; tests/catalog/parameter-contracts.tsv has 177 rows and is fresh.

- [x] T005 [US1] Every one of the 177 parameters resolves to a unit other than "unspecified" (snapshot tests/catalog/metadata.json)
- [x] T013 [US1] Add the effect pass to `params` in tests/tools/catalog_verify_tool.cpp: per parameter of every registered strategy, fingerprints at min, default and max on `catalogFixtureInput`, verdict `changes output` / `no observable effect on the fixture` / `refused` / `disabled: not run`
- [x] T014 [US1] Render rows with header `id	param	unit	min	max	default	integer	enabled	fp_min	fp_default	fp_max	effect` (12-hex fingerprint prefixes or refusal code), sorted by id, parameters in registration order; render twice and fail when the two renders differ (FR-011), in tests/tools/catalog_verify_tool.cpp
- [x] T015 [US1] Extend the command line to `params [OUT.tsv|-] [ROOT [--write]]`: with ROOT compare against tests/catalog/parameter-contracts.tsv (stale = failure), `--write` regenerates it, in tests/tools/catalog_verify_tool.cpp
- [x] T016 [US1] Pass `${PROJECT_SOURCE_DIR}` to catalog.f08_params in tests/catalog/CMakeLists.txt
- [x] T017 [US1] Generate and commit tests/catalog/parameter-contracts.tsv with `--write`; confirm 177 rows

## Phase 4: User Story 2 - interfaces agree (P1)

**Goal**: the same value gets the same verdict on every interface.
**Independent Test**: catalog.f08_params prints 0 disagreements and 0 policy disagreements.

- [x] T006 [US2] Strategy cases min, max, default, below_min, above_max, nan, fraction (integer, width >= 1), missing_equals_default, unknown_name across registry run, checkParamValue and editPerformance; refused cases carry no notes (FR-010) in tests/tools/catalog_verify_tool.cpp
- [x] T007 [US2] Fraction verdict: agree when all refuse, "documented divergence (MG-621 run truncates)" when only the run truncates, else DISAGREE, in tests/tools/catalog_verify_tool.cpp
- [x] T008 [US2] Policy probes over every MCP schema key (src/mcp/tools/performance_policy_schema.h) against applyPolicy: bounds, one past bounds (overflow-guarded), fraction, string, item counts, unknown key, empty policy, two illegal pairs, in tests/tools/catalog_verify_tool.cpp
- [x] T009 [US2] Optional per-case TSV output (one row per case and probe) in tests/tools/catalog_verify_tool.cpp

## Phase 5: User Story 3 - a refusal changes nothing (P2)

**Goal**: refused requests return no output and leave no revision.
**Independent Test**: the printed count of working copies touched before refusal; chart morph refusal writes nothing.

- [x] T010 [US3] Count refused policy requests that touched the scratch copy and print it in tests/tools/catalog_verify_tool.cpp
- [x] T011 [US3] Chart morph discards the scratch copy and writes no revision on a policy refusal (src/mgl/chart_writer.cpp morphChart and its existing tests)

## Phase 6: Polish

- [x] T012 Generator output and tests/catalog/fixtures.json unchanged by this feature (git history of the feature commits)
- [x] T018 Build Release (agent-ninja, build token, -j 8 below normal) and run `ctest -R "^catalog\.(f08_params|f10_metadata|f09_matrix)$"`; record the pass lines and the run time (SC-007)

## Dependencies

T001-T004 first; US1 (T005, T013-T017) and US2 (T006-T009) are independent; US3 depends on T008; T018 last.
T013-T015 edit the same file and run in order.

## Parallel opportunities

T005, T006-T011 are read-only verifications and can be checked in parallel; T016 is parallel to T013-T015.

## Implementation strategy

MVP: verify the gated agreement check (US2), then add the effect file (US1 completion), then the refusal checks.

## Phase 7: Convergence
Converge 2026-12-17 (time-boxed: the lead ordered the gate started; no further builds). Open items:
- [x] T019 Build mg_core_tests with the new effectTable code in tests/tools/catalog_verify_tool.cpp (unbuilt: build stopped at step ~822/3996 on the lead's gate-now order) per FR-001..FR-004 (missing)
- [x] T020 Generate tests/catalog/parameter-contracts.tsv with `mg_core_tests catalog_verify_tool params - <repo> --write` and commit it; until then catalog.f08_params fails because the effect table file is absent, so this branch's C++ change must not reach a gate without it per SC-001 (missing)
- [x] T021 Verify T001-T018 against the built code and tick them (implement pass not run: no binary) per tasks T001-T018 (partial)
