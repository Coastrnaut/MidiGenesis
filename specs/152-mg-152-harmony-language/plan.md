# Implementation Plan: MG-152 Harmony language

**Branch**: `worktree-agent-adefbcd3f17585aff` | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

Extend the MGL v1 harmony statement (optional, backward-compatible additions) with roman numerals in
bars, `VOICING`, `CADENCE`, `MODULATE` and `LOCK` items; validate them in the semantic pass
(`mgl.harm.*`); resolve a plan into exact chord spans on the MG-151 timeline (`realizeHarmony`);
transpose harmony intent (`transposeHarmony`); and write spans into a composition as `mg::ChordEvent`s
while refusing to change locked chords (`applyHarmony`, typed error `mgl.harm.locked`).

## Technical Context

**Language/Version**: C++20 / MSVC x64, /W4 /WX

**Primary Dependencies**: `mg_core` only — `mgl/ast.h`, `mgl/timeline.h` (MG-151), `theory/theory.h` (`parseRoman`, `romanToChord`, `parseChordSymbol`, `classifyCadence`, `realizeChord`, `spellPitchClass`, `keyPrefersFlats`, `findScale`), `core/score.h` (`ChordEvent`, `Composition`)

**Storage**: N/A (in-memory)

**Testing**: `tests/unit/test_mgl_harmony.cpp` (QtTest, slot bodies out of class); fixtures `tests/fixtures/mgl/harmony/*.mgl` + `oracle.json` (hand-computed spans) + `cases.json` (negative manifest); Qt-free smoke in `tests/core_standalone/mgl_check.cpp`; seeded fuzz of harmony text parsing

**Target Platform**: Windows x64 (Debug, Release, core-only)

**Project Type**: library module (`src/mgl`)

**Performance Goals**: realization of a 1024-bar plan < 50 ms Debug

**Constraints**: no Qt, no I/O, no network; exact integer ticks; historical MGL fixtures byte-identical

**Scale/Scope**: 1 new header, 1 new source, edits to ast/json/lexer/parser/semantic; ~8 new diagnostic codes

## Constitution Check

mg_core stays Qt-free (PASS); offline, no network or file access (PASS); locks enforced with transactional refusal (PASS); single score of record — spans convert to existing `ChordEvent`, MGL stores no events (PASS); test-first with red log (PASS); historical fixtures preserved, additions are optional v1 fields (PASS); no copied music — fixtures are original generic progressions (PASS). Post-design: PASS.

## Project Structure

```text
include/midigenesis/mgl/ast.h        # HarmonyStmt += voicing, cadences, modulations, locks; isRomanNumeral
include/midigenesis/mgl/harmony.h    # NEW: ChordSpan, HarmonyRealization, realizeHarmony, transposeHarmony,
                                     #      toChordEvents, applyHarmony, expandHarmonyBars, checkHarmony
src/mgl/ast_json.cpp                 # schema + canonical JSON for the new fields; roman strings in bars
src/mgl/notation.cpp                 # isRomanNumeral
src/mgl/lexer.cpp                    # keywords VOICING CADENCE MODULATE LOCK; '#'/'/' + roman letter in words
src/mgl/parser.cpp                   # harmony items after bars: '; VOICING x; CADENCE t [AT BAR n]; MODULATE K AT BAR n; LOCK BARS a..b'
src/mgl/semantic.cpp                 # chord check accepts romans; calls checkHarmony
src/mgl/harmony.cpp                  # NEW
tests/unit/test_mgl_harmony.cpp      # NEW
tests/fixtures/mgl/harmony/          # NEW fixtures + oracle + cases
tests/core_standalone/mgl_check.cpp  # + MG-152 smoke
specs/147-.../contracts/mgl-ast-v1.md # §9 MG-152 additions (versioned addendum)
```

**Structure Decision**: same `mgl` module, one new header/source pair.

## Design Notes

- Placement: sections in order from bar 1; a section's harmony = its `HARMONY` reference, else `main` if declared, else none. The progression (expanded) cycles over the section; harmony bar index restarts per section. No sections: first harmony from bar 1 for its expanded length.
- Bar split: k chords in a bar of T ticks → each T/k; non-integral → `mgl.harm.inexact_split`.
- Key in force at harmony bar h: last modulation with bar ≤ h, else document key. Roman without key → `mgl.harm.roman_without_key`.
- Cadence check: at goal bar b (default last bar) the last chord of bar b and the chord before it (expanded order); if both are roman numerals, `classifyCadence` must equal the type, else `mgl.harm.cadence_mismatch`.
- Voicing (default close): close = `realizeChord(chord, 60)`; open = close with the 2nd-lowest voice raised an octave (≥3 voices); drop2 = 2nd-highest voice lowered an octave (≥3 voices); drop3 = 3rd-highest lowered (≥4 voices, else drop2); spread = lowest voice an octave lower.
- Transpose: tonic and modulation tonics via `spellPitchClass(pc+n, keyPrefersFlats(pc+n, mode))`; absolute chords re-spell root and slash bass with the flat preference of the (new) key in force, else of the original spelling; suffix text kept; romans unchanged.
- applyHarmony: precondition check of every locked existing chord, then replace; refusal returns `Status` error `mgl.harm.locked`, composition untouched.
- Diagnostics: `mgl.harm.roman_without_key`, `mgl.harm.unknown_roman`, `mgl.harm.bar_range`, `mgl.harm.lock_range`, `mgl.harm.duplicate_modulation`, `mgl.harm.cadence_mismatch`, `mgl.harm.inexact_split`, `mgl.harm.locked`; schema enum for voicing/cadence type; parse codes reused.

## Complexity Tracking

No violations.
