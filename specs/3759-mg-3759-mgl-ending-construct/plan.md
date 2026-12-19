# Implementation Plan: MGL ENDING construct

**Branch**: `feat/mg-3756-3761-mgl-arrange` | **Date**: 2026-12-19 | **Spec**: [spec.md](spec.md)

## Summary

A section item `ENDING HIT [AT BEAT b]` or `ENDING FADE [n BARS]` (ENDING, HIT, FADE plain words) is stored on the section. Semantic checks keep it on the last section and in range. After every other shaping step, the compiler cuts the last section's plan cells at the hit and adds one hit per playing track, or fades the last n bars.

## Technical Context

**Language/Version**: C++20, CMake presets
**Primary Dependencies**: mg_core (src/mgl, src/generators); Qt-free, no I/O in core
**Testing**: CTest `core.mgl_arrange_group` subcases (planted plans in the test source) and `cli.mgl_*` cases
**Target Platform**: Windows x64 of record; Linux, macOS development
**Project Type**: library + CLI
**Constraints**: plans without ENDING compile byte-identically; no note sounds after the song end
**Scale/Scope**: a few source files, one test file

## Constitution Check

- I C++/CMake only: PASS. II Qt-free deterministic core: PASS (core code in src/mgl, no Qt, no I/O; same seed, same
  bytes). III modular, opt-in: PASS. IV MIDI correctness: compiled songs still pass the score validator: PASS.
  V own tests only (feature regexes, cli mgl suite): PASS. VI no quality claim; contrast and endings are described, not
  scored: PASS. VII planted fixtures only, no copied music: PASS.

Post-design re-check: unchanged, PASS.

## Project Structure

```text
include/midigenesis/mgl/ast.h         SectionStmt::ending, endingBeat, endingBars
include/midigenesis/mgl/directives.h  applyEndingHit(), applyEndingFade()
src/mgl/parser.cpp, format.cpp, ast_json.cpp, schema.cpp, grammar_export.cpp, coverage.cpp, semantic.cpp
src/mgl/directives.cpp                hit and fade
src/mgl/compiler.cpp                  step 5d after the velocity curve, note mgl.compile.ending
tests/core_standalone/mgl_arrange_group_check.cpp, tests/mgl/CMakeLists.txt
```

## Design

1. Parser: in a SECTION block an identifier `ENDING` is an item (isItemKeyword accepts it in section context, as
   DRUM_MAP for tracks). Then `HIT` [AT BEAT beat] or `FADE` [Integer BARS|BAR]. JSON: ending "hit"/"fade", ending_beat
   (beat text, only for hit), ending_bars (only for fade).
2. Semantic: ending not on the last section -> mgl.sem.ending_not_last; beat must lie inside the last bar's meter;
   bars 1..section bars -> mgl.sem.range; ending_beat with fade or ending_bars with hit -> mgl.sem.contradiction.
3. Hit (per plan cell of the last section, base_lock cells skipped): H = tick of (last bar, beat). Remove notes starting
   at or after H, cut notes sounding over H. If the cell had notes: velocity = max velocity of notes in the last bar
   before H (else 100); drums/percussion: 36 and 49; pitched: chord at H (c.chords), bass the root, chordal roles all
   tones, single-line roles the tone nearest the last pitch; each tone at the octave nearest the middle of the cell's
   register range; length s1 - H.
4. Fade: notes starting in [start of last n bars, s1): v' = clamp(round(v (1 - 0.8 t)), 1, 127).

## Evidence

- `mgl.arrange.ending_hit` (AC-1, SC-001): beat 1 and beat 3 hits; chord tones, kick and crash, nothing after the end.
- `mgl.arrange.ending_fade` (AC-2, SC-002): falling bar means over the faded bars.
- `mgl.arrange.ending_checks` (edge cases): not on the last section, ranges, round trip through format.
- Byte-identity without ENDING (AC-3, SC-003): the existing compile and corpus pin tests.

## Complexity Tracking

None.
