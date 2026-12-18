# Implementation Plan: CHART 3 warning for directives with no MIDI effect

**Branch**: `feat/mg-3645-migrations-3695` | **Date**: 2026-12-18 | **Spec**: [spec.md](spec.md)

## Summary

In CHART 3 the chart reader gives one new warning wording for each SOUND line that reads cleanly (at the end of
`doSound`) and for each PROGRAM line, next to the existing note. The code table maps that wording to
`chart.directive.no_effect` (warning). CHART 3 checks report `mgchart-check/6`. Nothing is built differently.

The reference's refusal table and the `header.sound` and `pattern.program` entries name the code. The tests are:

- a planted-chart block in tests/mgl/chart_format3_check.cpp for CHART 3;
- the CHART 2 byte-identity of the check output;
- MIDI identity with and without the lines.

## Technical Context

- **Language**: C++20 in mg_core (src/mgl). It stays Qt-free and offline.
- **Files**:
  - src/mgl/chart_reader.cpp: `doSound` and the PROGRAM branch, guarded by `v3()`.
  - src/mgl/chart_codes.cpp: one kRead rule, placed before the generic rules.
  - include/midigenesis/mgl/chart_check.h: `kCheckRulesV3 = "mgchart-check/6"`.
  - docs/mgl/chart.md: the refusal table and two entries.
  - tests/mgl/chart_format3_check.cpp: the planted cases.
- **Tests**: chart_format3_check, core.chart_reference, and the chart and nollm suites (`^(chart|mgl|nollm)\.` and
  `core.chart_reference`).

## Constitution Check

| Principle | How the plan meets it |
|-----------|-----------------------|
| II. Offline, deterministic core | mg_core only, with no Qt and no network. Same input, same diagnostics. |
| IV. Verified MIDI correctness | No change to building. MIDI identity is tested. |
| VI. No unsupported claims | The warning states a documented fact: the reference's Effect "none". |

Gate result: PASS before and after design.

## Project Structure

```
specs/3695-mg-3695-chart-directive-no-effect/
src/mgl/chart_reader.cpp, src/mgl/chart_codes.cpp, include/midigenesis/mgl/chart_check.h
docs/mgl/chart.md
tests/mgl/chart_format3_check.cpp
```

## Complexity Tracking

None.
