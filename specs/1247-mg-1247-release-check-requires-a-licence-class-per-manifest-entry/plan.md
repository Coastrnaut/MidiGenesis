# Implementation Plan: Release check requires a licence class per manifest entry

**Branch**: `feat/mg-1246-1283-portability-export` | **Date**: 2026-12-12 | **Spec**: [spec.md](spec.md)

## Summary

`tools/evidence` gets one licence-class table (new `licences.h/.cpp`): class names, terms text, the path rule, the
manifest map builder, the README section writer and the defect function. `release assemble` writes `licences` into the
manifest and a "Licence classes" README section; `release check` adds `licences` (file to class) to its report and the
defects `licence_missing`, `licence_unknown`, `licence_extra`, `licence_readme`. The equivalence harness
(`tests/r6/r7/repro_harness.cpp`, CTest `evidence.r7_release`) strips the declared C++-only parts before comparing with
the pinned Python oracle, copies the planted check cases from the mg_evidence-assembled release, and adds the planted
licence cases (three kinds, missing, unknown, extra, README missing a class, no map), run on mg_evidence only.

## Technical Context

**Language/Version**: C++20; CMake 3.25+ | **Dependencies**: none new (mg_evidence, Qt-free)
**Testing**: `evidence.r7_release` (extended); `evidence.*` tests touching release unchanged otherwise
**Constraints**: evidence.py unchanged (pinned oracle); exit codes unchanged (defects exit 0, outcome `defects`)
**Scale/Scope**: release.cpp (two hooks), new licences.cpp, repro_harness.cpp, tools/evidence/CMakeLists.txt

## Constitution Check

VII Provenance and licence preservation: directly served (every released file states its licence). V test-first:
planted cases first. VI honest: README states each class's terms. PASS.

## Project Structure

```text
tools/evidence/licences.h, licences.cpp   # class table, rule, map, README section, defects
tools/evidence/release.cpp                # assemble writes map + README section; check reports + defects
tools/evidence/CMakeLists.txt             # source list (if not globbed)
tests/r6/r7/repro_harness.cpp             # declared-difference normalisation + planted licence cases
specs/1247-.../contracts/licence-classes.md
```

## Complexity Tracking

None.
