# Tasks: Calibration distributions, a recorded screen reference set and genre-neutral ranges (MG-2417)

**Beside a tick**: "gate 32" is run 20261230T231236Z at cd0451833d (C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log, sha256 a8c23d45e4), tests no. 1175, 1339, 2240, 2241, 3812 and 4208 Passed. "night B3" is the independent reader's yes in C:/GIT/MidiGenesis-tmp/closeout/reads-nightB3.md, block 2 (kept as reads-nightB3-fixed-1230.md, sha256 fd8a6bc80f), read at cd0451833d. Ticked by hand from that report on 2026-12-30.

**Input**: spec.md, plan.md, data-model.md, contracts/calibration-and-reference-set.md
**Feature CTest regex**: `^backlog\.r8_144\.ac0[1-3]$`; targeted with `^test_mcp_evaluation$`,
`^cli\.r6_studio_screen$`, `^core\.metric_baseline$`, `^governance\.interface_index$`
**Planted faults** (each must turn a test red):
- PF-1: MG-273 behaviour (no distribution) -> ac01 fails.
- PF-2: distribution taken from `syntheticCalibrationSet()` instead of the rich set `evaluate.metrics` uses -> ac01's
  quantile equality fails.
- PF-3: flag accepted without a style -> ac01 expects `mcp.evaluate.calibration_needs_style`.
- PF-4: digest over sources in given order -> ac02's reorder check fails.
- PF-5: digest without the version -> ac02's one-note change check fails.
- PF-6: one style returning a style-specific advisory range -> ac03 fails.

## Phase 1: Setup

- [x] T001 (gate 32; night B3) Register `backlog.r8_144.ac01` and `backlog.r8_144.ac03` in tests/qt/CMakeLists.txt beside `backlog.mg_3076.*` (line 648): `add_test(NAME backlog.r8_144.ac01 COMMAND mg_qt_tests test_mcp_evaluation calibrationDistribution)`, `... ac03 ... genreNeutralRanges`, TIMEOUT 300 and the PATH/QT_QPA_PLATFORM=offscreen/QT_PLUGIN_PATH environment.
- [x] T002 (gate 32; night B3) Register `backlog.r8_144.ac02` in tests/generators/CMakeLists.txt: `mg_test_program(mg_core_tests mg2417_reference_set_check core_standalone/mg2417_reference_set_check.cpp)`, link mg_core, PASS_REGULAR_EXPRESSION "mg2417_reference_set_check: OK".

## Phase 2: User Story 1 - calibration distribution (P1)

- [x] T003 (gate 32; night B3) [US1] Add slot `calibrationDistribution` to tests/unit/test_mcp_evaluation.cpp: open a fixture project, call `evaluate.metrics` with `style: "pop_rock", calibration_detail: true` over all pages; for every item, compare `calibration_distribution` with `analysis::findTarget(analysis::calibrateMetrics(analysis::richCalibrationSet()).value(), "pop_rock", id)` field by field (exact doubles); insufficient targets give `{sufficient:false, known, total}`; the flag without style is refused `mcp.evaluate.calibration_needs_style`; the call without the flag and with `calibration_detail: false` are byte-equal and have no `calibration_distribution`; the existing test_mcp_evaluation slots stay unchanged as the golden for the default output (PF-1..PF-3).
- [x] T004 (gate 32; night B3) [US1] Implement in src/mcp/tools/evaluation_tools.cpp `metrics` (line 332): read `calibration_detail`; refuse without style; per item write `calibration_distribution` per data-model.md ("`held_out_coverage` number|null", `band_degenerate` from `analysis::degenerateBand`), also in compact output; add the input schema (line 768: `{"type":"boolean","description":"with a style: each item's calibration distribution (synthetic set, see calibration_set)"}`) and the optional item field in the output schema (line 780).

## Phase 3: User Story 3 - genre-neutral ranges (P1)

- [x] T005 (gate 32; night B3) [US3] Add slot `genreNeutralRanges` to tests/unit/test_mcp_evaluation.cpp: parse `analysis::registryJson()`; for every metric `target_range == [findMetricSpec(id)->targetLow, targetHigh]`; build every profile of `genreWeightProfiles()`, `presetWeightProfiles()`, `extraWeightProfiles()` and call `weightProfileFor` for each name (an error result such as range.not_gated is ignored; only the registry is checked), then `registryJson()` is byte-identical; `evaluate.metrics` advisory_low/high per metric are equal with no style and with every `analysis::styleNames()` entry (non-compact); `analysis::registryMarkdown()` contains "Target ranges are advisory, genre-neutral documentation defaults" (PF-6). No product code change.

## Phase 4: User Story 2 - screen reference set (P2)

- [x] T006 (gate 32; night B3) [US2] Write tests/core_standalone/mg2417_reference_set_check.cpp: two references; with `options.recordReferenceSet = true` the report has `reference_set` {count 2, sources sorted by label with provenance and version, digest "sha256:<64 hex>", threshold 0.35, threshold_status "uncalibrated"}; the same run twice equal; sources reversed: same digest; one reference note changed (no stated version): digest differs; no sources: count 0 and the digest of the empty text; without the option the report has no `reference_set` key and equals the report with `recordReferenceSet = false`; `cli.r6_studio_screen` (golden report) stays unchanged (PF-4, PF-5).
- [x] T007 (gate 32; night B3) [US2] Add `bool recordReferenceSet = false;` to `ScreenOptions` (include/midigenesis/analysis/originality_screen.h:62) and write `reference_set` in src/analysis/originality_screen.cpp using the per-source version rule (`contentVersion`, line 211) and `sha256Hex` over lines `label\tprovenance\tversion\n` sorted by label.
- [x] T008 (gate 32; night B3) [US2] `--record-reference-set` in src/cli/studio/studio_screen.cpp `cmdScreen` (line 121) and its params schema; bundle option `screenRecordReferenceSet` in include/midigenesis/export/package.h (line 188) copied into `screenOptions` at src/export/package.cpp:1521.

## Phase 5: Polish

- [x] T009 (gate 32; night B3) Document `calibration_detail` and `--record-reference-set` (docs/cli/README.md, MCP tool description text); run the targeted tests; confirm `core.metric_baseline` and `cli.r6_studio_screen` unchanged and no value, band, threshold or registry row changed.

## Dependencies

T001-T002 first; US1, US3 and US2 independent; T009 last. T007/T008 touch the same struct and command as MG-2304 T007/T008 (additive fields; merge either order).

## Parallel examples

T004 beside T007; T005 beside T006.

## Implementation strategy

MVP is US1. Proposed split: MG-2417a = US1 + US3 (about 2 h), MG-2417b = US2 (about 1 h). Research ruling: none needed for this plan; any change to calibration data, bands or ranges that the CHART would read needs one (FR-005).

## Phase 6: Convergence

- [ ] T010 [US2] Give the bundle export a way to set screenRecordReferenceSet (include/midigenesis/export/package.h:215; copied at src/export/package.cpp:1773) from a product entry point, and test that the bundle's originality_screen.json then carries reference_set; today nothing outside the struct default sets it per FR-002, US2/AC1 (missing) (built 2026-12-31: `studio export --format package --originality-screen` takes `--references` and `--record-reference-set`; test cli.screen_bundle)
- [ ] T011 [US2] Add a CLI test that `studio screen --record-reference-set` (src/cli/studio/studio_screen.cpp:145) returns reference_set and that the output without it is unchanged; backlog.r8_144.ac02 calls the engine directly per FR-002, SC-002 (partial)
