# Implementation Plan: Theme fragment search needs a longer minimum fragment

**Branch**: `feat/g-theme-findings` | **Date**: 2026-12-21 | **Spec**: [spec.md](spec.md)

## Summary

Add a version 2 of the MG-1480 theme report. `searchTheme(song, theme, options, reportVersion)` with version 2 raises
`DevelopmentOptions::minFragmentNotes` to `themeFragmentMinimumV2(themeNotes, options.minFragmentNotes)` =
min(themeNotes - 1, max(3, ceil(3 * themeNotes / 4), caller minimum)) for four notes or more, and the theme's length (no fragments) for three or fewer, runs the
unchanged MG-680/687 search (direct and inverted, both with the larger minimum), and records `version` and `minFragmentNotes` on the report. `themeSearchReportJson` writes
schema v2 and a `changes` entry only for version 2; the version 1 path and JSON are untouched. A new Qt-free check copies
the MG-3046 song, plants two real fragments, and proves the acceptance.

## Technical Context

**Language/Version**: C++20
**Primary Dependencies**: mg_core analysis (theme_search, development_detector, motif_search); no Qt
**Testing**: CTest `core.mg3845_theme_fragment_minimum` (mg_core_tests)
**Constraints**: v1 report and MG-680 output byte-identical; new schema literal registered in the interface index
**Scale/Scope**: ~40 lines in theme_search.{h,cpp}, 1 check (~220 lines)

## Constitution Check

- II Deterministic, Qt-free core. PASS.
- V/VI Honest verification: v1 unchanged and proven; v2 change named in its report. PASS.

Post-design: PASS.

## Project Structure

```text
include/midigenesis/analysis/theme_search.h    # kThemeSearchReportSchemaV2, themeFragmentMinimumV2, version fields, overload
src/analysis/theme_search.cpp                  # v2 path and JSON
tests/core_standalone/theme_fragment_minimum_check.cpp  # new check
tests/core/CMakeLists.txt                      # registration (next to the MG-3046 check)
tests/resources/generated/reference/interfaces/interface-index.json  # regenerated (new schema literal)
```

## Complexity Tracking

None.
