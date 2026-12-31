# Tasks: Seed-aware comparison reports and per-leap response report (MG-2630)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/seed-compare-and-leaps.md

**Test regex (targeted run)**: `^(backlog\.r8_357\.ac0[12]|cli\.r8_357_analyze_(seeds_compare|leaps)|core\.r6_registry_report|core\.r6_seed_variance|cli\.r6_studio_analyze_seeds|cli\.r6_toolsafety_audit|governance\.(interface_index|r6_test_honesty|r6_role_subset_census))$`

## Phase 1: Setup

- [X] T001 Write RESUME.md (stage, open tasks) in specs/2630-mg-2630-extends-mg-667-registry-wide-metric-report-engine-and-seed-v/RESUME.md (moved out of the repository to C:/GIT/MidiGenesis-tmp/spec6-logs/gate-1-clean/MG-2630/RESUME.md)

Note from the hand-over note, word for word: "2026-12-22 20:10 EST: the written tasks were read against the tree and ticked; open: T014, T021, T022 (build, catalogue regeneration and the targeted run; nothing built or run yet after the merge of main ddf6e82066)."

## Phase 2: Foundational

- [X] T002 Declare `SeedComparisonRow`, `SeedComparison`, `ComparisonSample`, `seedComparison(const SeedRealise& a, const SeedRealise& b, int n, const BootstrapSettings& = {})`, `seedComparisonToJson`, `comparisonSampleToJson`, `singleSampleStatement(std::size_t columns)` and `kSeedComparisonSchema = "mg.analyze_seeds.compare.v1"` with contract comments in include/midigenesis/analysis/registry_report.h; existing declarations unchanged
- [X] T003 [P] Declare `LeapResponse`, `LeapRuleSummary`, `LeapReport`, `leapResponses(const Composition&)`, `leapReportToJson`, `kLeapReportSchema = "mg.leap_report.v1"`, `kMaxListedLeaps = 4096` in new include/midigenesis/analysis/leap_response.h (Qt-free, no I/O)

## Phase 3: User Story 1 - seed-aware comparison of two specs (P1)

**Independent test**: `backlog.r8_357.ac01` (core cases), `cli.r8_357_analyze_seeds_compare`

- [X] T004 [US1] Implement `seedComparison` in src/analysis/registry_report.cpp: "n in 1..100 (`analysis.seeds.n`); a failing realisation on either side returns its error, no partial result"; per side reuse `summarizeSeedValues`; difference = b.mean - a.mean when both means exist; difference interval only when both sides have known >= 2: one `RandomStream(settings.seed)` per metric, each of `settings.resamples` resamples draws |A| from A then |B| from B, quantile7 at (1-level)/2 and 1-(1-level)/2; `seedVariance` and `summarizeSeedValues` unchanged
- [X] T005 [US1] `seedComparisonToJson` per contracts/seed-compare-and-leaps.md (absent numbers `null`, `unknown_any`, `sample` {per_side [N, N], seed_spread, interval, note}) in src/analysis/registry_report.cpp
- [X] T006 [US1] In src/cli/studio/studio_analyze_seeds.cpp add the new row `analyze seeds-compare` (`addAnalyzeSeedsCompareCommand`, declared in src/cli/studio/studio_core.h and registered after `addAnalyzeSeedsCommand` in src/cli/studio/studio_commands.cpp) with its own closed params schema (`branch`, `n`, `spec` as `analyze seeds` plus `against` `{"type": "string", "minLength": 1, "maxLength": 4096}`; required `["against", "n", "spec"]`), its own output schema per the contract, side effect `read` and two examples (exit 0, and `--n 0` exit 2); both plans read with `ws::readLegacy` (same format and error checks as `--spec`, `studio.usage.spec_format` for a non-MGL `--against`), `spec`/`against` {file, sha256} only; the `analyze seeds` row, handler and catalog stay byte-identical
- [X] T007 [US1] Core cases in new tests/core_standalone/seed_comparison_check.cpp (`ac01`): hand-computed A = 1..5, B = 2..6 (means 3 and 4, difference 1, SD sqrt(2.5) each, identical intervals on two runs); all-unknown side → nulls, never 0; one-known side → mean only, no intervals; same realiser both sides → difference 0 with finite interval; failing realisation → error, no result; row count == `metricCount()`; byte-identical JSON on two runs; planted fault (difference computed as a - b) must fail
- [X] T008 [US1] CLI script tests/cli/studio/analyze_seeds/r8_357_analyze_seeds_compare.cmake (`cmake_minimum_required(VERSION 3.25)` first line): two fixture plans, `--n 3 --clock --seed`, both hosts equal, two runs equal, golden tests/fixtures/r6_registry_report/analyze_seeds_compare_pop_n3.json; `--against` missing file → 3, non-MGL → 2; the MG-667 golden analyze_seeds_pop_n5.json still matches `analyze seeds`

## Phase 4: User Story 2 - single-sample reports say so (P1)

**Independent test**: `backlog.r8_357.ac01` (sample cases)

- [X] T009 [US2] `singleSampleStatement(columns)` and `comparisonSampleToJson` in src/analysis/registry_report.cpp: "perSide all 1, both flags false, note \"one sample per side: no seed spread or interval; use studio analyze seeds-compare for seed-aware comparison\""
- [X] T010 [P] [US2] MCP `evaluate.compare` in src/mcp/tools/evaluation_tools.cpp `compare()`: `r["sample"] = comparisonSampleToJson(singleSampleStatement(2))`; output schema gains `"sample"` (object with required per_side, seed_spread, interval, note) in `properties` only, the result's `required` list unchanged
- [X] T011 [P] [US2] Role tool `evaluate_compare` in src/orchestration/durable_critique.cpp (line ~546): add the same `sample` object to its result JSON; nothing else changes
- [X] T012 [P] [US2] `orch::comparisonSample(const MetricComparison&)` (one per column) declared in include/midigenesis/orchestration/compare_metrics.h and defined in src/orchestration/compare_metrics.cpp; `MetricComparison::toJson()` and `fingerprint` untouched
- [X] T013 [US2] Sample cases in tests/core_standalone/seed_comparison_check.cpp (`ac01`): `evaluate.compare` through the MCP tool registry on a planted in-memory project (every earlier member equal to a run without the change: compare the JSON with `sample` removed against a stored expectation), the role tool result on two planted versions, `comparisonSample` on a planted MG-502 comparison with its fingerprint equal before and after; no provider object is created
- [x] T014 [US2] Run `governance.r6_role_subset_census` and `cli.r6_toolsafety_audit`; if tests/cli/studio/toolsafety/census.golden.json hashes the `evaluate.compare` output schema, regenerate it in the same commit and say so in the commit message (gate 4c review 2026-12-25: governance.r6_role_subset_census and cli.r6_toolsafety_audit passed in gate 4c)

## Phase 5: User Story 3 - per-leap response report (P2)

**Independent test**: `backlog.r8_357.ac02`, `cli.r8_357_analyze_leaps`

- [X] T015 [US3] Implement `leapResponses` in new src/analysis/leap_response.cpp (collected by the mg_core analysis sources; add it to the source list if the list is explicit): line = `melodyNotes(c)`; leap |iv| >= 5; recovery qualified for every leap, answered at step 1 only by the `melody.leap_recovery` rule of src/analysis/analysis.cpp:368; gap fill qualified when an interval follows, step 1..3 by the accumulation of src/analysis/metric_interval.cpp (`interval.gap_fill`); positions from `c.timeMap.positionAt(note.start)`; per-rule unknown exactly when the registered metric is unknown (its reason); "no leaps" → coverage and share null; list capped at `kMaxListedLeaps` with `leapsTotal`
- [X] T016 [US3] `leapReportToJson` per contracts/seed-compare-and-leaps.md in src/analysis/leap_response.cpp
- [X] T017 [US3] New studio row `analyze leaps` in new src/cli/studio/studio_analyze_leaps.cpp (closed params schema with `branch` only, side effect `read`, output schema, example `studio analyze leaps --input {song} --json` exit 0); declare `addAnalyzeLeapsCommand` in src/cli/studio/studio_core.h and register it after `addAnalyzeSeedsCommand` in src/cli/studio/studio_commands.cpp
- [X] T018 [US3] Cases in new tests/core_standalone/leap_response_check.cpp (`ac02`): planted all-step melody (both rules coverage/share null, "no leaps", matching unknown metrics); planted melody with an at-once answer, a step-3 gap fill and a last-move leap (expected per-leap judgements of spec US3 scenario 2, late count 1 under gap fill, 0 under recovery); four-note melody (recovery unknown, gap fill judged); no melody (both unknown); shares equal `registryReport()` values on every metric reference fixture song; more than 4,096 leaps lists 4,096 and counts all; planted fault (gap fill judged at step 1 only) must fail
- [X] T019 [US3] CLI script tests/cli/studio/analyze_leaps/r8_357_analyze_leaps.cmake (`cmake_minimum_required(VERSION 3.25)` first line): planted song, both hosts equal, golden tests/fixtures/r6_registry_report/analyze_leaps_planted.json, no directory path in the output

## Phase 6: Polish

- [X] T020 Register `backlog.r8_357.ac01` (seed_comparison_check, PASS_REGULAR_EXPRESSION "seed_comparison_check: OK", TIMEOUT 300) and `backlog.r8_357.ac02` (leap_response_check, "leap_response_check: OK", TIMEOUT 300) in tests/registry_report.cmake; `cli.r8_357_analyze_seeds_compare` and `cli.r8_357_analyze_leaps` next to `cli.r6_studio_analyze_seeds` in tests/cli/CMakeLists.txt; rows in tests/governance/gate_core_step/core-step-dropped-tests.tsv where the core filter drops them (kept sorted); entries in tests/r6/end_user_paths/honesty-reasons.json for the new driver programs
- [x] T021 Regenerate tests/resources/generated/reference/interfaces/interface-index.json (new rows `analyze leaps` and `analyze seeds-compare`, schema literals `mg.analyze_seeds.compare.v1` and `mg.leap_report.v1`) and check with -DMODE=check ("0 defects"); document both commands in docs/cli/studio-cli.md (gate 4c review 2026-12-25: interface-index.json has the rows analyze leaps and analyze seeds-compare, governance.interface_index passed in gate 4c; the commands are documented in docs/cli/README.md (docs/cli/studio-cli.md does not exist))
- [ ] T022 Build the needed targets, run the test regex above, fill plan Results in specs/2630-mg-2630-extends-mg-667-registry-wide-metric-report-engine-and-seed-v/plan.md

## Dependencies

T002 → US1 and US2; T003 → US3. T005 needs T004; T006 needs T005; T008 needs T006. T009 → T010..T013. T016 needs T015;
T017 needs T016; T019 needs T017. T020..T022 after all stories.
Parallel: T003 with T002; T010, T011, T012 touch different files [P]; T007 and T013 are cases in one file (sequential).

## Strategy

MVP is US1 (AC-1 seed-aware comparison). US2 completes AC-1 for the single-sample reports, US3 delivers AC-2. Split:
showing the sample statement in the compare metrics panel (src/gui/compare_metrics_panel.cpp) and the per-leap list in
the studio needs a new id in the studio window slot.

## Phase 7: Convergence

- [ ] T023 Show the MG-502 sample statement (`orch::comparisonSample`) where a person sees the MG-502 comparison (compare metrics panel, src/gui/compare_metrics_panel.cpp) or in another product entry point; today only seed_comparison_check calls it, so the fourth listed report is not reached, per FR-005, SC-003 (partial) (built 2026-12-31 in this id, as research's note of 2026-12-25 asks: the panel says it under its table)
- [x] T024 Turn backlog.r8_357.ac01/ac02 and cli.r8_357_analyze_* red with the code plants planted-2630-{unknown-zero,late-fill,sample-spread}.patch (outside the repository), per SC-002, SC-005, FR-005 and group brief rule 4 (missing)

## Gate 4c review (2026-12-25)

- T022 stays open: the build and every test of the regex passed in gate 4c, but plan.md has no Results section.
- T023 stays open: comparisonSample is still called only by seed_comparison_check (unbuilt product path, FR-005/SC-003).
