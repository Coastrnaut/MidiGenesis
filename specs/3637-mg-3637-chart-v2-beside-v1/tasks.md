# Tasks: MG-3637 · CHART v2 computed beside v1

**Input**: spec.md, plan.md, data-model.md, contracts/, research.md, quickstart.md in this folder.
**Tests**: required (v1 golden unchanged, v2 cap, frozen bands, sparse lane, definition hash, CLI and MCP input).

## Phase 1: Setup

- [x] T001 Check `.claude/worktrees/build-tokens/QUIET` is absent and configure the agent-ninja Release preset for this worktree (build tree `build/windows-msvc-ninja`)

## Phase 2: Foundational

- [x] T002 Declare `chartV2Definition()` (the verbatim text of contracts/chart-v2-definition.txt) and `chartV2DefinitionSha256()` in include/midigenesis/analysis/chart_analysis.h and define them in src/analysis/chart_analysis.cpp using `sha256Hex` from core/project.h
- [x] T003 Parse `options["original"]` in `analyzeChart` (src/analysis/chart_analysis.cpp): absent leaves the report byte-identical; non-string or empty fails `chart.analysis.original`; otherwise read O through `scratch` (same caps) and apply the MG-3636 lane class

## Phase 3: User Story 1 - v1 and v2 side by side (P1) MVP

**Independent test**: report without O equals the stored v1 golden; with O the v1 fields are unchanged and `chart_v2` names version and hash.

- [x] T004 [US1] Add case `v2` to tests/mgl/chart_analysis_check.cpp and register `mgl.chart_analysis_v2` in tests/mgl/CMakeLists.txt; assert the report without O equals a pinned SHA-256 of the current report for a fixture (v1 golden) and that all v1 fields with O equal those without O
- [x] T005 [US1] Emit the `chart_v2` block (version `mg.chart.v2/1`, `definition_sha256`, `status` `candidate`) and the v2 composite plus `versus_v1` rows in src/analysis/chart_analysis.cpp; add optional `chart_v2` to `analysisOutputSchema()`
- [x] T006 [US1] Test the definition hash equals `8b6251709f7712c2b5b0f1b419d854a4df7d82fe63391768b85e2323adb88fa7` and the refusals for empty, non-string and unreadable O in tests/mgl/chart_analysis_check.cpp

## Phase 4: User Story 2 - capped role (P1)

**Independent test**: a planted candidate pair twice O's distance scores O's own v2 role; a missing lane credits 0; an extra lane is listed.

- [x] T007 [US2] Implement role_v2 (O pair set, min(C distance, O distance), /24, clip; missing and extra lanes) in src/analysis/chart_analysis.cpp
- [x] T008 [US2] Test the cap, the missing lane (credit 0, weight kept) and the extra lane on planted inline charts in tests/mgl/chart_analysis_check.cpp

## Phase 5: User Story 3 - velocity against frozen O bands (P1)

**Independent test**: O band 60..100 with candidate 10..127 credits 40/127; an O-sparse lane is reported and not scored.

- [x] T009 [US3] Implement velocity_v2 (per-lane O band, eligibility >= 4 notes and nonzero span, overlap credit /127, equal weights over eligible lanes, separate report, pinned_127, below_band, above_band) in src/analysis/chart_analysis.cpp
- [x] T010 [US3] Test the band cap, the sparse O lane, the sparse candidate lane (credit 0) and a zero-span lane in tests/mgl/chart_analysis_check.cpp

## Phase 6: User Story 4 - harmonic overlap diagnostic (P2)

**Independent test**: a half-time minor-second pair gives 0.5; an octave shift leaves the diagnostic unchanged; the v2 composite ignores it.

- [x] T011 [US4] Implement the per-pair clash-free share (interval classes {1, 11}, sweep over joint sounding time; no joint time is unknown) for O and the candidate in src/analysis/chart_analysis.cpp
- [x] T012 [US4] Test the 0.5 share and octave invariance in tests/mgl/chart_analysis_check.cpp

## Phase 7: Contract surfaces and polish

- [x] T013 [P] Add `--original FILE` (holdout refusal, 262,144-byte read) to `cmdAnalyzeChart` and its catalog params in src/cli/studio/studio_chart.cpp; test that the CLI result with `--original` equals the core object in the `cli` case of tests/mgl/chart_analysis_check.cpp
- [x] T014 [P] Add the `original` input property (string, 1..262144) to MCP `chart.analyze` in src/mcp/tools/mgl_tools.cpp; test MCP equality with the core object with O in tests/mgl/chart_analysis_check.cpp
- [x] T015 Regenerate the CLI and MCP inventories and goldens the changed schemas affect (tests/resources/generated/..., tests/fixtures/mcp/interop/tools.catalog.txt, tests/cli/studio/toolsafety/census.golden.json and others the suites report)
- [x] T016 Build Release through the build token and run the feature tests plus the touched CLI, MCP and mgl suites; record results

## Dependencies

T001 → T002 → T003 → US1 (T004-T006) → US2, US3, US4 (independent, same file, so sequential) → T013, T014 [P] → T015 → T016.

## Parallel example

T013 (CLI file) and T014 (MCP file) touch different files and can run together after the core block exists.

## Implementation strategy

MVP is US1 with the role and velocity terms stubbed as unknown; US2 and US3 make the composite meaningful; US4 adds the
diagnostic. All land on one branch and one gate.

## Implement and converge (17-18 Dec, slot-7, feat/mg-3637-finish from proto d94d66ce6)

T002-T014 were on proto from 35e7c9751 and 4cf5b6f99; this branch verifies them and adds the missing CLI check of T013
(`--original` equals the core object with `options.original`, its `chart_v2.version` is `mg.chart.v2/1`, a missing O file
is refused). The definition hash 8b6251709f7712c2b5b0f1b419d854a4df7d82fe63391768b85e2323adb88fa7 equals the contract
text with LF line ends. Without O the v1 report is byte-identical (pinned v1 goldens for funk-002 and industrial-035);
with O every v1 field is unchanged and the one added block names its version, definition hash and status candidate.
T015: the census golden for chart.analyze `original` landed in 4cf5b6f99; the catalogue, census and inventory tests pass
with no regeneration needed. T016: Release build clean; mgl.chart_analysis, mgl.chart_analysis_v2,
mgl.chart_analysis_planted_corpus, cli.studio.chart_analyze and the mgl, mcp and cli.studio suites (62 tests) plus the
catalogue, census and inventory tests (98, of which only proto's governance.ia_catalogue and docs.ia_catalogue_view fail,
from factory_ask_view.cpp) pass. No new tasks. The 200-title run stays out of scope (FR-011).
