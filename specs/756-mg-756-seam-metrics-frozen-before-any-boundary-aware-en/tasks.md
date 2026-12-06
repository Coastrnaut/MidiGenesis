# Tasks: Seam metrics (frozen before any boundary-aware engine) (MG-756)

**Input**: spec.md, plan.md, data-model.md, contracts/seam-api.md, research.md, quickstart.md
**Tests**: required (test-first); named tests core.r6_seam_metrics, governance.r6_seam_contract_frozen,
cli.r6_seam_metrics_in_analyze.

## Phase 1: Setup (freeze first)

- [X] T001 Write the freeze record docs/lab/engineering/rounds/round6/contracts/seam-metrics.frozen.json (schema `midigenesis.r6.seam_contract_frozen.v1`, contract path, sha256 of docs/lab/engineering/rounds/round6/contracts/seam-metrics.md, recorded_utc now, engine_features ["MG-760", "MG-766"], deviations []) and commit it before any source change

## Phase 2: Foundational

- [X] T002 Declare the public API in include/midigenesis/analysis/seam_metrics.h (seamMetricIds, SeamBoundary, SeamSongValue, SeamReport, seamReport, seamReportToJson; "values and unknown together hold all six ids")
- [X] T003 Declare `detail::seamSpecs()` / `detail::computeSeamMetrics(c)` in src/analysis/metric_families.h

## Phase 3: User Story 1 - every boundary gets seam values (P1)

**Independent test**: core.r6_seam_metrics

- [X] T004 [US1] Write tests/r6/seams/seam_metrics_check.cpp first: worked example values (pitch jump 9, density 1/6, continuity 0.2, PAC, long note 1, tonic 1, key C major), chord-map swap unchanged, one-section song `no_boundary`, boundary without melody before `no_melody_before`, all 24 R6-004 songs (boundaries = distinct section starts after tick 0; six entries each), percussion-only boundary (density defined, pitch jump and continuity unknown), report carries `cadence_scope` and `cadence_scope_flags` (FR-008), byte-identical JSON on a second run, registry has six `seam` ids with unchecked cards; register `core.r6_seam_metrics` in tests/core/CMakeLists.txt; confirm it fails to build/run before T005
- [X] T005 [US1] Implement src/analysis/metric_seam.cpp per the frozen contract (boundaries, six per-boundary values, song values, explanation text, JSON)
- [X] T006 [US1] Register the family in src/analysis/metric_registry.cpp (buildRegistry after `song`, computeExtendedMetrics, computeFamilyMetrics "seam", familySource "seam")
- [X] T007 [US1] Build and run core.r6_seam_metrics until it passes

## Phase 4: User Story 2 - reachable in analyze output (P1)

**Independent test**: cli.r6_seam_metrics_in_analyze

- [X] T008 [US2] Write tests/r6/seams/seam_cli.cmake first (analyze --all: exit 0, six ids, `seams.boundaries` count; no `seams` without --all; studio analyze seeds --n 1 lists the six ids) and register `cli.r6_seam_metrics_in_analyze` in tests/cli/CMakeLists.txt
- [X] T009 [US2] Add `out["seams"]` under `--all` in src/cli/main.cpp cmdAnalyze
- [X] T010 [US2] Regenerate registry-size dependents: docs/lab/reference/metrics/metric-catalog.md and count markers, tests/fixtures/r6_registry_report goldens and their pins in tests/fixtures/pins-manifest.json

## Phase 5: User Story 3 - frozen before the engines (P1)

**Independent test**: governance.r6_seam_contract_frozen

- [X] T011 [US3] Write tests/r6/seams/seam_contract_frozen.cmake (hash vs record or last deviation; engine started.json later than recorded_utc; no generator reference; 5 self-test cases) and register `governance.r6_seam_contract_frozen` in tests/governance/CMakeLists.txt

## Phase 6: Polish

- [X] T012 Test-count check: `ctest --preset agent-ninja-release -N -R "^(core\.r6_seam_metrics|governance\.r6_seam_contract_frozen|cli\.r6_seam_metrics_in_analyze)"` gives Total Tests: 3; run them
- [X] T013 Evidence under .autonomy/evidence/MG-756/ (command, exit code, log sha256, revision, contract sha256, `git diff --stat main...HEAD -- src/generators` empty; no user home path or credential in the evidence files, FR-013)
- [X] T014 Checklist count 0 for specs/756-*/checklists/*.md; final report

## Phase 7: Red-team fixes (2026-12-06, research out/mg756-redteam/findings.md)

- [X] T015 [US1] B3: cadence value 1 only for PAC, IAC, HC via seamCadenceCounts in src/analysis/metric_seam.cpp; registry version 2; m1 cadence_theory, m2 cadence_checker_error, m6 bands 0..1
- [X] T016 [US1] M4: scored_notes (per-track identity and note-list sha256, song hashes) in seamReportToJson; schema mg.seam_report/2 in include/midigenesis/analysis/seam_metrics.h
- [X] T017 [US1] M5: four-boundary value table, cap, no_melody_after, no_harmony_after, silent_both, tie-break fixtures and four mutation self-tests in tests/r6/seams/seam_metrics_check.cpp; boundary count from start bars
- [X] T018 [US3] B4, M1, M7, M8: code map, fixture hash, chain, start-time and widened guard checks with planted self-tests in tests/r6/seams/seam_contract_frozen.cmake (48 cases); pass line in tests/governance/CMakeLists.txt
- [X] T019 [US3] Contract update (B3, M2 by_construction, M4, m1-m7, freeze and guard rules) and deviation 1 in docs/lab/engineering/rounds/round6/contracts/seam-metrics.frozen.json (new contract hash, code map, fixture_reports_sha256)
- [X] T020 [US2] analyze --all output checks for cadence_subtype, cadence_theory and scored_notes in tests/r6/seams/seam_cli.cmake; regenerate the registry-size dependents (metric catalog, registry JSON, registry-report goldens)
- [X] T021 specs/756-*/redteam-dispositions.md: one row per finding (B1-B4, M1-M8, m1-m7)

## Dependencies

T001 before everything; T002-T003 before T005; T004 before T005; US2 and US3 need T005/T006 (US3 only T001). Core
release build is done by the lead's gate (B6: agents never build the core presets).

## Parallel

T008 and T011 touch disjoint files and can be written in parallel with T005.

## Strategy

MVP = US1 (metrics exist); then US2 (reachable), US3 (guard).
