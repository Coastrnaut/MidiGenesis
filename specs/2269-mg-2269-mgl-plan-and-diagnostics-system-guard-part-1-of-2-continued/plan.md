# Implementation Plan: plan against brief - progression and declarations before compile (MG-2269)

**Branch**: `feat/spec-ahead-8` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

Add an optional `progression` field to the song brief and compare it, in the brief's key, with the chords the plan places
on each song bar (root and triad class), as advisory notes in `mgl validate --brief`. AC-2 reuses MG-1966's key, tempo and
metre check (not built yet) and gives it its acceptance test, including a plan that fails only at compile.

## Technical Context

**Language/Version**: C++20 | **Primary Dependencies**: none new | **Storage**: the brief JSON gains one optional field
**Testing**: CTest, a mg_core test program plus a CLI script | **Target Platform**: Windows x64 (Linux/macOS dev)
**Constraints**: mg_core Qt-free; no notes generated (no generator run); MGL grammar unchanged; briefs without the field
byte-equal (`briefToJson` writes it only when set, so `briefHash` of old briefs is unchanged)

## Real code read

- src/mgl/semantic.cpp:540 `checkPlanAgainstBrief(doc, briefGenre)` and include/midigenesis/mgl/semantic.h:41-46: the
  MG-1959 genre check that `mgl validate --brief` joins into the validation diagnostics (src/cli/mgl_cli.cpp:331-345).
- src/cli/brief_options.cpp:121 `briefGenre(path)`: reads the brief as `composer::parseBrief` (or a `hints` object).
- src/composer/brief.cpp: `briefToJson` writes optional fields only when set (:131-132), the strict key list (:150) refuses
  unknown keys, field parsers from :188; include/midigenesis/composer/brief.h:46 `SongBrief` (no key, no progression).
- include/midigenesis/mgl/harmony.h: `realizeHarmony(doc, timeline)` -> `ChordSpan {bar, root, quality, bass, roman,
  key ...}` ordered by tick, sections in order with their HARMONY; include/midigenesis/mgl/timeline.h:75 `buildTimeline`.
  Both are generator-free (used by validation stages).
- include/midigenesis/theory/theory.h:44-73 `ChordQuality {symbol, intervals}`, `parseRoman`, `romanToChord(text, key)`.
- include/midigenesis/ai/ai.h:133 `statedKeysInPrompt`: the brief key source MG-1966 plans (`BriefValues`).
- specs/1966-*/plan.md (Brief pre-check): `BriefValues {key, tempo, metre, genre}`, codes and exit 5 on contradictions.

## Design

1. Brief field: `SongBrief::progression` (`std::vector<std::string>`, 0..64 items, each 1..16 bytes); parse in
   src/composer/brief.cpp (key list + parser), write in `briefToJson` only when non-empty; limit errors use
   `composer.brief.limit`. Not added to any prompt builder.
2. `BriefValues` (MG-1966) gains `progression`; `briefValues(path)` in src/cli/brief_options.cpp fills it.
3. `std::vector<Diagnostic> checkProgressionAgainstBrief(const Document&, const BriefValues&)` in src/mgl/semantic.cpp:
   no progression -> note `mgl.sem.brief_no_progression` ("progression not stated"); progression without key -> the same
   note with "key not stated"; else `buildTimeline` + `realizeHarmony`, first span per song bar 1..N, `romanToChord` in
   the brief key; triad class from the quality intervals (third 4 -> major, 3 -> minor with fifth 6 -> diminished, fifth 8
   -> augmented, no third with 2 or 5 -> suspended, power chord matches major or minor); a difference -> note
   `mgl.sem.brief_progression_bar` with path `/progression/<i>`, message "bar <b>: the brief asks for <A> (<roman>), the
   plan has <P>"; a bad roman numeral -> one note naming it; bars past the song end -> one note "not reached"; at most 32
   notes then one count note. Severity Note only, so `cliExitCode` and `preview.ok` are unchanged.
4. mgl_cli.cpp validate --brief: call it beside the genre and MG-1966 checks (same join loop).
5. Registry rows (src/mgl/diagnostic_registry.cpp) for both codes, severity `n`; regenerate the registry export.
6. AC-2: no new product code beyond MG-1966 FR-005; the test plants a plan whose only error is compile-stage
   (`mgl.compile.*`) and asserts the three declaration mismatches are reported by validate before any compile output.

## Tests

`tests/core_standalone/brief_progression_check.cpp` (mg_core) registered in `tests/brief_progression.cmake` (included from
tests/CMakeLists.txt): `backlog.cap_0627.ac01_brief_progression_per_bar` and
`backlog.cap_0627.ac02_plan_declaration_matches_brief_before_compile`; plus `core.brief_progression_field` (brief round
trip: absent field byte-equal, present field round-trips, limits refused).

## Constitution Check

Qt-free core: yes. Offline: no provider. Stored projects and briefs unchanged (optional field written only when set).
No metric registry row, no CHART change, no prompt change. MGL grammar unchanged. PASS before and after design.

## Project Structure

Source: include/midigenesis/composer/brief.h, src/composer/brief.cpp, src/cli/brief_options.{h,cpp}, src/mgl/semantic.cpp,
include/midigenesis/mgl/semantic.h, src/mgl/diagnostic_registry.cpp, src/cli/mgl_cli.cpp,
tests/core_standalone/brief_progression_check.cpp, tests/brief_progression.cmake.
Shared with MG-1966: src/mgl/semantic.cpp, src/cli/brief_options.cpp, src/cli/mgl_cli.cpp.
