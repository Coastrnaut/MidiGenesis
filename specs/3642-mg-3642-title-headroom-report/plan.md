# Implementation Plan: MG-3642 · Per-title headroom report under the current guards

**Branch**: `feat/mg-3642-headroom` | **Date**: 2026-12-17 | **Spec**: [spec.md](spec.md)

## Summary

A read-only report for one title: from O, the current chart and supplied witnesses (each with an optional accept.py
verdict) it gives, per weighted CHART v1 term, the current value, the best guard-passing witness value and the points
still needed for 90; where the missing points sit (lanes, lane pairs, bars, measured as slices of the current chart);
and the title status (`passing_witness`, `no_passing_witness` or `no_witness`, always heuristic; `proven_bound: none`).
Revision 2 (Codex round 6): twelve guards per witness with their numbers (RG7 envelope and median slack, decision-154
values, signed E1 slack with the MG-3640 `e1` block, 140/141 receipts, `terms_equal_O`, stamp and rule hashes, the
acceptance verdict), the first unresolved guard, gaps and gains of the best single passing witness, conditional ceilings
with their assumptions, the decision-171 population, and the triage-only label. The mixed bound is removed. Core logic in mg_core; the studio
command `chart headroom` and the MCP tool `chart.headroom` return the same object.

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets); mg_core stays Qt-free.
**Primary Dependencies**: mg_core chart analysis (MG-3598, MG-3637: chart reading, lane classes, lead isolation, v1
unknown rules, `chart_v2`), `computeMetrics`, `compositeScore`, `weightProfileFor`, `sectionCut`, `sha256Hex`.
**Storage**: N/A (read-only; the command writes no file).
**Testing**: CTest executable `chart_headroom_check` (tests/mgl): cases `core`, `cli`, `mcp`; output SHA-256 pinned on
planted dev fixtures built from tests/fixtures/chart (funk-002, industrial-035).
**Target Platform**: Windows x64 of record; Linux/macOS dev builds unaffected (no platform code).
**Project Type**: library + CLI (`studio chart headroom`) + MCP tool (`chart.headroom`).
**Performance Goals**: one title with eight witnesses under 30 s (SC-006); slices are computed once per lane, pair and
bar of the current chart only.
**Constraints**: input caps as chart analyze (262,144 bytes per chart, 50,000 notes, 512 sections); at most 32 witnesses;
`std::stable_sort` only; no I/O in the core.
**Scale/Scope**: one title per call. Batch scoring is MG-3641 (separate).

## Constitution Check

- II Offline, deterministic core: pure computation in mg_core; no Qt, network, provider or file access in the core;
  same inputs give the same bytes (pinned). PASS.
- III Safe optional integrations: the MCP tool is read-only (`mgl.read`), texts inline, no paths. PASS.
- V Proportionate verification: one focused test program, cases for each AC; regenerated catalogues. PASS.
- VI Honest quality: no score combines different witnesses; the status is labelled heuristic and never retires an id;
  ceilings are conditional with their assumptions; no proven bound is claimed; slices are labelled diagnostics; an
  unproven guard (missing receipt, pending verdict, old stamp) is `unknown`, never `pass`; `use` says triage only. PASS.
- VII Privacy: fixtures are the committed dev charts with planted edits; nothing from MidiGenesis-tmp or -out is read
  or committed; holdout paths refused by the command. PASS.
- Workflow: full Spec Kit, MG id, checklists ticked before implement. PASS.

Post-design re-check: unchanged, PASS.

## Project Structure

### Documentation (this feature)

```text
specs/3642-mg-3642-title-headroom-report/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md, tasks.md
├── contracts/headroom-contract.md   # inputs, output object mg.chart.headroom/1, refusals, guard reading
└── checklists/
```

### Source Code (repository root)

```text
include/midigenesis/analysis/chart_headroom.h   # headroomReport(), headroomOutputSchema(), chartScore(), chartTerms()
src/analysis/chart_headroom.cpp                 # the report (new)
src/analysis/chart_analysis.cpp                 # chartScore()/chartTerms() factored out of analyzeChart (v1 bytes unchanged)
src/cli/studio/studio_chart.cpp                 # `chart headroom` command and catalog entry
src/mcp/tools/mgl_tools.cpp                     # MCP tool chart.headroom
src/mcp/cli_parity.cpp                          # parity row
tests/mgl/chart_headroom_check.cpp, tests/mgl/CMakeLists.txt
tests/... generated catalogues, census, free-text table, parity/coverage maps, test audit  # regenerated or extended
```

**Structure Decision**: a new core file beside chart analysis; the shared helper keeps one copy of the analyze metric
pipeline so the report's term values are exactly chart analyze's.

## Design notes

- `chartScore(text, dialect, weights)` = the existing read path plus the analysis-only lane class; `chartTerms(score,
  dialect, leadLane, inheritedKey)` = key declared/estimated (or inherited for a slice), `computeMetrics`, lead isolation
  and the v1 unknown rules. `analyzeChart` calls both; the v1 golden hashes (MG-3637 test) prove the bytes are unchanged.
- Term score = metric value, or `1 - |value - target|` with a profile target (as `compositeScore`). Points use the
  current chart's known positive weight.
- Witness analysis is `analyzeChart` with `original` = O (gives v1 terms and `chart_v2`).
- Guards are read from the verdict's recorded lanes, not from its `blocking` flags (spec edge case). E1 uses the two
  `melody.interval_entropy` values from the same analysis.
- Slices of the current chart: lane = all other lanes emptied; pair = two pitched lanes kept; bar = `sectionCut` of one
  bar. Each slice runs `chartTerms` once with the whole chart's key; all terms read from that one result.
- Witness guards (fixed order RG7, HD1, pcset30, bass_line, legato, held_ratio, E1, silent_140, length_141,
  terms_equal_O, stamp, acceptance): the verdict-read guards carry their per-lane numbers (FR-018, FR-019); E1, the
  population and `terms_equal_O` are computed from the charts; the verdict's `e1` and `lane_counts` blocks are carried.
- Population: notes per lane matched by (onset tick, key) as multisets; added/removed = unmatched counts; lead moving
  intervals = non-zero steps of the lead's highest key per onset, from the lead lane the analysis measured.
- `ceil_frozen5`: frozen terms at the current score, every other known weighted term at 1, over the current known weight.
- Ranking: missing amount = (1 - slice score) x slice notes, stable order by lane index or bar number on ties.

## Complexity Tracking

None.
