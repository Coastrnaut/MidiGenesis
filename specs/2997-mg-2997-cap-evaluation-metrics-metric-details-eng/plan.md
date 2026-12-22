# Implementation Plan: MG-2997 Metric details

**Branch**: `feat/spec-ahead-10` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/2997-mg-2997-cap-evaluation-metrics-metric-details-eng/spec.md`

## Summary

Four detail functions, each next to its metric in the family file so they reuse the family's own private helpers, behind
one public call `metricDetails(song, id, track)`. A parity guard compares the details' raw, value and unknown flag with the
registry's computed MetricValue and refuses on any difference, so the details can never drift from the metric. A studio command
`metrics details <id> [--track NAME]` prints them.

## Technical Context

**Language/Version**: C++20 | **Primary Dependencies**: mg_core `analysis` (metric_harmonic.cpp, metric_form.cpp, metric_coordination.cpp, metric_groove.cpp, metric_families.h, metric_registry.h), mg_studio_cli | **Storage**: none

**Testing**: CTest; one mg_core check program `metric_details_check` with modes `harmony`, `form`, `alignment`, `grid`, `planted`; plus the studio catalog and interface index checks

**Target Platform**: Windows x64 of record; Linux and macOS | **Project Type**: Qt-free core library + studio CLI

**Performance Goals**: under 1 s per metric on a 200-bar, 16-track song (each detail runs its family once)

**Constraints**: metric code paths that compute values are not changed (detail functions call the same helpers; values unchanged, checked by the existing metric goldens and the parity guard); no registry rows; analyze unchanged; Qt-free; offline

**Scale/Scope**: about 4 h in total: split below

## Constitution Check

II PASS (deterministic, parity guard); V PASS (planted mode); VI PASS (details describe inputs, no new judgement); offline PASS. Post-design PASS.

## Files (opened and checked)

| File | Change |
|------|--------|
| `include/midigenesis/analysis/metric_details.h` (new) | `inline constexpr const char* kMetricDetailsSchema = "mg.metric.details/1";` `const std::vector<std::string>& detailedMetricIds();` `Result<Json> metricDetails(const Composition& c, std::string_view id, const std::optional<std::string>& track);` refusals `analysis.details.unknown_metric` (lists the four ids), `analysis.details.track` (unknown name, lists names; or a track given for another metric), `analysis.details.parity` |
| `src/analysis/metric_families.h` | declare `detail::harmonicDetails`, `formDetails`, `alignmentDetails`, `gridDetails` (each returns `{Json section; MetricValue value;}`) |
| `src/analysis/metric_harmonic.cpp` | `harmonicDetails`: per pitched track the overlap time with chord events (`c.chords`, line 48) and chord-tone overlap, as `harmony.chord_tone_duration` sums them; chord source `{"kind": "song chord events", "count", "first", "last", "span_bars"}` or `{"kind": "none"}` |
| `src/analysis/metric_form.cpp` | `formDetails`: from `build(c)` (line 54) the maximal runs counted at lines 160-177 (statement start, repeat start, length, lag), per run the tracks with an onset in each statement; `cap_reached` when the song's bars exceed `kFormMaxBars` (256, `metric_registry.h:282`) with `compared: [1, 256]` |
| `src/analysis/metric_coordination.cpp` | `alignmentDetails`: the per-pair values that `onsetAlignment` (line 85) averages, signed, with `span: [1, n]` from `songBars` (line 58); with a track, pairs where A is that track and their mean |
| `src/analysis/metric_groove.cpp` | `gridDetails`: the grid of `groove.complementary_coverage` (`U = all slots of bars 0..last onset bar`): sampled bars and slots, full bars to the last note end, coverage share |
| `src/analysis/metric_details.cpp` (new) | dispatch, role names, parity guard (raw, value and unknown equal) against `computeAllMetrics`/`computeExtendedMetrics` (registry order lookup by id) |
| `src/cli/studio/studio_metric_details.cpp` (new), `src/cli/studio/studio_core.h` (declare `addMetricDetailsCommand`, beside line 243), `src/cli/studio/studio_commands.cpp` (call it after line 233) | command `metrics details` with positional id, value option `track`, catalog params/output |
| `tests/core_standalone/metric_details_check.cpp` (new), registered in `tests/core/CMakeLists.txt` after the loop at line 168-174 | the tests below |
| `tests/resources/generated/reference/cli/command-catalog.md`, `cli-reference.md`, `parity-report.md`, `tests/cli/studio/parity/parity-map.json`, interface index | regenerated for the new command |

## Tests and planted faults

- `backlog.mg_2997.ac01_contributing_tracks` (harmony), `ac02_repeated_blocks_cap` (form: AABA and a 300-bar song), `ac03_signed_track_span` (alignment: bass with kick positive, pad avoiding drums negative, `--track Bass`), `ac04_sampled_coverage` (grid: last onset in bar 30 of 32).
- `backlog.mg_2997.ac01_planted`: five mutated results (raw changed; a contributing track dropped; cap flag cleared on the 300-bar song; one pair's sign flipped; coverage share changed) must each fail the result validator, and a forced parity mismatch must give `analysis.details.parity`.

## Proposed split

- **MG-2997a**: header, dispatch, parity guard, command, harmony details (AC-1).
- **MG-2997b**: form details and cap (AC-2).
- **MG-2997c**: alignment and grid details (AC-3, AC-4).

## Complexity Tracking

None.
