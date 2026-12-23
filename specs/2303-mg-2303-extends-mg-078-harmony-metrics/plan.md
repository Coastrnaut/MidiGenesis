# Implementation Plan: Played-harmony report beside the harmony metrics (MG-2303)

**Branch**: `feat/spec-ahead-5` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

(1) A Qt-free `harmonyReport(const Composition&)` in src/analysis/harmony_report.cpp (new; header
include/midigenesis/analysis/harmony_report.h) built on `harmonyOverlay(song, 1, bars)` (src/analysis/harmony_overlay.cpp,
include/midigenesis/analysis/harmony_overlay.h): per bar the authored (declared) chord on beat 1 and the analysed
(played) chord, change lists, played transitions and declared-vs-played agreement. (2) A studio command
`studio harmony` (src/cli/studio/studio_harmony.cpp, new; registered in src/cli/studio/studio_commands.cpp beside
`addAdherenceCommand`, declared in src/cli/studio/studio_core.h) printing `midigenesis.harmony_report/1`.
(3) `chord_fit.groups` in src/analysis/adherence/adherence_instrument.cpp (the "Chord fit per track" block near line
519), computed from the same `melodyChordFitByTrack` rows.

## Technical Context

**Language/Version**: C++20 | **Primary Dependencies**: mg_core analysis + theory; mg_studio_cli | **Storage**: none
(read-only) | **Testing**: CTest `backlog.r8_030.ac01..ac04` (tests/core_standalone/mg2303_harmony_report_check.cpp,
registered in tests/brief_adherence.cmake or tests/adherence.cmake), plus `cli.r6_studio_adherence` goldens |
**Target Platform**: Windows of record, Linux, macOS | **Project Type**: desktop + CLI | **Performance Goals**: a
200-bar song in under 1 s | **Constraints**: offline, deterministic, metric values and adherence per-track rows
unchanged | **Scale/Scope**: about 3 h (split proposed)

## Constitution Check

II offline/deterministic PASS; VI honest quality: the report is descriptive (no pass line, no quality wording) PASS;
evaluation rules: no metric value, no registry row, no CHART input changes; the registry part of AC-1 is marked
"needs research or owner ruling" PASS.

## Design notes

- Chord equality: root pitch class + triad quality from the theory chord-symbol parser; sevenths/tensions dropped.
- Declared chord of a bar: the chord event sounding at the bar's first tick (chord track); none -> null.
- Played chord: `OverlayBar::analysed` when `state == Analysed`; else the state name.
- Changes: a bar is a change when its chord differs from the nearest earlier bar with a chord of the same kind;
  bars without a chord are skipped, never counted.
- Groups: melody = Lead; voicing = Chords, Pad, Piano, Strings, Guitar; share = sum(chordToneTime x coveredTime) /
  sum(coveredTime) over the group's rows (covered time from `spanChordFitByTrack`'s coveredTicks, the denominator).
- Inputs of `studio harmony`: `--score FILE | --input FILE.mid | --project DIR` (as `studio adherence`).

## Project Structure

```text
include/midigenesis/analysis/harmony_report.h (new), src/analysis/harmony_report.cpp (new)
src/analysis/adherence/adherence_instrument.cpp      # chord_fit.groups
src/cli/studio/studio_harmony.cpp (new), src/cli/studio/studio_commands.cpp, src/cli/studio/studio_core.h
tests/core_standalone/mg2303_harmony_report_check.cpp (new), tests/adherence.cmake
tests/resources/generated/reference/interfaces/interface-index.json (regenerated: new command + schema literal)
docs/cli/README.md (studio harmony)
```

## Splits (proposed)

MG-2303a AC-2 (chord-fit groups, 1 h) and MG-2303b AC-1/3/4 (report and command, 2 h). The registry-metric reading of
AC-1 (harmonic rhythm from played changes) is not planned: **needs research or owner ruling**.

## Complexity Tracking

None.
