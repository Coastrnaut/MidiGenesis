# Implementation Plan: MG-192 Evaluation tools

**Branch**: `worktree-agent-aff244ded4e2b1d4b` | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

Expose evaluation as read-only MCP tools over an opened project or candidate: `evaluate.gate` (`analysis::hardGate`, candidate
checked against its project's locks), `evaluate.metrics` (`analysis::computeSymbolicMetrics` + `metricRegistry` descriptors +
`interpretMetric` / `interpretCalibrated` against a lazily built `calibrateMetrics(syntheticCalibrationSet())` profile),
`evaluate.diagnose` (`analysis::localizeMetric`), `evaluate.compare` (`analysis::candidateDifferences` + `objectiveValue` /
`objectiveDominates`) and `evaluate.uncertainty` (`analysis::sensitivitySweep` + confidence summary). A shared validity check
(`validateComposition`, errors only) refuses invalid scores (`mcp.evaluate.invalid_score`) before any figure is computed, and every
measuring result carries a fixed `assessment` record with `aesthetic_judgement: false`.

## Technical Context

**Language/Version**: C++20 / MSVC x64, /W4 /WX

**Primary Dependencies**: `mg_mcp` (registry, workspace, support), `mg_core` analysis (`hardGate`, `computeSymbolicMetrics`,
`metricRegistry`, `findMetricSpec`, `interpretMetric`, `styleNames`, `calibrateMetrics`, `syntheticCalibrationSet`,
`interpretCalibrated`, `findTarget`, `localizeMetric`, `candidateDifferences`, `objectiveValue`, `objectiveDominates`,
`sensitivitySweep`), core `validateComposition`

**Storage**: none (calibration profile cached in process memory, computed once)

**Testing**: `tests/unit/test_mcp_evaluation.cpp` (QtTest): gate pass/fail with required roles and exact bars; metric values equal
`computeSymbolicMetrics` on the stored score, unknown → no value; style fit; diagnose equals `localizeMetric`; compare equals
`candidateDifferences` and dominance equals `objectiveDominates`; uncertainty equals `sensitivitySweep`; invalid score (pitch 130
injected) refused by all four measuring tools, gate lists the error; banned-word scan over descriptions and results; bad objective
refusals. MG-192 step in `tests/core_standalone/mcp_check.cpp`.

**Target Platform**: Windows x64 Debug/Release/core-only

**Constraints**: read-only; deterministic; bounded (pages, <= 256 KiB, note ids per slice <= 64, steps <= 6)

**Scale/Scope**: 1 source, 1 QtTest, docs, goldens

## Constitution Check

I PASS. II offline, deterministic PASS. III toolservice only; analysis reused unchanged PASS. IV read-only; invalid scores refused
PASS. V test-first PASS. VI honest measurement: no quality claims, unknowns never zero, confidence reported PASS. VII calibration
uses the built-in original synthetic set only PASS. Post-design: PASS.

## Project Structure

```text
include/midigenesis/mcp/music_tools.h   # + registerEvaluationTools
src/mcp/evaluation_tools.cpp            # NEW: five tools + validity check + assessment record
src/mcp/tool_registry.cpp               # builtinRegistry() registers evaluation tools
tests/unit/test_mcp_evaluation.cpp      # NEW (QtTest)
tests/core_standalone/mcp_check.cpp     # + MG-192 step
tests/fixtures/mcp/interop/{legacy_2025-11-25,modern_2026-07-28}.expected.jsonl  # tools/list refreshed (reviewed)
docs/mcp/protocol.md                    # evaluation tools
```

## Migration

None. Goldens refreshed by the MG-184 D6 procedure (only added tools change).

## Fixtures and oracles

`mgtest::kSmallPlan` and a three-part plan (drums, bass, lead over 8 bars). Oracles call the same public analysis functions on the
stored compiled score (independent of the tool's JSON assembly); validity oracle: `validateComposition` error count.

## Negative tests

Invalid score in project and candidate; unknown metric id (diagnose, ids filter), render-level metric (`localization.unsupported_family`);
objectives with `low > high`, unknown metric; compare against a candidate of another project; schema bounds (steps 7, limit 201).

## Research citations

MG-077 hard gate, MG-257 metric registry, MG-261 style targets, MG-272 localization, MG-273 calibration and sweeps, MG-274 ranking
dominance (Deb et al. 2002, register S111), MG-276 candidate differences.

## Gate

No aesthetic certainty claim; reject invalid score: `test_mcp_evaluation`, `core.mcp_standalone`, `mcp.stdio_*`; Debug/Release;
Release + core-only CTest `mcp|evaluation`.

## Complexity Tracking

No violations.
