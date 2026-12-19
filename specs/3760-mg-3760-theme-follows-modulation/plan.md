# Implementation Plan: fixed THEME follows a modulation; lint

**Branch**: `feat/mg-3756-3761-mgl-arrange` | **Date**: 2026-12-19 | **Spec**: [spec.md](spec.md)

## Summary

Authored (THEME or PHRASE) cells are moved by the tonic interval between the plan KEY and the key in force at each note, unless the track says `KEY_CHANGE KEEP`. One shared function does this in the compiler and in lint. A new lint rule `lint.theme.key_mismatch` names pitch classes outside the key in force.

## Technical Context

**Language/Version**: C++20, CMake presets
**Primary Dependencies**: mg_core (src/mgl, src/generators); Qt-free, no I/O in core
**Testing**: CTest `core.mgl_arrange_group` subcases (planted plans in the test source) and `cli.mgl_*` cases
**Target Platform**: Windows x64 of record; Linux, macOS development
**Project Type**: library + CLI
**Constraints**: plans with no foreign key under an authored cell compile byte-identically
**Scale/Scope**: a few source files, one test file

## Constitution Check

- I C++/CMake only: PASS. II Qt-free deterministic core: PASS (core code in src/mgl, no Qt, no I/O; same seed, same
  bytes). III modular, opt-in: PASS. IV MIDI correctness: compiled songs still pass the score validator: PASS.
  V own tests only (feature regexes, cli mgl suite): PASS. VI no quality claim; contrast and endings are described, not
  scored: PASS. VII planted fixtures only, no copied music: PASS.

Post-design re-check: unchanged, PASS.

## Project Structure

```text
include/midigenesis/mgl/ast.h          TrackStmt::keyChange
include/midigenesis/mgl/theme_follow.h followKeyChanges()
src/mgl/theme_follow.cpp               the move
src/mgl/parser.cpp, format.cpp, ast_json.cpp, schema.cpp, grammar_export.cpp, coverage.cpp, semantic.cpp
src/mgl/compiler.cpp                   call before FOLLOW HARMONY
src/mgl/lint.cpp                       realisation uses the move; rule key_mismatch
tests/core_standalone/mgl_arrange_group_check.cpp, tests/mgl/CMakeLists.txt
```

## Design

1. Parser: in a TRACK block an identifier `KEY_CHANGE` followed by FOLLOW or KEEP (plain words). JSON key_change
   "follow"/"keep". Format writes it after MAX_LEAP.
2. followKeyChanges(notes, spans, songKey): for each note, the span holding its start; if the span's key tonic is set,
   readable, and differs from the song key tonic, d = (k - song) mod 12, d > 6 ? d - 12 : d (6 stays down: d=6 -> -6);
   pitch += d, folded by octaves into 0..127. No KEY in the plan: no-op.
3. Compiler: authored cells, after tiling and before followHarmony, unless keyChange == keep.
4. Lint: the strong-beat realisation applies the same move; then for each authored cell, pitch classes of realised
   notes whose span key differs from the song key and lie outside that key's scale -> one warning per (track,
   section, theme) naming them. The rule runs, and is listed in rulesRun, only for a plan with a KEY_CHANGE KEEP track;
   lintRules() keeps its 12 entries, because pinned experiment prompts quote that list (src/orchestration/plan_rule_arms.cpp)
   and recorded runs hold lint reports.

## Evidence

- `mgl.arrange.key_follow` (AC-1, SC-001): modulated chorus pitch classes in F# dorian, first chorus as written.
- `mgl.arrange.key_keep_lint` (AC-2, SC-002): KEEP keeps pitches; lint names THEME, section and G; default has no finding.
- `mgl.arrange.key_no_modulation` (AC-3): without MODULATE, FOLLOW and KEEP compile to the same bytes; the existing pins
  cover every other plan (SC-003).

## Complexity Tracking

None.
