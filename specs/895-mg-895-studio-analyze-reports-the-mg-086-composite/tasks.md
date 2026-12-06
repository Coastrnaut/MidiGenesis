# Tasks: `studio analyze` reports the MG-086 composite scores (MG-895)

**Input**: specs/895-mg-895-studio-analyze-reports-the-mg-086-composite/ (spec.md, plan.md, research.md, data-model.md, contracts/studio-analyze-composite.md, quickstart.md)
**Tests**: requested (acceptance names cli.r6_studio_analyze_composite); written first.

## Phase 1: Setup

- [ ] T001 Write tests/cli/studio/album_export/r6_studio_analyze_composite.cmake (fixtures a/b/c in WORK, legacy equality of profile/score/coverage/basis/source on midigenesis_ws and midigenesis_studio_core, note = legacy profileNote for source default, interpretation text, excluded array, report unchanged with --composite, refusals, report sha256 pins, sha256 pins of the whole legacy `midigenesis analyze` output on song a with and without `--weights jazz` for FR-005) and register cli.r6_studio_analyze_composite in tests/cli/CMakeLists.txt
- [ ] T002 Take the report and legacy pins from the pre-feature build (`-DPRINT_PINS=ON`) and write them into tests/cli/studio/album_export/r6_studio_analyze_composite.cmake

## Phase 2: Foundational

- [ ] T003 Add `struct CompositeChoice { profile, source, note }` and `chooseCompositeProfile(const Composition&, const std::optional<std::string>& explicitWeights)` to include/midigenesis/analysis/analysis.h and src/analysis/analysis.cpp, moving the MG-634 rule and note texts verbatim from src/cli/main.cpp
- [ ] T004 Use chooseCompositeProfile in legacy cmdAnalyze in src/cli/main.cpp; output byte-identical (same keys, same order of assignment, profileNote only when note is non-empty)

## Phase 3: User Story 1 - The composite on the studio route (P1)

- [ ] T005 [US1] In src/cli/studio_album_export.cpp cmdAnalyze: with `composite` true, choice = chooseCompositeProfile(score, weights), profile = weightProfileFor(choice.profile), s = compositeScore(computeMetrics(score), profile); add `composite` {profile, score (number 0..1), coverage (number 0..1), basis (authored | derived | neutral), source (explicit | project | default), excluded (array of metric ids), interpretation "explained estimate, not a judgement of quality", note when non-empty}
- [ ] T006 [US1] Add `composite` (boolean) and `weights` (string, 1..64) to the analyze params schema, the optional `composite` object to the output schema, and the example `studio analyze --composite --input {song} --json` in analyzeCatalog() (src/cli/studio_album_export.cpp)

## Phase 4: User Story 2 - Nothing changes without the option (P1)

- [ ] T007 [US2] Refusals in cmdAnalyze: `weights` without `composite`, or an unknown profile, return `studio.usage.weights` (exit 2) before any score is printed
- [ ] T008 [US2] Run (tests/cli/CMakeLists.txt registrations) cli.r6_studio_analyze_composite and cli.r6_studio_analyze, cli.r6_studio_analyze_seeds and the legacy analyze tests (`-R "analyze"`): all pass

## Phase 5: User Story 3 - Documented (P2)

- [ ] T009 [P] [US3] Regenerate docs/lab/reference/cli/command-catalog.md (`mg_core_tests r6_studio_catalog_check docs docs/lab/reference/cli/command-catalog.md --write`) and update the `studio analyze` row of docs/cli/README.md and the catalog row summary in src/cli/studio_album_export.cpp (mentions --composite)
- [ ] T010 [P] [US3] Regenerate the CLI reference (docs/lab/engineering/rounds/round6/evidence-release/cli.md via scripts/experiments/evidence.py cli-reference) and update docs/lab/reference/cli/parity-map.json / parity-report.md if governance.r6_cli_parity requires; run `-R "^governance\.(r6_studio_catalog|r6_cli_parity|r6_cli_reference)"`

## Phase 6: Polish

- [ ] T011 Write specs/895-mg-895-studio-analyze-reports-the-mg-086-composite/implementation-notes.md (design, test results, reversible decisions, MG-891 merge note)

## Dependencies

T001 → T002 (pre-feature build) → T003 → T004 → T005..T007 → T008 → T009, T010 (parallel) → T011.
