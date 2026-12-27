# Implementation Plan: MG-3027 Phrase boundaries shown with their reasons and real durations

**Branch**: `feat/spec-ahead-5` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

A Qt-free phrase report (`phraseBoundaryReport`) built from the existing phrase rule (`detail::melodyPhrases`, the rule `phraseLengths` and `form.phrase_length_entropy` read) and the existing section-boundary cadence labels (`boundaryCadenceLabels`, MG-1420). It lists phrases with start, end, duration and rest before, and section ends with kind, label and rest/no-rest/song-end. `midigenesis analyze` prints it as `phrases` outside `--all`, as it does for `playing` (MG-3056).

## Technical Context

**Language/Version**: C++20
**Primary Dependencies**: mg_core analysis (metric_families.h internal header, boundary_cadence.h, section_cadence)
**Storage**: none
**Testing**: core standalone program `tests/analysis/phrase_boundaries_check.cpp` (pattern of `playing_report_check`), CLI script test for `analyze`
**Target Platform**: Windows x64 of record; Linux and macOS development
**Project Type**: Qt-free core plus CLI
**Performance Goals**: one pass over the melody line plus the existing section reading; `boundaryCadenceLabels` also builds the seam report (boundary_cadence.cpp:67), extra work in every plain `analyze` run, accepted for a read-only view
**Constraints**: no metric value or meaning changes; `analyze --all` byte-identical
**Scale/Scope**: 1 header, 1 source, main.cpp hunk, 2 tests

## Constitution Check

- I toolchains: C++20, CMake. PASS
- II offline, deterministic: pure reading. PASS
- III Qt-free core: mg_core only. PASS
- IV MIDI correctness: ticks via the time map (`tickToBar`, `formatPosition`). PASS
- V proportionate verification: planted melodies and a planted 2-section song, 3 planted wrong reports. PASS
- VI honest claims: descriptions, no quality judgement; the metric is unchanged (a cadence-split metric needs a ruling). PASS
- VII provenance: made-up fixtures. PASS

Post-design: PASS.

## Project Structure

### Documentation

```text
specs/3027-mg-3027-cap-evaluation-metrics-phrase-boundary-screen-eng/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/phrase-report.md
└── tasks.md
```

### Source Code

```text
include/midigenesis/analysis/phrase_boundaries.h   NEW  PhraseRow, PhraseBoundaryRow, PhraseBoundaryReport,
                                                         phraseBoundaryReport(c), phraseBoundaryJson(r)
src/analysis/phrase_boundaries.cpp                 NEW  uses detail::melodyPhrases (src/analysis/metric_families.h:95)
                                                         and boundaryCadenceLabels (boundary_cadence.h)
(no CMake edit: src/CMakeLists.txt:19-22 globs src/analysis/*.cpp with CONFIGURE_DEPENDS; re-run `cmake --preset` once)
src/cli/main.cpp                                   EDIT cmdAnalyze beside line 1046: `if (!all) out["phrases"] = analysis::phraseBoundaryJson(analysis::phraseBoundaryReport(c.value()))`
tests/analysis/phrase_boundaries_check.cpp         NEW  cases rests, cadence, planted
tests/analysis/CMakeLists.txt                      EDIT register (pattern lines 3-10)
tests/cli/analyze_phrases.cmake                    NEW  analyze shows `phrases`; analyze --all has no `phrases` and is unchanged
tests/cli/CMakeLists.txt                           EDIT register cli.analyze_phrases
tests/r6/end_user_paths/honesty-reasons.json       EDIT reviewed entry for the new program
```

Code read for this plan:
- `src/analysis/metric_form.cpp:257-282`: `detail::melodyPhrases` (split before an onset at least `ticksPerBeat(bar of the onset)` after the latest end so far; notes of duration 0 skipped) and `phraseLengths` ((latest end - first onset) / ppq).
- `src/analysis/metric_families.h:34,95`: `melodyLineOf`, `melodyPhrases` (internal header, includable from src/analysis).
- `include/midigenesis/analysis/boundary_cadence.h:22-43` and `src/analysis/boundary_cadence.cpp:63-89`: one label per section (or 8-bar window, `section_cadence.cpp:249-262`) with `bar` = the bar after the section's last bar (1-based), `songEnd`, `subtype` (PAC, IAC, HC, DC, PC, none, unknown), `label` (closing, open, unknown), `reason`.
- `include/midigenesis/analysis/analysis.h:67-75`: `melodySource` (lead, theme, fallback, none) for the report's source name.
- `src/cli/main.cpp:1046-1047`: the `playing` part outside `--all`.
- `tests/analysis/CMakeLists.txt:3-10`: test program pattern.

Not used: the seam cadence (`metric_seam.cpp` `cadenceAt`) - a second reading with more unknowns; the MG-1420 report already compares the two.

**Structure Decision**: one new report file pair; no change to metric files.

## Complexity Tracking

None.
