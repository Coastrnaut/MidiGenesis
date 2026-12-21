# Implementation Plan: Within-section and cross-section theme recurrence (MG-2589)

**Branch**: `feat/g-mgl-extends` | **Date**: 2026-12-20 | **Spec**: [spec.md](spec.md)

## Summary

The MG-1270 theme check already counts statements of a theme per section (`ThemeSection::statements`). This feature
derives two separated recurrence values from those counts: within-section repeats (statements beyond the first inside a
section) and cross-section returns (sections holding a statement, minus one), per section, per theme and for the main
theme, and writes them as added fields of the `mg.theme_check/1` JSON. Nothing else in the check changes; the metric
longform.theme_recurrence (computed in analysis.cpp, not here) is untouched.

## Technical Context

**Language/Version**: C++20 | **Primary Dependencies**: mg_core analysis (theme_check) | **Storage**: none
**Testing**: new `tests/core_standalone/mg2589_theme_recurrence_split_check.cpp`, test `backlog.r8_316.ac01`
(mg_core_tests driver, PASS_REGULAR_EXPRESSION "mg2589_theme_recurrence_split_check: OK"); the existing
`theme_check_check` test must still pass unchanged.
**Target Platform**: Windows x64 of record; Linux/macOS CI | **Project Type**: library + CLI
**Performance Goals**: none beyond today (linear in notes) | **Constraints**: Qt-free core, deterministic, offline;
no CHART-read metric change (decision 325) | **Scale/Scope**: two source files, one test

## Constitution Check

- II Local-first, deterministic core: pure function of the Composition, no I/O. PASS.
- V Proportionate verification: one planted test with a planted-revert failure mode. PASS.
- VI Honest quality claims: counts only, the report keeps its "not a quality judgement" note. PASS.
- Qt-free mg_core: no new dependency. PASS.
Post-design re-check: unchanged, PASS.

## Project Structure

```text
include/midigenesis/analysis/theme_check.h   # new fields on ThemeSection, ThemeResult, ThemeCheckReport
src/analysis/theme_check.cpp                 # derive values; JSON fields
tests/core_standalone/mg2589_theme_recurrence_split_check.cpp
tests/core/CMakeLists.txt                    # backlog.r8_316.ac01
tests/governance/gate_core_step/core-step-dropped-tests.tsv, tests/r6/end_user_paths/honesty-reasons.json  # only if the checks require a row
```

**Structure Decision**: extend the existing report in place; no new module.

## Complexity Tracking

None.
