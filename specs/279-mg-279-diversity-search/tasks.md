# Tasks: MG-279 Diversity search

**Input**: Design documents from `specs/279-mg-279-diversity-search/`
**Tests**: requested (test-first)

## Phase 1: Setup

- [X] T001 Record existing selection behaviour, the descriptor choice and the primary sources (with verification status) in specs/279-mg-279-diversity-search/research.md (FR-008)

## Phase 2: Foundational

- [X] T002 Declare Descriptor, descriptorDistance, NoveltyConfig/NoveltyArchive, QdGrid ("cells <= 1 000 000"), CrowdingDecision/deterministicCrowding, DiversityMethod, DiversityConfig ("evaluations 1..1 000 000", "populationSize 2..10 000"), SearchProblem, SearchIndividual, DiversityReport, runDiversitySearch<G>, baselineMetricDescriptor, CompositionSearchOptions and diversitySearchCompositions in include/midigenesis/evolution/diversity_search.h (FR-001..FR-006)
- [X] T003 Write tests/unit/test_diversity_search.cpp before the implementation (oracles, toy problem, composition search, errors)
- [X] T004 Build the test against the missing implementation and record .autonomy/evidence/MG-279/red-phase-build.log

## Phase 3: User Story 1 - Quality-diversity (P1)

- [X] T005 [US1] Test slots `gridOracle` and `toyQualityDiversityExactOptimum` (100/100 cells, exact score, determinism) in tests/unit/test_diversity_search.cpp (FR-002, SC-001)
- [X] T006 [US1] Implement QdGrid, config validation, the generic driver's quality-diversity loop and the report in src/evolution/diversity_search.cpp and the header template (FR-002, FR-004, FR-005)

## Phase 4: User Story 2 - Novelty and crowding (P2)

- [X] T007 [US2] Test slots `noveltyArchiveOracle`, `crowdingOracle`, `toyNoveltyExploresWithoutObjective`, `toyCrowdingKeepsTwoNiches` in tests/unit/test_diversity_search.cpp (FR-001, FR-003, SC-002, SC-003)
- [X] T008 [US2] Implement NoveltyArchive, deterministicCrowding and their driver loops in src/evolution/diversity_search.cpp and include/midigenesis/evolution/diversity_search.h

## Phase 5: User Story 3 - Compositions and report (P2)

- [X] T009 [US3] Test slots `compositionSearchValidLockedDeterministic` and `configErrors` in tests/unit/test_diversity_search.cpp (FR-006, FR-007, SC-004)
- [X] T010 [US3] Implement baselineMetricDescriptor and diversitySearchCompositions with MG-270 report figures in src/evolution/diversity_search.cpp

## Phase 6: Polish

- [X] T011 [P] Add a diversity search section to docs/evolution/mutation-catalog.md and MG-277..MG-280 entries plus literature pending register verification to docs/research/round2-musical-intelligence.md
- [X] T012 Run test_diversity_search, test_mutation_catalog, test_evolution; tick tasks; commit `feat(mg-279): ...` (SC-005)
- [X] T013 Run the 8-step native gate on a clean tree; commit `chore(mg-279): native gate evidence ...`

## Dependencies

T002 -> T003 -> T004 -> T006 -> T008 -> T010 -> T012 -> T013; T011 parallel.

## Implementation strategy

MVP = US1 (quality-diversity with exact oracle); US2 and US3 complete the feature in the same commit.
