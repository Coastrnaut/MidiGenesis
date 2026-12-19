# Implementation Plan: Section evaluation details shown in full (MG-2034)

**Branch**: `feat/g018-evaluation` | **Date**: 2026-12-19 | **Spec**: [spec.md](spec.md)

## Summary

Two new Qt-free modules in mg_core analysis, read-only:
- `section_report.h/.cpp`: `sectionContrastReport(c)` (AC-1) and `sectionFitReport(c)` (AC-2) with canonical JSON. They
  restate the rules of `song.section_contrast` and `song.melody_fit_section_min` (metric_song.cpp, untouched) using the
  public segments (`songContrastSegments`), melody source (`melodySource`) and harmonic settings; tests prove equality
  with `computeSongDescriptors`.
- `artifact_contract.h/.cpp`: the fixed artifact contract list and `compareArtifacts(kind, a, b)` (AC-3), and
  `thresholdText(value, threshold, decimals, lowerBound)` (AC-4).

## Technical Context

**Language/Version**: C++20 | **Primary Dependencies**: mg_core (analysis, midi, core) | **Storage**: N/A
**Testing**: program `section_present_check` (cases contrast, fit, contract, threshold) in `tests/adherence.cmake` as
`backlog.cap_0452.ac01_show_declared_fallback_segmentation`, `...ac02_show_excluded_section_tied_candidate`,
`...ac03_show_repeatability_contract_artifact`, `...ac04_show_threshold_beside_near_threshold`.
**Target Platform**: Windows, Linux, macOS | **Project Type**: library
**Constraints**: Qt-free; metric_song.cpp and every seam-frozen file untouched; no registry id; std::stable_sort only;
deterministic JSON.
**Scale/Scope**: about 350 lines and one test program.

## Constitution Check

Qt-free core PASS; offline and deterministic PASS; no metric or CHART change PASS (equality tests guard the restated
rules); Spec Kit folder PASS.

## Project Structure

```text
include/midigenesis/analysis/section_report.h      new
src/analysis/section_report.cpp                    new
include/midigenesis/analysis/artifact_contract.h   new
src/analysis/artifact_contract.cpp                 new
tests/core_standalone/section_present_check.cpp    new
tests/adherence.cmake                              + four tests
```

## Complexity Tracking

Restating two metric rules duplicates logic; accepted because metric_song.cpp feeds the CHART and stays untouched; the
equality tests fail if the two drift.
