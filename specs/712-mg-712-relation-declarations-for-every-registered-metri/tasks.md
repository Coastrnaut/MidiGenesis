# Tasks: Relation declarations for every registered metric (MG-712, R6-138)

**Input**: spec.md, plan.md, data-model.md, contracts/metric-relations.md, research.md, quickstart.md
**Tests**: required (test-first); named test `core.r6_metric_relation_declarations`.

## Phase 1: Setup

- [X] T001 Register `core.r6_metric_relation_declarations` (program `r6_metric_relation_declarations_check`, args: repo root) in tests/core/CMakeLists.txt with PASS_REGULAR_EXPRESSION "r6_metric_relation_declarations_check: OK"

## Phase 2: Foundational

- [X] T002 Declare `MetricRelation` {relation, kind, map, tolerance (default 1e-9), reason}, `MetricCard::relations`, `MetricRelationRow`, `metricRelationKeys()`, `metricRelationRows()`, `validateMetricRelationRows()`, `metricRelationsCanonical()`, `metricRelationsSha256()`, `metricRelationsMarkdown()` in include/midigenesis/analysis/metric_registry.h (kinds exactly "invariant"|"equivariant"|"known-change"|"undeclared")

## Phase 3: User Story 1 - every metric declares its behaviour under every relation (P1)

**Independent test**: count, planted defects, MG-287 rows, card field.

- [X] T003 [US1] Write tests/r6/metamorphic/relation_declarations_check.cpp: count = registry size x 9 with every pair once (US1-1); planted unknown id (US1-2); planted unknown relation, unknown kind, equivariant without map, known-change without direction, empty reason, duplicate, missing pair (US1-3); MG-287 studied metrics tempo_scale invariant 1e-9 and velocity_scale invariant with MG-287 tolerance (0.05 for rhythm.accent_alignment), reason cites MG-287 (US1-4); every invariant row has a reason and every undeclared row states a doubt (US1-5); fails to build before T004-T006
- [X] T004 [US1] Write src/analysis/metric_relations_data.cpp: reason dictionary and one row per registered metric (118) with nine cells, expansion to rows, validation (one message per defect, messages per contracts/metric-relations.md)
- [X] T005 [US1] Attach expanded relations to every card in buildRegistry in src/analysis/metric_registry.cpp (and add the data file to the analysis source list in src/CMakeLists.txt if sources are listed)
- [X] T006 [US1] Build Release and run `ctest -R "^core\.r6_metric_relation_declarations$"` for the US1 checks

## Phase 4: User Story 2 - frozen by hash and visible (P2)

- [X] T007 [US2] Extend the test: card relations equal rows of the id (US2-3); committed document equals the regenerated text, CRLF tolerant (US2-1); changing one reason changes the hash (US2-2); `--write <repo>` mode writes the document
- [X] T008 [US2] Implement canonical text, sha256 and markdown (schema label, hash, regeneration command, counts per kind and relation x kind, per-metric table, reason dictionary) in src/analysis/metric_relations_data.cpp
- [X] T009 [US2] Generate docs/lab/engineering/rounds/round6/metric-relations.md with the `--write` mode and commit it

## Phase 5: Polish

- [X] T010 Count check: `ctest --preset agent-ninja-release -N -R "^(core\.r6_metric_relation_declarations)"` reports Total Tests: 1
- [X] T011 Run the named test in Release and write .autonomy/evidence/MG-712/ (command, exit code, log sha256, revision)
- [X] T012 Checklist count 0 (`grep -c "\- \[ \]" specs/712-*/checklists/*.md`) and the final report (core-release build/tests run by the lead's gate, B6)

## Dependencies

T001, T002 -> T003 -> T004 -> T005 -> T006 -> T007 -> T008 -> T009 -> T010..T012. US2 depends on US1's data.

## Parallel

None worth splitting (one data file and one test file). MVP = US1.
