# Implementation Plan: MG-3323 Hook and theme return realised

**Branch**: `feat/r7-g096-studio-cli` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

The MG-3831 recurrence report gains one return entry per recorded theme and for the measured hook: found with the later
bars read from the notes' places, or not found with the section types searched. The JSON of `studio melody recurrence`
(mg.hook_recurrence/1) gets the added `returns` list; no existing field changes.

## Technical Context

**Language/Version**: C++20 | **Primary Dependencies**: mg_core analysis (hook_recurrence) | **Storage**: none (read-only) |
**Testing**: `mg_core_tests hook_return_check`; existing `hook_recurrence_check` and cli studio recurrence tests |
**Target Platform**: Windows x64 (Linux/macOS dev) | **Project Type**: library + CLI | **Constraints**: offline, read-only,
existing fields unchanged | **Scale/Scope**: 1 struct + 1 function + JSON list, 1 catalog description, 1 check, 3 CTest rows

## Constitution Check

- Qt-free core: analysis is mg_core. PASS.
- Offline/read-only: no provider; the song is not changed. PASS.
- Fixtures: no golden holds this report (grep of tests/ for `mg.hook_recurrence` output: only cmake checks of fields); the generated studio catalogue reference changes for the output description and is regenerated. PASS.
- Interfaces: no new command or schema literal; one added output field. PASS.

## Project Structure

```text
include/midigenesis/analysis/hook_recurrence.h   ReturnEntry, planReturns
src/analysis/hook_recurrence.cpp                 planReturns; hookRecurrenceJson adds "returns"
src/cli/studio/studio_song_measure.cpp           recurrenceCatalog output names "returns"
tests/core_standalone/hook_return_check.cpp      AC-1, AC-2, label-only, tags removed
tests/core/CMakeLists.txt                        backlog.mg3323.ac01_hook_return_located, .ac02_not_found_sections_searched, .ac03_label_only_not_found
tests/resources/generated/reference/...          regenerated catalogue reference (studio melody recurrence output)
```

**Structure Decision**: the entries are derived from the existing report, so the place finder is not touched.

## Complexity Tracking

None.
