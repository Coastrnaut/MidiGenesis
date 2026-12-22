# Implementation Plan: MG-2395 Planned energy changes, section register, mixed chord articulation (extends MG-245)

**Branch**: `feat/spec-ahead-10` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/2395-mg-2395-extends-mg-245-narrative-energy-planning/spec.md`

## Summary

Three opt-in or narrowly scoped additions: an energy-change view on `analyze` (AC-1), a section register view beside
the section texture trace (AC-2), and per-note articulation for mixed chords in the MusicXML score (AC-3). AC-4 is
not planned (needs research ruling: `song.energy_curve_fit` is a CHART input).

## Technical Context

**Language/Version**: C++20 | **Primary Dependencies**: mg_core (`analysis`, `export`), CLI | **Storage**: N/A

**Testing**: CTest; new check program `mg2395_energy_check` with cases ac01..ac03; existing section texture tests (`backlog.cap_0144.*`, `backlog.cap_0166.*`), `core.musicxml_*`, `export.musicxml_xsd` and `cli.analyze*` must stay green

**Target Platform**: Windows x64 of record; Linux and macOS | **Project Type**: Qt-free core library plus CLI

**Performance Goals**: views linear in notes; no measurable change to `analyze` without the flag

**Constraints**: `song.energy_curve_fit` code and values untouched; analyze output without `--energy-changes` byte-identical; uniform-articulation chords export byte-identically; Qt-free

**Scale/Scope**: about 3.5 h together; split proposed (see spec Notes) into three parts of about 1-1.5 h each

## Constitution Check

II PASS (deterministic); V PASS (planted faults per case); VI PASS (descriptive views, no quality claim); Qt-free core PASS. Post-design PASS.

## Files (opened and checked)

| File | Change |
|------|--------|
| `include/midigenesis/analysis/energy_changes.h` (new) | `struct EnergyBoundary { std::string from, to; double planned; std::optional<double> measured, difference; }`; `std::vector<double?> sectionEnergies(const Composition&)` (raw e per declared section in start order, nullopt when silent); `std::vector<EnergyBoundary> energyChanges(const Composition&)` |
| `src/analysis/energy_changes.cpp` (new) | the e formula as described by `song.energy_curve_fit` in `src/analysis/metric_song.cpp:312-318` and computed at lines 481-520; that metric's code is not edited |
| `src/cli/main.cpp` | option table line 155: add flag `energy-changes` to `analyze`; `cmdAnalyze` (line 927) adds `energy_changes` to `out` before `out.dump(1)` (line 1095) only when the flag is set |
| `include/midigenesis/analysis/section_texture.h`, `src/analysis/section_texture.cpp` | add `struct SectionRegister { label; std::optional<int> lowest, highest; std::optional<double> mean, change; bool raised; }`, `sectionRegister(song)` and `sectionRegisterText(rows)`; `sectionTexture`, `partTrajectories` and their text unchanged |
| `src/export/package.cpp` | `Layer` (line 491) gains `std::vector<Articulation> arts` per pitch; `emitNotes` (line 581, articulations at 614-619) writes each note's own mark when the layer's marks differ, else only `k == 0` as today |
| `tests/analysis/mg2395_energy_check.cpp` (new), `tests/analysis/CMakeLists.txt` | cases ac01..ac03, plant switch `MG2395_PLANT`, tests `backlog.r8_122.ac01..ac03` |

## Design

- Chorus test: label lower-cased starts with "chorus". Register uses pitched notes of non-drum, non-percussion tracks overlapping the section (the texture rule).
- Round-trip in ac03 reads the score back with the existing importer (`src/export/musicxml_import.cpp`) and its loss report (line 991 "articulation").
- ac01 cross-check: min-max normalising `sectionEnergies` and planned energy and taking 1 - mean gap reproduces the `song.energy_curve_fit` raw value on the fixture (proves the same measure without editing the metric).

## Planted faults

- ac01: planned change taken as 0 (MG-245 behaviour: no view) -> the planted -0.4 boundary is missing -> fails.
- ac02: register rows empty -> no "raised" marker -> fails.
- ac03: articulation written only on the first chord note (today's behaviour) -> round-trip reports an articulation loss -> fails.

## Not planned

- AC-4 / backlog.r8_122.ac04: needs research or owner ruling.

## Complexity Tracking

None.
