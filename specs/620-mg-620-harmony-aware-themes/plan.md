# Implementation Plan: Harmony-aware themes

**Branch**: `feat/mg-620-harmony-aware-themes` | **Date**: 2026-12-03 | **Spec**: [spec.md](spec.md)

## Summary

Two additions in `mg_core` (src/mgl): (1) a theme/loop fit predicate shared by a new compile-time validation warning
`mgl.compile.theme_loop` and the MG-619 lint rule `lint.theme.loop_length` (now also for themes that are not whole
bars); (2) a realization of the existing `FOLLOW HARMONY` clause on theme tracks: snap strong-beat notes to the
nearest chord tone (default, or `SNAP`) or transpose each note diatonically per chord (`TRANSPOSE`). The mode word is
an optional contextual identifier after the harmony name. A new public header `midigenesis/mgl/theme_follow.h`
holds the predicate and the realization so the compiler and lint share one implementation.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX, CMake presets
**Primary Dependencies**: mg_core only (theory scales, score types, MGL timeline/harmony)
**Storage**: none (plan text and its JSON form only)
**Testing**: core standalone `mgl_theme_follow_check` (CTest `core.mgl_theme_follow`, in the Qt-free core suite and
Release), existing `core.mgl_lint`, `core.mgl`, parser/format/schema/coverage unit and drift tests, corpus pins
**Target Platform**: Windows x64
**Project Type**: library (mg_core) + CLI surface already present (`mgl validate`, `mgl compile`)
**Performance Goals**: realization O(theme notes x chords in section); negligible against generation
**Constraints**: byte-identical output for plans without FOLLOW HARMONY on a theme track; no Qt/network in core
**Scale/Scope**: ~300 lines of C++ plus tests and regenerated MGL reference docs

## Constitution Check

- I Native toolchain: MSVC/CMake only. PASS.
- II Local-first deterministic core: pure deterministic functions in mg_core, no I/O. PASS.
- III Modular engines: engines untouched; the realization applies only to engine-less theme tracks. PASS.
- IV MIDI correctness: notes keep start/duration/velocity; pitches folded into 0..127; existing pins asserted. PASS.
- V Test-first: red-phase log `.autonomy/evidence/MG-620/red-phase.log` before implementation. PASS (planned).
- VI Honest quality: strong-beat chord fit is a guard measured by code (cross-checked with the lab script), not a
  quality claim; no listening claimed. PASS.
- VII Provenance: test material is the pinned project corpus copy and project-authored fixtures. PASS.
- Studio 2.0 rules: no workspace mutation; locks respected because realization happens before the base merge. PASS.

## Divergence notes

- MG-617 (parallel) edits the parser for `IN <SECTION> { THEME }`; this feature touches only the FOLLOW branch of the
  track parser, the follow formatter line, the follow JSON object and its schema/coverage rows. Shared files:
  `src/mgl/parser.cpp`, `src/mgl/format.cpp`, `src/mgl/ast_json.cpp`, `src/mgl/schema.cpp`, `src/mgl/coverage.cpp`,
  `include/midigenesis/mgl/ast.h`, generated `docs/mgl/*`. Main is merged before the final commit.
- The aligned lint loop rule may change MG-616's exact corpus lint counts; updated with reasons (spec clarification).

## Project Structure

```text
include/midigenesis/mgl/theme_follow.h   (new) fit predicate, strong-beat test, followHarmony()
src/mgl/theme_follow.cpp                 (new)
include/midigenesis/mgl/ast.h            FollowSpec.mode (optional)
src/mgl/parser.cpp, format.cpp, ast_json.cpp, schema.cpp, coverage.cpp   mode word
src/mgl/compiler.cpp                     warning + realization in the theme-tiling branch
src/mgl/lint.cpp                         shared predicate; strong-beat check on realized pitches
src/CMakeLists.txt                       new source
tests/core_standalone/mgl_theme_follow_check.cpp (new), tests/CMakeLists.txt
tests/fixtures/round5/mg620/             (new) follow variants of the pinned pop song + fixtures
docs/mgl/*                               regenerated
```

## Complexity Tracking

None.
