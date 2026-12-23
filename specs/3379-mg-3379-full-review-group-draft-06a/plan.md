# Implementation Plan: MG-3379 Metric value unknown with reason and eligible count, never zero

**Branch**: `feat/spec-ahead-9` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

A new Qt-free `metricDetail(const Composition&)` in the analysis module builds one detail row per registered metric:
- from the unchanged `registryReport(c)` values: value, unknown, explanation;
- a stable reason code taken from a fixed table of today's unknown explanations;
- an eligible count from a per-metric count table for the baseline and interval families;
- the registry's formula and source, the MG-617 melody source, the notes-only key evidence (`estimateKeyWith`), and the
  defaulted inputs (`keyDeclared`, `tempoDeclared`).

`studio metrics --detail` prints these rows. The originality screen writes `max_overlap: null` and an `overlap` block when it
has no reference. No metric computation changes.

## Technical Context

**Language/Version**: C++20 (MSVC primary; GCC/Clang dev)
**Primary Dependencies**: mg_core (analysis)
**Storage**: none
**Testing**: CTest: a core_standalone check program, plus a CLI cmake script for `--detail`
**Target Platform**: Windows x64 (record), Linux and macOS (dev)
**Project Type**: library function plus a CLI flag
**Performance Goals**: within 2x the time of `studio metrics` (one extra pass for the counts)
**Constraints**: no metric value or meaning changes (CHART rule); no registry row (decision 325); default output bytes unchanged
**Scale/Scope**: 39 baseline plus 6 interval metrics get counts; the other families get `not_counted`

## Code read for this plan

- `src/cli/studio/studio_album_export.cpp:717-765` `cmdMetrics`: values come from `analysis::registryReport(score)`, or from
  the seed means. The output keys are schema, interpretation, source, registry_size, known, values (null when unknown),
  unknown, statistic, and optionally smf_roundtrip.
- `include/midigenesis/analysis/registry_report.h:24-40`: RegistryReport {registrySize, entries, values} with MetricValue {id,
  raw, units, value, confidence, unknown, explanation} (metric_registry.h:124-131).
- `src/analysis/analysis.cpp`:
  - 159: `unknownMetric(mi, why)` gives the explanation "unknown: " + why;
  - 255-275: the `unk` and `unkLegacy` paths. MG-3527 keeps the legacy value with unknown true;
  - 284-400: the harmony and melody unknown conditions ("no pitched notes", "no chord map", "no on-beat notes", "no melody
    track (...)", "melody shorter than five notes", "fewer than two phrases", ...);
  - 360: the melody-source reason. `MelodySource` (analysis.h:66-70) has the kinds Lead, Theme, Fallback and None, and the
    track names.
- `src/analysis/metric_registry.cpp:74-160`: the baseline specs with their formulas, and the four MG-3527 version-2 metrics
  (harmony.dissonance_rate, melody.leap_recovery, rhythm.accent_alignment and arrangement.role_separation, lines 74-76).
- `src/analysis/metric_interval.cpp:139-160`: the interval family (mean_abs, leap_ratio, contour_reversal_rate,
  longest_repeat, gap_fill, transition_entropy).
- `include/midigenesis/analysis/key_estimate.h:40-58`: `estimateKeyWith(c, o)` gives defined, key, score, margin and reason
  (`empty`, `flat_distribution`). KeyMode::NotesOnly is the adherence evidence (adherence_instrument.cpp:404-415).
- `include/midigenesis/core/score.h:131-132`: `keyDeclared` and `tempoDeclared`.
- `src/analysis/originality_screen.cpp`: 386 (`maxOverlap = 0.0`), 467 (`r["max_overlap"] = maxOverlap`) and 616
  (`outcome = sources.empty() ? "not_screened" : ...`).
- Readers of `max_overlap`:
  - src/analysis/album/album_duplicates.cpp:116 (`asDouble()`);
  - src/evolution/diversity_search.cpp:278 (copies it);
  - src/cli/studio/studio_screen.cpp:190 (output schema `"type": "number"`);
  - src/mcp/tools/inspection_tools.cpp:641 (MCP schema: outcome enum hit or clear, max_overlap number);
  - tests/core_standalone/r6_screen_check.cpp:94-124 and r6_mcp_screen_check.cpp:86-105 (all with references, so unchanged).

## Design

1. `include/midigenesis/analysis/metric_detail.h` and `src/analysis/metric_detail.cpp`:
   - `struct MetricDetail { std::string id; std::optional<double> value; std::string status; std::optional<std::string>
     reason; std::string explanation; std::optional<std::int64_t> eligible; std::optional<double> legacyValue; std::string
     definition, source; std::optional<Json> melodySource; }`;
   - `struct KeyEvidence { bool defined; std::optional<KeySignature> key; std::optional<double> score, margin; std::string
     reason; }`;
   - `struct SongDetail { std::vector<MetricDetail> metrics; KeyEvidence key; std::vector<std::string> defaulted; }`, and
     `SongDetail metricDetail(const Composition&)` with `Json toJson(const SongDetail&)`;
   - reason table: an exact map from each unknown explanation prefix in analysis.cpp and metric_interval.cpp to a code. An
     explanation with no entry gives the code `unlisted` and fails the check program, so the table cannot fall behind;
   - count table: for each of the 45 ids, a count kind: pitched_notes, on_beat_notes, simultaneous_pairs, chord_events,
     chordal_transitions, melody_notes, melody_intervals, leaps, phrase_comparisons, onsets, bars, sections, tracks or
     velocity_notes. The count is computed from the same inputs the metric reads (the melody line through the MG-617 source
     rule). Any other id gives null with reason `not_counted`;
   - rule: eligible 0 forces status `unknown`; the value is shown only when the metric is known. legacyValue is set only for
     the four MG-3527 metrics when they are unknown.
2. `cmdMetrics`: a boolean `detail` parameter. With `seeds` it is refused with `studio.usage.detail`. Otherwise `j["detail"] =
   toJson(metricDetail(score))`. Without `--detail`, the bytes are unchanged. The parameter schema and catalog are regenerated.
3. Originality screen: when `sources.empty()`, `max_overlap` is null and `overlap = {status: unknown, reason: no_reference,
   eligible_sources: 0}`. Otherwise `overlap = {status: measured, reason: null, eligible_sources: N}`. The readers are updated:
   - album_duplicates.cpp:116 reads null as "no overlap measured" (it skips the side), never 0;
   - studio_screen.cpp:190 schema becomes `["number", "null"]`, with `overlap` added;
   - MCP inspection_tools.cpp:641 adds `overlap`. Its outcome enum excludes not_screened, so `max_overlap` stays a number there;
   - diversity_search.cpp:278 copies the value as is.

## Outputs that change (named, as the brief asks)

- Screen JSON and `originality_screen.json` in packages built with `--originality-screen`: `max_overlap` is null and an
  `overlap` block is added when there is no reference. With references, the only change is the added block.
- The `studio screen` output schema in the command catalog, and the MCP screen schema (one added property).
- No MIDI bytes, no metric values and no default `studio metrics` bytes change.

## Constitution Check

- Qt-free core: analysis module. PASS.
- Stored projects replay unchanged: no generator or metric computation changes. PASS.
- CHART rule: no metric changes meaning. The no-lead phrase change is left to a ruling. PASS.
- Decision 325: no registry row is added. The counts are report fields. PASS.
- Offline, no provider. PASS.

Post-design re-check: PASS.

## Project Structure

```text
include/midigenesis/analysis/metric_detail.h            (new)
src/analysis/metric_detail.cpp                          (new)
src/analysis/originality_screen.cpp                     (overlap block, null max_overlap)
src/analysis/album/album_duplicates.cpp                 (null-safe read)
src/cli/studio/studio_album_export.cpp                  (--detail)
src/cli/studio/studio_screen.cpp                        (schema)
src/mcp/tools/inspection_tools.cpp                      (schema)
tests/core_standalone/metric_detail_check.cpp           (new)
tests/core/CMakeLists.txt                               (registration)
tests/cli/studio/metrics/metric_detail_cli.cmake        (new)
tests/cli/CMakeLists.txt                                (registration)
tests/resources/generated/reference/cli/command-catalog.md, interface-index.json (regenerated)
```

## Complexity Tracking

Over 3 h, so it is split: MG-3379 (this plan), MG-3379b (other families' counts and `--seeds` detail), MG-3379c (album order
and diversity), MG-3379d (GUI panels).
