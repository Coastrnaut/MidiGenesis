# Implementation Plan: MG-623 Song-level metrics

**Branch**: `feat/mg-623-song-metrics` | **Date**: 2026-12-03 | **Spec**: [spec.md](spec.md)

## Summary

Add a `song` metric family (eight metrics) to the Qt-free metric registry: hook recurrence and distinctiveness
(descriptors), melody-chord fit as `fit.py` measures it plus a per-section minimum (guards), section contrast with
declared sections or 8-bar blocks and bar-based confidence (descriptor), and an energy curve fit against the plan's
ENERGY values (guard). Add the registry kind `guard`, a per-track fit report, additive `analyze` CLI blocks, and the
MCP kind filter value. Prove the acceptance with a Qt-free core check of known-answer fixtures, an oracle that runs
the research lab's `fit.py` against the product on the eight lab songs, and the probe/160-bar contrast checks.

## Technical Context

**Language/Version**: C++20 (MSVC, /W4 /WX), CMake presets; Python 3 for the oracle.
**Primary Dependencies**: mg_core analysis (metric registry, MG-617 melody source, MG-260 harmonic settings), CLI, mg_mcp inspection tools, orchestration agent findings (caveat text only).
**Storage**: none (derived values); generated docs `docs/metrics/metric-catalog.md` and `docs/metrics/metric-registry.json`.
**Testing**: new Qt-free CTest `core.song_metrics` (mg_core_tests runner, every preset); new `oracle.song_fit` (Python, runs the Release/core CLI and `docs/lab/songs/fit.py` read-only); existing `core.metric_baseline`, `core.metric_catalog_target`, `test_metric_*`, `test_mcp_inspection`, `oracle.metric_families`, `mcp.stdio_*` interop.
**Target Platform**: Windows x64.
**Project Type**: native library + CLI + MCP tool service.
**Performance Goals**: song family O(notes x chords) for fit (as `fit.py`), O(notes) elsewhere; < 1 s on the 160-bar probe in Release.
**Constraints**: mg_core no Qt/network; deterministic; baseline 39 values frozen; existing family values unchanged.
**Scale/Scope**: 1 new source `src/analysis/metric_song.cpp`, header additions in `metric_registry.h`/`metric_families.h`, registry wiring, CLI blocks, MCP enum, caveat text, 1 core check, 1 oracle, docs regeneration, research note.

## Constitution Check

| Principle | Status |
|---|---|
| I Native Windows toolchain | Pass: C++20/MSVC/CMake; tests in CTest. |
| II Local-first, offline, deterministic | Pass: pure functions in mg_core; no network; oracle runs local binaries only. |
| III Modular engines, safe integrations | Pass: new family appended; no engine change. |
| IV Verified MIDI correctness | Not affected (read-only analysis). |
| V Test-first, evidence-backed | Pass: red-phase log of `core.song_metrics` and `oracle.song_fit` before implementation; logs under `.autonomy/evidence/MG-623/`. |
| VI Honest quality, no unsupported claims | Pass: every metric labelled descriptor or guard with "not a quality score"; ranges documented as uncalibrated defaults; no listening claims. |
| VII Provenance, privacy, license | Pass: sources S1114, S1115, S1116, S1120, S1121 already registered; `fit.py` cited as the lab reference, not copied into product code (re-implemented from its documented rules). |
| Studio 2.0 durability/human control | Pass: metrics are read-only over a composition; no workspace mutation, no new persistence. |

Post-design re-check: unchanged.

## Design

### Core (`include/midigenesis/analysis/metric_registry.h`, `src/analysis/metric_song.cpp`)

- `MetricKind::Guard` added; `kindName` returns `guard`. Guard = "a check that flags a likely problem against the plan or a harmonic convention; a low value warns; not a quality score".
- `struct TrackChordFit { std::string track, role; std::size_t notes; double chordToneTime; std::optional<double> strongBeatChordTones; double inScaleTime; int low, high; }`.
- `std::vector<TrackChordFit> melodyChordFitByTrack(const Composition&, const HarmonicSettings&)`: every non-empty track that is not Drums/Percussion and not on the percussion channel, in score order (fit.py's track filter).
- `struct SongSegment { std::string label; int startBar; int bars; bool declared; }`; `std::vector<SongSegment> songContrastSegments(const Composition&)`.
- `std::vector<MetricValue> computeSongDescriptors(const Composition&)` (eight values, registry order); internal `detail::songSpecs()` / `detail::computeSongMetrics()` registered in `buildRegistry`, `computeExtendedMetrics` and `computeFamilyMetrics("song")`; `familySource("song")` names the register IDs.
- Formulas: see [data-model.md](data-model.md) (the formula text is also the registry `formula` field).

### CLI (`src/cli/main.cpp`, `analyze`)

Additive keys `songMetrics` (`{id: {value, raw, unknown, confidence, explanation, kind}}`) and `melodyChordFit`
(array of per-track objects with `fit.py` field names: `track`, `role`, `notes`, `chord_tone_time`,
`strong_beat_chord_tones` (null when none), `in_scale_time`, `range`). Contract: [contracts/analyze-song-blocks.md](contracts/analyze-song-blocks.md).

### MCP / orchestration (minimal shared-file edits)

- `src/mcp/inspection_tools.cpp`: kind filter enum `{"conformance", "descriptor", "guard"}`; regenerate interop expected `tools/list` lines from actual server output.
- `src/orchestration/agent_findings.cpp`: caveat for guard kind.

### Thread/transaction boundaries

Pure functions over a const `Composition`; no shared state, no workspace transactions, callable from any thread.

### Fixtures, oracles, migration

- Core check `tests/core_standalone/song_metrics_check.cpp`: hand-built compositions with known answers for each metric (see quickstart), unknown cases, a 160-bar no-section fixture, a declared-section fixture, tensions on/off, meter 3/4 strong beats, transposed chorus.
- Oracle `tests/oracles/song_fit_oracle.py`: compiles the eight `docs/lab/songs/*.mgl` (read-only) with `mgl compile --seed 1 --project`, runs `fit.py` and `analyze`, asserts per-track |delta| <= 0.02 and equal range; for single-melody-track songs asserts the song-level fit metrics too; logs multi-track deltas; also analyses a generated 160-bar probe `.mid` and asserts `song.section_contrast` confidence > 0.
- Migration: none for project data. Registry count rises 110 -> 118; tests that hard-code totals are updated; baseline snapshot unchanged; generated docs regenerated with `metric_tool write-docs docs/metrics`; MCP interop expected files regenerated if the tool schema text changes (version placeholder `@VERSION@`).

### Proof of acceptance

| Acceptance | Proof |
|---|---|
| Fixtures with known answers | `core.song_metrics` (every preset) |
| Matches `fit.py` within 0.02 on the lab songs | `oracle.song_fit` log in evidence |
| Contrast confidence > 0 on 160 bars | `core.song_metrics` 160-bar fixture + `oracle.song_fit` probe check |
| Catalogue with sources, descriptor/guard | `core.song_metrics` registry assertions; regenerated `docs/metrics/*`; `core.metric_catalog_target` |

## Project Structure

```text
include/midigenesis/analysis/metric_registry.h   (API additions, MetricKind::Guard)
src/analysis/metric_families.h                   (song family hooks)
src/analysis/metric_song.cpp                     (new)
src/analysis/metric_registry.cpp                 (wiring, familySource, kindName)
src/cli/main.cpp                                 (analyze blocks)
src/mcp/inspection_tools.cpp                     (kind enum)
src/orchestration/agent_findings.cpp             (guard caveat)
tests/core_standalone/song_metrics_check.cpp     (new)
tests/oracles/song_fit_oracle.py                 (new)
tests/CMakeLists.txt                             (registration)
docs/metrics/metric-catalog.md, metric-registry.json (regenerated)
docs/round5/research/song-level-metrics.md       (new design note)
```

## Complexity Tracking

A third metric kind touches three consumers (registry, MCP filter, caveat text); justified because the acceptance
requires the label "guard" and overloading "conformance" would misdescribe plan-adherence checks.
