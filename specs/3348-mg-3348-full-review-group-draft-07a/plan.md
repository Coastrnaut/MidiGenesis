# Implementation Plan: Originality alert names both passages, feature, reference set, threshold and stage (MG-3348)

**Branch**: `feat/g-critique-5` | **Date**: 2026-12-21 | **Spec**: [spec.md](spec.md)

## Summary

A Qt-free builder `screenAlertsJson(report, stage)` in a new mg_core file (src/analysis/screen_alerts.cpp) reads a
`midigenesis.originality_screen/1` report and returns `mg.screen.alerts/1`: the stage, the reference set, the threshold
and one alert per hit match, each alert carrying all five items and a text line. A completeness check
`checkScreenAlert(alert)` refuses an alert missing any item (used by the tests on planted alerts). `studio screen
--alerts` adds the set under `alerts`; without the flag the output is unchanged (the golden stays byte-identical).

## Technical Context

**Language/Version**: C++20 (MSVC), CMake presets. **Dependencies**: mg_core Json only. **Storage**: none (read-only).
**Testing**: new `core.screen_alerts` (mg_core_tests screen_alerts_check) and an `--alerts` block in
`cli.r6_studio_screen`. **Target**: Windows x64 (Linux/macOS dev). **Constraints**: Qt-free core, offline, no new
measurement. **Scale**: at most 64 sources, matches as in the report.

## Constitution Check

- Qt-free core: the builder is in mg_core with no Qt include. PASS.
- Offline default, no provider: read-only on a local report. PASS.
- No artist imitation: the alert restates the screen and keeps its statement that it is not a judgement of overlap risk. PASS.
- Interface changes are named: new CLI flag `--alerts` and schema literal `mg.screen.alerts/1`; the interface index and the
  command catalog/reference are regenerated and checked (0 defects). PASS.
- Spec Kit: full workflow. PASS.

## Project Structure

```text
include/midigenesis/analysis/screen_alerts.h   (new)
src/analysis/screen_alerts.cpp                  (new)
src/cli/studio/studio_screen.cpp                (flag, catalog param and output field)
tests/core_standalone/screen_alerts_check.cpp   (new) + tests/screen_alerts.cmake (new, included from tests/CMakeLists.txt)
tests/cli/studio/screen/r6_studio_screen.cmake  (--alerts block)
generated references (command catalog, cli reference, interface index) regenerated
```

Files are disjoint from the other slots (slot 4 owns generators and the analysis motif report; this adds a new analysis
file and does not edit originality_screen.cpp).
