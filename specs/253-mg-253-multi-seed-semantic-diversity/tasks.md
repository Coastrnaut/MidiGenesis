# Tasks: MG-253 Multi-seed semantic diversity

**Input**: Design documents from `specs/253-mg-253-multi-seed-semantic-diversity/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/semantic-diversity.md, quickstart.md
**Tests**: requested (test-first; constitution principle V).

## Phase 1: Setup

- [X] T001 Record the measurement-spike summary (v1 descriptor closest pairs, bimodal seed distances, 63 seed-independent, 6 limited) in the report history section planned for `docs/catalog/semantic-diversity.md` (FR-007, research.md)

## Phase 2: Foundational (test-first)

- [X] T002 Register CTest `catalog.semantic_diversity` (`catalog_tool diversity-check`, TIMEOUT 900) and `catalog.semantic_diversity_negative` (`catalog_tool diversity-selftest`) in `tests/CMakeLists.txt` (FR-003..FR-009)
- [X] T003 Write `diversity-check`, `diversity-report` and `diversity-selftest` in `tests/tools/catalog_tool.cpp` against the not-yet-existing `midigenesis/generators/semantic_diversity.h` and `SeedPolicy`; record the failing build in `.autonomy/evidence/MG-253/red-phase-build.log` (constitution V)

## Phase 3: User Story 1 - Seeds give musically different material (P1)

- [X] T004 [US1] Add `enum class SeedPolicy { Open, Limited, Independent }`, `seedPolicyName()`, `StrategyInfo::seedPolicy` (default Open) and `seedPolicyReason`, and `GeneratorRegistry::declareSeedPolicy(id, policy, reason)` ("reason required" for Limited/Independent: `registry.bad_policy`; unknown id: `registry.unknown` (existing registry code)) in `include/midigenesis/generators/math.h` and `src/generators/math_engines.cpp` (FR-002)
- [X] T005 [US1] Implement `semanticDescriptor`, `semanticDistance`, `seedSetDistance`, `semanticClasses` and the threshold constants in `include/midigenesis/generators/semantic_diversity.h` and `src/generators/semantic_diversity.cpp` (FR-001)
- [X] T006 [US1] Declare seed policies with per-family reasons from one table in `src/generators/catalog.cpp` (`applySeedPolicies`), outputs unchanged (FR-002, FR-009)
- [X] T007 [US1] Enforce policies in `diversity-check`: open >= 4 classes (merge < 0.10) and mean >= 0.25; limited >= 2 distinct outputs and not meeting the open rule; independent = 8 equal fingerprints; undeclared all-equal fails (FR-003)
- [X] T008 [US1] Extend MG-252 `validateCatalogMetadata` in `src/generators/catalog_integration.cpp` to require a reason for non-open policies; print `seed_policy=` (and reason) in `midigenesis catalog <id>` in `src/cli/main.cpp` (FR-002, contracts)

## Phase 4: User Story 2 - No near-duplicate strategies (P1)

- [X] T009 [US2] All-pairs `seedSetDistance` with threshold 0.20 and 25 closest pairs in `tests/tools/catalog_tool.cpp` (FR-004)

## Phase 5: User Story 3 - Coverage matrix and alias audit (P2)

- [X] T010 [US3] Five contexts x 8 seeds per strategy (valid / typed refusal / empty), instability detection (invalid output, two-run mismatch, exception) failing unless disabled with a reason, in `tests/tools/catalog_tool.cpp` (FR-005)
- [X] T011 [US3] Exact alias audit over (seed, context) fingerprints across strategies in `tests/tools/catalog_tool.cpp` (FR-006)
- [X] T012 [US3] Generate `docs/catalog/semantic-diversity.md` (thresholds, descriptor, policy table with reasons and observed classes, lowest open strategies, closest pairs, coverage matrix, alias audit, instability result, spike history) with staleness check (FR-007)

## Phase 6: Negative tests & polish

- [X] T013 Self-test in `tests/tools/catalog_tool.cpp`: descriptor oracle (hand-counted shingles, octave-transposition invariance, accent sensitivity, identical 0 / disjoint 1) and planted defects (undeclared independent, false independent, open with too few classes, near-duplicate, exact alias, unstable) (FR-008)
- [X] T014 Regenerate `docs/catalog/integration.md` if the MG-252 report changes; confirm fixtures/baseline unchanged (FR-009)
- [X] T015 Configure; build Debug and Release `-j 16`; `ctest --preset windows-msvc-release -R "catalog|baseline|cli|mcp_generators"`; core-only configure/build/`ctest -R "core|catalog"`; save to `.autonomy/evidence/MG-253/feature-check.log` with timings (SC-001..SC-005)
- [X] T016 Commit `feat(mg-253): ...` with artifacts, docs and evidence

## Dependencies

T001 -> T002 -> T003 -> T004 -> T005 -> T006 -> T007/T008 -> T009 -> T010 -> T011 -> T012 -> T013 -> T014 -> T015 -> T016.
Parallel: T004 and T005 (different files); T008 alongside T009.

## Implementation strategy

MVP = US1 (policy metadata + seed diversity enforcement). US2 near-duplicates, US3 coverage/alias, then report.

## Phase 7: Convergence

- [X] T017 Document in the generated report (tests/tools/catalog_tool.cpp, docs/catalog/semantic-diversity.md) how an unstable strategy is disabled with a reason (registry disable plus a reason recorded in this report and the catalog) and that none were needed per FR-005 (partial)
