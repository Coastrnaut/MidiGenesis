# Implementation Plan: Seam metrics (frozen before any boundary-aware engine)

**Branch**: `feat/mg-745-876-theory-followons` | **Date**: 2026-12-06 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/756-mg-756-seam-metrics-frozen-before-any-boundary-aware-en/spec.md`

## Summary

Add a `seam` metric family of six descriptors to the Qt-free metric registry, computed per section boundary from the
realised notes: pitch jump, density step, harmonic continuity, cadence at boundary (MG-753 realised-notes cadence
checker in the MG-736 notes_only key), closing long note and closing tonic. The definitions are written to the reader
contract `docs/lab/engineering/rounds/round6/contracts/seam-metrics.md` and frozen by a freeze record (sha256, time,
deviations) before any code. `midigenesis analyze --all` prints the ids and a per-boundary `seams` object; `studio
analyze seeds` lists the ids through the shared registry report. A cmake-script governance test guards the freeze and
the generator boundary. No engine changes.

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets); governance check in CMake script mode (`cmake -P`).
**Primary Dependencies**: mg_core only: analysis (metric registry, melody line, key_estimate), theory
(checkers_harmony). No Qt, no network.
**Storage**: none (pure functions); the contract and its freeze record are committed files.
**Testing**: CTest: `core.r6_seam_metrics` (mg_core standalone program), `cli.r6_seam_metrics_in_analyze` (cmake
script running `midigenesis` and `midigenesis_ws`), `governance.r6_seam_contract_frozen` (cmake -P with self-tests).
**Target Platform**: Windows x64 native.
**Project Type**: desktop app + CLI; this feature is core analysis plus CLI output.
**Performance Goals**: one seam report per song in well under a second for the 24 R6-004 songs (one notes_only key
estimate plus one realised cadence pass per song).
**Constraints**: Qt-free core, deterministic output, no file or network access in core, no generator change.
**Scale/Scope**: 6 metrics; songs of up to a few hundred bars; boundaries = sections - 1.

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

| Principle | Check | Status |
|---|---|---|
| I Native Windows toolchain | MSVC + CMake only; the new source is picked up by the analysis module glob; governance check is a cmake script (C++/CMake tooling rule) | pass |
| II Offline deterministic core | Pure functions in mg_core, no Qt, no I/O; byte-identical report JSON (FR-012) | pass |
| III Modular engines | Reads generator output only; no engine or generator source changes (FR-011); generators may not call seam functions (FR-010) | pass |
| IV MIDI correctness | No import/export change | n/a |
| V Test-first, evidence | Three named tests written first; evidence under .autonomy/evidence/MG-756/ | pass |
| VI Honest quality | Descriptors, not quality judgements; cards `unchecked`; cadence scope reported and the consumer rule stated | pass |
| VII Provenance, privacy | Conventions cited from the paper outline; no copied code or data; no credentials or user paths in output | pass |

Post-design re-check (after Phase 1): unchanged, all pass.

## Design

### Public API (contracts/seam-api.md)

New header `include/midigenesis/analysis/seam_metrics.h` (namespace `mg::analysis`):

- `SeamReport seamReport(const Composition& c)`: boundaries, per-boundary entries, song values.
- `Json seamReportToJson(const SeamReport& r)`: canonical JSON, schema `mg.seam_report/2`, sorted keys.
- `const std::vector<std::string>& seamMetricIds()`: the six ids in registry order.

Implementation `src/analysis/metric_seam.cpp`; the registry hooks `detail::seamSpecs()` and
`detail::computeSeamMetrics(c)` are declared in `src/analysis/metric_families.h` and appended after the `song` family
in `buildRegistry()` and `computeExtendedMetrics()`; `computeFamilyMetrics(c, "seam")` dispatches too. Deviation from
the prompt's file list: the family lives in its own `metric_seam.cpp` instead of `metric_form.cpp` (the form family
file holds the self-similarity matrix and would mix two families; reversible lead decision L1).

### Boundaries (FR-003)

Section start ticks `timeMap.barToTick(startBar)` of all sections, sorted and de-duplicated; tick 0 dropped. Boundary
k has the section before (the last section starting before B, by start then declaration order) and the section after
(the first section starting at B). Section ticks: `[barToTick(startBar), barToTick(startBar + bars))`.

### Per-boundary values (FR-004)

- Melody: `detail::melodyLineOf(c)` (shared with the interval family, MG-617 rule). "Before" = notes with onset in
  `[start(before), B)`, last by onset; "after" = onset in `[B, end(after))`, first by onset.
- Density: onsets of every note with duration > 0 in all tracks (drums included) in bar `tickToBar(B - 1).bar` and bar
  `tickToBar(B).bar`; each count divided by the bar's length in quarter notes (`barLength / ppq`).
- Harmonic continuity: pitched (non-drum, `detail::isPitched`) notes sounding (`start < end_w && end > start_w`) in
  `[B - ppq, B)` and `[B, B + ppq)`; pitch-class sets; Jaccard.
- Cadence: `theory::checkCadences(c)` once per song (realised report only; options default: phrase ends from
  sections). For boundary B: an `unknown_phrase_end` not-applicable entry at tick B gives that reason; otherwise the
  realised `spans` give tf = start of the span holding B - 1; the finding at tf gives the subtype, a location-level
  not-applicable entry at tf gives its reason; neither gives `unknown_phrase_end`. Rule-level not-applicable entries
  (`no_key`, `no_phrase_end`) apply to every boundary.
- Closing long note: last melody note before B, `duration >= 1.25 * ppq` (integer test `4 * duration >= 5 * ppq`).
- Closing tonic: that note's `pitch mod 12 == key.tonic` with the key from the realised report (`key` field, MG-736
  notes_only; unknown `no_key` when absent).

### Song values and registry (FR-002, FR-005)

`MetricSpec` per id: family `seam`, category LongForm, kind Descriptor, version 1, formula text copied from the
contract, scope "song (section boundaries)", confidence `min(1, defined / 4)`, unknownWhen "no boundary or no defined
boundary", overlap (registry ids only): `seam.pitch_jump` shared-input `interval.mean_abs, interval.leap_ratio` (melody line); `seam.closing_long_note` with `seam.pitch_jump`, `seam.closing_tonic` with `seam.closing_long_note` (same closing note); `seam.cadence_at_boundary` shared-input `harmony.cadence_strength` (cadence reading, MG-753 checker). Source text assigned in `familySource("seam")`. Cards come from `fillMetricCard` (unchecked,
MG-646). Explanation: `"<n> boundaries, <d> defined; per boundary: bar <b>: <value|unknown reason>; ..."` plus the
cadence scope.

### CLI (FR-007)

`src/cli/main.cpp` `cmdAnalyze`: under `--all` add `out["seams"] = seamReportToJson(seamReport(c))`. `studio analyze
seeds` needs no change (it reports every registry id through `registryReport`).

### Freeze (FR-009, FR-010)

- Contract `docs/lab/engineering/rounds/round6/contracts/seam-metrics.md` (written in this plan step, frozen at T001).
- Freeze record `docs/lab/engineering/rounds/round6/contracts/seam-metrics.frozen.json`:
  `{schema: "midigenesis.r6.seam_contract_frozen.v1", contract, sha256, recorded_utc, engine_features: ["MG-760",
  "MG-766"], deviations: []}`.
- `tests/r6/seams/seam_contract_frozen.cmake` (cmake -P): (1) contract sha256 equals `sha256` or the last deviation's
  `new` (deviation fields date, reason, old, new, e17_reference); (2) for each engine feature with
  `specs/<NNN>-*/started.json`, its `started_utc` is later than `recorded_utc` (ISO-8601 UTC strings compare
  lexically); (3) no file under `src/generators/` contains `seam_metrics.h`, `seamReport` or `seamMetricIds`;
  self-tests plant each failure (5 cases at the freeze; 48 after the red-team fixes, see "Red-team fixes").

### Files

| File | Change |
|---|---|
| docs/lab/engineering/rounds/round6/contracts/seam-metrics.md | new: frozen definitions, worked example, consumer rule |
| docs/lab/engineering/rounds/round6/contracts/seam-metrics.frozen.json | new: freeze record |
| include/midigenesis/analysis/seam_metrics.h | new public header |
| src/analysis/metric_seam.cpp | new: family + report |
| src/analysis/metric_families.h, src/analysis/metric_registry.cpp | register the family, source text |
| src/cli/main.cpp | `seams` object under `analyze --all` |
| tests/r6/seams/seam_metrics_check.cpp, tests/r6/seams/seam_contract_frozen.cmake, tests/r6/seams/seam_cli.cmake | tests |
| tests/core/CMakeLists.txt, tests/governance/CMakeLists.txt, tests/cli/CMakeLists.txt | test registration |
| docs/lab/reference/metrics/metric-catalog.md and count markers, tests/fixtures/r6_registry_report/*.json, tests/fixtures/pins-manifest.json | regenerated for the larger registry |

## Test approach

- `core.r6_seam_metrics`: the contract's worked example (fixture built in code) gives the stated values; a
  one-section song gives `no_boundary`; a boundary without melody before gives `no_melody_before`; the chord-map swap
  leaves the cadence entry unchanged; all 24 R6-004 songs: boundary count = distinct section starts - 1 (after tick 0)
  and every boundary has six entries; JSON is byte-identical on a second run; the registry holds the six ids with
  family `seam` and `unchecked` cards.
- `cli.r6_seam_metrics_in_analyze`: `midigenesis analyze main-03.mgl --all` (exit 0, six ids, `seams.boundaries`
  length = sections - 1); without `--all` no `seams`; `midigenesis_ws studio analyze seeds --spec main-03.mgl --n 1
  --json` lists the six ids.
- `governance.r6_seam_contract_frozen`: real files plus 48 planted self-test cases.

## Evidence

`.autonomy/evidence/MG-756/`: ctest log of the three named tests (command, exit code, log sha256, revision), the
contract sha256, and `git diff --stat main...HEAD -- src/generators` (empty).

## Assumptions

- A1 (from the spec): the quarter note is the window unit in every metre.
- A2: boundaries come from sections only (no phrase detection inside sections).
- A3: the cadence entry uses the checker's own section-derived phrase end for the section before B (the closing cadence
  of that section), not a phrase end declared at B.
- A4: song values are plain means over defined boundaries (no weighting by section length).
- A5: the family is appended after `song` so earlier registry order and values are unchanged.

## Red-team fixes (2026-12-06)

Findings: research `out/mg756-redteam/findings.md`; rulings in docs/lab/paper/v2/deviation-log.md (research/paper
36c7e6b1, abb8da63). Dispositions: `redteam-dispositions.md`. One deviation entry in `seam-metrics.frozen.json` carries
every contract change; the freeze now also pins the code of the measure and the fixture report bytes.

- B3: `seamCadenceCounts` (PAC, IAC, HC) decides the cadence value; registry `seam.cadence_at_boundary` version 2.
- B4: code map (9 files, sha256 with CR removed) and `fixture_reports_sha256` (worked example, four-boundary fixture,
  cap fixture) in the deviation; `core.r6_seam_metrics` takes the freeze record path as its second argument.
- M1: guard scan sets and planted self-tests per pattern (see the governance script header); allow lists with exact
  counts for `src/cli/main.cpp` (analyze --all), `src/cli/studio_theory.cpp` (theory check) and `src/mgl/harmony.cpp`
  (`classifyCadence` in the declared-roman lint `mgl.harm.cadence_mismatch`, not the realised checker).
- M4: `scored_notes` in the report (schema `mg.seam_report/2`); the runner assertion is MG-785's.
- M5: four-boundary value table and four report mutants in `core.r6_seam_metrics`.
- M7, M8: start-time and chain rules in the governance script.
- m1, m2, m6: `cadence_theory` v1, `cadence_checker_error`, no target band. m3, m4, m5, m7: stated limits in the
  contract.

## Known issues

- Analyze pass 1 (2026-12-06): 0 CRITICAL, 0 HIGH; MEDIUM: FR-008 scope fields and the percussion-only edge case had no
  test task, FR-013 had no evidence check (all added to T004 and T013); LOW: the >256-bar no-cap edge case has no
  dedicated test (the definition has no cap; R6-004 songs are short).

- All 24 R6-004 songs are `diagnostic_unquantised` for the cadence checker (MG-753); their cadence entries are
  diagnostics until quantised input or MG-874's voice separation; E17 applies the consumer rule.
- The density step ignores velocity and treats a drum hit like a pitched onset (by definition).

## Project Structure

### Documentation (this feature)

```text
specs/756-mg-756-seam-metrics-frozen-before-any-boundary-aware-en/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/seam-api.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/analysis/seam_metrics.h
src/analysis/metric_seam.cpp
src/analysis/metric_families.h, metric_registry.cpp
src/cli/main.cpp
tests/r6/seams/
docs/lab/engineering/rounds/round6/contracts/seam-metrics.md, seam-metrics.frozen.json
```

## Complexity Tracking

No constitution violation.
