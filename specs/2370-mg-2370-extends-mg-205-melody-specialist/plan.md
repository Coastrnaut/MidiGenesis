# Implementation Plan: Vary a theme in one section, and label melody candidate scores (MG-2370)

**Branch**: `feat/spec-ahead-5` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

US1 (override THEME transforms, Qt-free mg_core, src/mgl):
- AST: `SectionOverride` (include/midigenesis/mgl/ast.h:221) gains `std::vector<MotifTransform> themeTransforms;`
  (the type `PhraseItem::transforms` uses, ast.h:183).
- Parser: src/mgl/parser.cpp:1375 (`if (ok2.text == "THEME")`): after the name, read transforms with the same
  `while (isTransformWord()) transform(...)` loop as phrase items (parser.cpp:1124), path
  `<override>/theme_transforms/<k>`.
- Formatter: src/mgl/format.cpp:300 writes `THEME <name>` followed by each transform in the phrase-item form.
- MGL JSON: src/mgl/ast_json.cpp:579 allows key `theme_transforms` (read with the phrase-item transform reader,
  ast_json.cpp:231) and writes it at :1020 only when non-empty.
- Arrangement: `Cell` (include/midigenesis/mgl/arrangement.h:69) gains `std::vector<MotifTransform> themeTransforms`,
  set in src/mgl/arrangement.cpp:428 from the override.
- Compiler: src/mgl/compiler.cpp:879 resolves `material`; when the cell has transforms, apply them in order with
  `applyTransform` (src/mgl/motif.cpp:65, with the plan key as for phrase items) to a local copy before tiling; a
  failure is the existing transform diagnostic at `overrideThemePath(...)` + `_transforms/<k>`; `out1.origin` becomes
  `theme:<name> <written transforms>`; motif ids are the base theme's.
- Coverage table: one row `override.theme_transforms` in src/mgl/coverage.cpp (R::Compiled, MG-2370).

US2 (score basis label, mg_core src/orchestration):
- `MelodyCandidate` (include/midigenesis/orchestration/melody_specialist.h) gains `std::string scoreBasis =
  kMelodyScoreBasis;` with `inline constexpr const char* kMelodyScoreBasis = "model estimate, not listening";`. The
  score formula at src/orchestration/specialists/melody_specialist.cpp:140 is unchanged; `melodyProposal` (:613) is
  unchanged.
- Test slot `scoreBasisAndComponents` in tests/unit/test_orch_melody.cpp; registered by name as
  `backlog.r8_097.ac02` in tests/qt/CMakeLists.txt beside `backlog.mg_3076.*` (line 648).

## Technical Context

**Language/Version**: C++20 | **Dependencies**: none new | **Testing**: CTest (core standalone + mg_qt_tests slot)
**Constraints**: mg_core Qt-free; plans without override transforms parse, format and compile byte-identically; no
provider; offline. | **Scale**: transforms per override at most as for a phrase item (the parser's existing limit).

## Constitution Check

- Qt-free core: both changes in mg_core. PASS. Offline, no provider, no spend. PASS.
- Stored plans and songs replay unchanged (new syntax only adds; JSON key written only when set). PASS.
- No metric value or registry row changes; CHART inputs unchanged. No ruling needed. PASS.
- MGL grammar addition: the grammar export and coverage tables gain one row (governance `interface_index` and the MGL
  coverage test are in the targeted set).

## Project Structure

```text
include/midigenesis/mgl/ast.h, arrangement.h      src/mgl/parser.cpp, format.cpp, ast_json.cpp, arrangement.cpp,
compiler.cpp, coverage.cpp                         include/midigenesis/orchestration/melody_specialist.h
src/orchestration/specialists/melody_specialist.cpp
tests/core_standalone/mg2370_override_transform_check.cpp (new), tests/core/CMakeLists.txt
tests/unit/test_orch_melody.cpp, tests/qt/CMakeLists.txt     docs/mgl reference (override THEME line)
```

## Complexity Tracking

None. Proposed split: MG-2370a US1 (about 2 h), MG-2370b US2 (about 1 h).
