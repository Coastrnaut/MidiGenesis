# Implementation Plan: MG-3045 Density shows both how many notes and how long they sound

**Branch**: `feat/spec-ahead-5` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

A new Qt-free core report `densityReport(song)` (mg.density_report/1) gives per part (score order) note count, notes per bar, sounding beats (union of its notes' spans, cut at the song end) and sounding share, and per section the same over all parts. `midigenesis analyze` shows it as `density` outside `--all`, after `playing` (src/cli/main.cpp:1046-1047). No metric, registry row, CHART input or stored value changes.

## Technical Context

**Language/Version**: C++20
**Primary Dependencies**: mg_core score model (`Composition::totalBars`, `TimeMap::barToTick`, `TimeMap::ppq`), core JSON.
The song-end rule of spec Clarification 2026-12-24 and FR-004 (moved here from the spec on 2026-12-25): the bar count is
`Composition::totalBars()` and the song's end tick is `barToTick(bar count)`.
**Storage**: none (read-only)
**Testing**: new `density_report_check` program (pattern tests/analysis/CMakeLists.txt:3-10); new CLI script `cli.analyze_density`; existing analyze goldens
**Target Platform**: Windows x64 of record; Linux and macOS development
**Project Type**: Qt-free core plus CLI
**Performance Goals**: one pass per part (sort and merge of its spans): linear-log in notes
**Constraints**: `--all` output byte-identical; existing normal-output tests read only their own keys (cli.r6_seam_metrics_in_analyze fails on `"seams"`/`seam.`, cli.open_notes on `note: `; the new key and texts contain neither)
**Scale/Scope**: one header, one source, one CLI line, two tests

## Constitution Check

- I toolchains: C++20, CMake. PASS
- II offline, deterministic: pure function of the song. PASS
- III Qt-free core: report in mg_core (sources globbed, src/CMakeLists.txt:19-22). PASS
- IV MIDI correctness: reads notes, sections and the time map only. PASS
- V proportionate verification: four planted songs, two planted wrong reports. PASS
- VI honest claims: about text says numbers only, not a density metric. PASS
- VII provenance: made-up test songs. PASS

Post-design: PASS.

## Project Structure

### Documentation

```text
specs/3045-mg-3045-cap-evaluation-metrics-density-metric-eng/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/density-report.md
└── tasks.md
```

### Source Code

```text
include/midigenesis/analysis/density_report.h   NEW  PartDensity, SectionDensity, DensityReport, densityReport, densityReportToJson
src/analysis/density_report.cpp                 NEW  union of spans per part and per section
src/cli/main.cpp                                EDIT include; `density` after `playing` (line ~1047), only when !all
tests/analysis/density_report_check.cpp         NEW  cases parts, sections, planted
tests/analysis/CMakeLists.txt                   EDIT register analysis.density_report_(parts|sections|planted)
tests/cli/analyze_density.cmake                 NEW  key present without --all, absent with --all
tests/cli/CMakeLists.txt                        EDIT register cli.analyze_density
tests/r6/end_user_paths/honesty-reasons.json    EDIT reviewed entry for the new program
```

Code read for this plan:
- `include/midigenesis/analysis/playing_report.h` and `src/analysis/playing_report.cpp:20-62,158-170`: `Span`, `soundingNotes` (cut at range, drop length 0), `sharedTime`; the playing report reports a sounding share for pitched parts only, in metre beats (`ticksPerBeat`), with no note rate and no sections, so it does not meet AC-1 for drums or sections. The new report keeps its own small span helpers (they are file-local there) and uses quarter-note beats.
- `src/core/score.cpp:35-45`: `totalBars` = end of last section, else the bar of `endTick` rounded up.
- `include/midigenesis/core/time.h:63-90`: `ppq()`, `barToTick`, `ticksPerBar`.
- `src/cli/main.cpp:1044-1047`: `expression` always; `playing` only when `!all`.
- `tests/analysis/CMakeLists.txt:3-10`: program and test registration pattern.

**Structure Decision**: one core report beside the playing report; CLI only places it.

## Complexity Tracking

None.
