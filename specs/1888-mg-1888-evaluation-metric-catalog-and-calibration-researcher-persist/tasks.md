# Tasks: MG-1888 richer synthetic calibration set

**Input**: [spec.md](spec.md), [plan.md](plan.md), [contracts/calibration-v2.md](contracts/calibration-v2.md)
**Tests**: requested by the acceptance.

## Phase 1: Setup

- [X] T001 Register `calibration_degenerate_check` (mg_core_tests, links mg_core) as `evaluation.calibration_degenerate_bands` in tests/evaluation/CMakeLists.txt

## Phase 2: Foundational

- [X] T002 Declare richCalibrationSet, degenerateBand, StyleFit and styleFit in include/midigenesis/analysis/calibration.h

## Phase 3: User Story 1 - fewer degenerate bands (P1)

- [X] T003 [US1] richCalibrationSet: original pieces plus five fixed-rule variants each (thin, dynamics, length, timing, contour-and-ending), split = source split, ids `<style>_<v>_<edit>`, provenance naming MG-1888, in src/analysis/calibration.cpp
- [X] T004 [US1] MCP evaluation tools fit the profile on richCalibrationSet in src/mcp/tools/evaluation_tools.cpp
- [X] T005 [US1] Test: per style, degenerate count on the richer set strictly below the original set's; original set report unchanged across two calls, in tests/core_standalone/calibration_degenerate_check.cpp

## Phase 4: User Story 2 - still-degenerate bands stay flagged (P1)

- [X] T006 [US2] degenerateBand and styleFit in src/analysis/calibration.cpp; evaluation_tools.cpp uses them instead of its local rule
- [X] T007 [US2] Test: for every style, piece and metric, styleFit flags exactly the degenerate bands and uses the advisory fit for them, in tests/core_standalone/calibration_degenerate_check.cpp
- [X] T008 [US2] MG-627 check reads the named pop_rock expectations from the profile (flag iff degenerate), and its scripted journey measures the first listed LEAD metric whose richer band is spread and missed (melody.interval_entropy now; stepwise_ratio is within the wider band) with a 48-evaluation search, in tests/core_standalone/mcp_usability_check.cpp

## Phase 5: Polish

- [X] T009 Build mg_core_tests; run `evaluation.calibration_degenerate_bands`, `core.mcp_usability_standalone` and the calibration/mcp evaluation unit tests through the test token

## Phase 6: Convergence (research clearance conditions, 2026-12-19)

- [X] T010 `metrics.styles` and `evaluate.metrics` (with a style) name the calibration set in a `calibration_set` object (version mg.calibration.synthetic.v2, 36 synthetic pieces + 180 fixed-rule variants, human_referenced false, "not the MG-661 style-bands.md bands"); output schemas, tools.catalog.txt hashes and the toolsafety census descriptions regenerated with the project writers; mcp_usability_check asserts the field names the set; syntheticCalibrationSet() stays byte-identical and selectable (its unit tests and fixture hashes unchanged), in src/mcp/tools/evaluation_tools.cpp and tests/core_standalone/mcp_usability_check.cpp

## Dependencies

T001, T002 → T003, T006 → T004 → T005, T007, T008 → T009 → T010.
