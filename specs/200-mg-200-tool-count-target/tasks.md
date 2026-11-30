# Tasks: MG-200 Tool count target

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/catalog.md, quickstart.md
**Tests**: required (test-first; red phase recorded before implementation)

## Phase 1: Setup

- [X] T001 Create include/midigenesis/mcp/catalog.h (kToolTarget = 100, toolCatalog, toolCatalogMarkdown) with stub src/mcp/catalog.cpp (FR-001, FR-004)

## Phase 2: Foundational

- [X] T002 Write failing tests tests/unit/test_mcp_catalog.cpp: `countsMatchRegistry` (tool_contracts = registry size, distinct_operations = contracts - variants), `noAliases` (aliases empty), `variantsAreTheRoleConveniences` (hand-written oracle: generator.arpeggio, generator.bass, generator.chords, generator.drums, generator.melody vary generator.run), `syntheticAliasIsReported` (copy of score.summary under another name -> alias pair, target not met), `strategiesDiscoverableAndDistinct` (page engines.search to the end: distinct ids == total >= 100; equals catalog count), `targetMet`, `documentIsCurrent` (docs/mcp/tool-catalog.md == toolCatalogMarkdown); MG-200 step in tests/core_standalone/mcp_check.cpp; red log .autonomy/evidence/MG-200/red-phase-build.log (SC-001..SC-003)

## Phase 3: User Story 1 - Honest count (P1)

- [X] T003 [US1] Implement toolCatalog (tool rows, aliases, variants, strategy counts from engines.search/evolve.operators/arrangement.templates/metrics.catalog through ToolRegistry::call, target) in src/mcp/catalog.cpp (FR-001, FR-002, FR-003)

## Phase 4: User Story 2 - Generated catalog (P1)

- [X] T004 [US2] Implement toolCatalogMarkdown and `midigenesis_mcp --print-catalog` in src/mcp/catalog.cpp and src/mcp/main.cpp; generate docs/mcp/tool-catalog.md (FR-004)
- [X] T005 [US2] Add CTest `mcp.tool_catalog_current` (tests/cmake/mcp_catalog_test.cmake: run --print-catalog, compare with the doc after CRLF normalization) in tests/CMakeLists.txt (SC-003)

## Phase 5: Polish

- [X] T006 [P] Link the catalog and the counting rule from docs/mcp/protocol.md
- [X] T007 Build Debug/Release, Release CTest `mcp`, core-only preset; save .autonomy/evidence/MG-200/feature-check.log

## Dependencies

T001 -> T002 (red) -> T003 -> T004 -> T005 -> T006 -> T007.

## Implementation Strategy

MVP = US1 (catalog with counts and alias gate); then the generated document and its currency test. No tool is added (FR-005).
