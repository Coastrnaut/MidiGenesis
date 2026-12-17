# Implementation Plan: Chord-aware generator output for splices

**Branch**: `feat/mg-3644-atomic-bundles` (MG-3646 on its predecessor's branch) | **Date**: 2026-12-17 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/3646-mg-3646-chord-aware-generator-splices/spec.md`

## Summary

`preview` and `generate` gain opt-in options that set the key and a chord plan (given, diatonic or read from a parent chart
section), run the strategy in that context, and fit the produced pitched notes: strong-beat notes onto chord tones, the
rest onto scale tones. The fit is deterministic and reports every moved note. Without the new options nothing changes.

## Technical Context

**Language/Version**: C++20 (MSVC, GCC, Clang), CMake

**Primary Dependencies**: existing mg_core modules: theory (roman numerals, chord symbols, scales), generators
(`isStrongBeat`, `Context`, preview), mgl chart reader (`compileChart`, `toComposition`, `dialectInfo`), analysis
(`estimateKey`) used from the CLI only

**Storage**: files: MIDI out, optional JSON fit report (written atomically)

**Testing**: CTest CMake script test `cli.preview_fit` (runs `midigenesis` and checks with `string(JSON)`); dev fixtures

**Target Platform**: Windows x64 (record), Linux and macOS (development)

**Project Type**: CLI plus Qt-free core library

**Performance Goals**: the fit is linear in notes times at most 13 candidates; well under a second for 64 bars

**Constraints**: Qt-free core; std::stable_sort only; byte-identical output without the new options

**Scale/Scope**: about 300 lines of core C++, 200 lines of CLI, one CMake test, one small synthetic v2 chart

## Constitution Check

- I Native toolchains: C++/CMake only, no new language. PASS
- II Local-first, deterministic core: no network, no randomness in the fit, same input same bytes. PASS
- III Modular engines: the fit is a post-step module; strategies are unchanged. PASS
- IV Verified MIDI correctness: notes keep timing, duration and velocity; pitches stay 0..127; no same-start duplicates. PASS
- V Proportionate verification: one targeted CLI test plus byte-identity checks. PASS
- VI Honest claims: the test proves the stated harmony rule only; no listening claim. PASS
- VII Provenance/privacy: development fixtures only; no private chart committed. PASS

## Design

1. `include/midigenesis/generators/chord_fit.h`, `src/generators/chord_fit.cpp` (namespace `mg::gen`):
   - `parseChordPlan(text, key, timeMap, startBar, bars)`: comma-separated entries, each a roman numeral in the key
     (`theory::romanToChord`) or a chord symbol (`theory::parseChordSymbol`); one per bar, cycled. Errors
     `fit.plan_empty`, `fit.plan_chord`.
   - `diatonicPlan(key, timeMap, startBar, bars)`: triads stacked in thirds on scale degrees 0, 5, 2, 6, cycled.
   - `estimateBarChords(score, firstBar, bars, excludedTracks, key)`: per bar, duration-weighted pitch classes of the
     pitched (channel != 9) tracks not excluded; best of 36 triads (12 roots x major, minor, diminished) by weight of
     its tones; ties: all tones in the key first, then lower root, then major, minor, diminished. Empty bar: previous
     chord, or the tonic triad.
   - `fitNotes(notes, ctx)`: in start order (stable), target set = chord pitch classes (with slash bass) on a strong beat
     when a chord is there, else the scale. Candidates at distance 1..6, lower first, inside 0..127, not equal to a
     pitch already starting at the same tick. Returns the moves.
   - `fitReportJson(...)`: `mg.fit.report/1`.
2. `src/cli/main.cpp`:
   - Option table: preview gains `key, chords, fit-parent, dialect, section, lane, fit-report`; generate gains `chords,
     fit-parent, dialect, section, lane, fit-report`.
   - `fitContext(...)`: builds the key, plan, tempo, metre and bar count from the options; for `--fit-parent` reads the
     chart with `compileChart` + `toComposition`, takes `score.sections[N-1]`, declared chords inside it, else estimates.
   - preview: when a fit option is given, the context is the fit context (time map at the section's tempo and metre,
     start bar 0) instead of the fixture; after `previewStrategy`, `fitNotes` on pitched output; MIDI from the fitted notes.
   - generate: after `composeSong`, set `chords` to the plan cycled per bar over the song, fit each pitched non-drum track.
   - All new code runs only when a new option is present (FR-010).
3. Tests: `tests/cli/preview_fit.cmake` + registration; `tests/fixtures/chart/fit-v2.mgchart` (synthetic, CHORDS);
   golden SHA-256 of `preview` and `generate` without options captured from the build before this change.
4. Docs: `docs/cli/README.md` (preview and generate options), CLI coverage map entries if the audit asks.

## Project Structure

```text
include/midigenesis/generators/chord_fit.h      new
src/generators/chord_fit.cpp                    new
src/cli/main.cpp                                options, fitContext, preview and generate hooks
tests/cli/preview_fit.cmake                     new
tests/cli/CMakeLists.txt                        register cli.preview_fit
tests/fixtures/chart/fit-v2.mgchart             new synthetic fixture
docs/cli/README.md                              options
```

## Complexity Tracking

None.
