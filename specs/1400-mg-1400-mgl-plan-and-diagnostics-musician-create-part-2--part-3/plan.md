# Implementation Plan: A theme keeps its bars in a section of another meter (MG-1400)

**Branch**: `feat/language-lane-1` | **Date**: 2026-12-12 | **Spec**: [spec.md](spec.md)

## Summary

THEME gets the optional item `METER n/d`. Where a track plays such a theme in bars of another length, the compiler fits each
written bar into one bar of the section before it places the notes. The length checks use the same helper.

## Technical Context

**Language/Version**: C++20, Qt-free core. **Dependencies**: none new.

**Constraints**: additive language change. It shares grammar revision 2 and schema revision 4 with MG-1393 and MG-1396.

**Testing**: `mgl.theme.remeter_3_4` (written, run deferred).

**Files**: include/midigenesis/mgl/ast.h, include/midigenesis/mgl/directives.h, src/mgl/directives.cpp, compiler.cpp,
theme_follow.cpp, lint.cpp, parser.cpp, semantic.cpp, format.cpp, ast_json.cpp, schema.cpp, grammar_export.cpp,
coverage.cpp; tests/core_standalone/mgl_theme_meter_check.cpp.

## Constitution Check

| Rule | Result |
|---|---|
| Core stays free of Qt, network and file access | Pass |
| Deterministic output for the same plan | Pass: whole ticks, fixed order |
| Recorded outputs change only with a stated version | Pass: opt-in item, new language revision |
| No new dependency, no new Python | Pass |

## Research

| Decision | Why | Not chosen |
|---|---|---|
| State the meter in the theme | existing plans keep their bytes; the plan says what it means | always regroup, which changes recorded compile hashes |
| Shorten the longest notes | short notes and their rhythm stay audible | scale all notes by 3/4, which gives uneven note values |
| Hold the last note in a longer bar | no rest is invented | add a rest |

## Phases

1. Language item. 2. Regrouping. 3. Checks. 4. Test, guide, language revision.
