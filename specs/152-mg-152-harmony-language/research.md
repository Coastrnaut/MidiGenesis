# Research: MG-152 Harmony language

## R-152-1 Roman numeral vocabulary from the existing theory library
- **Decision**: roman numerals are parsed and realised only by `theory::parseRoman` / `romanToChord` (MG-023), including secondary targets (`V7/V`), accidentals (`bVII`, `#iv`) and suffixes (`7`, `maj7`, `o`, `o7`, `+`, `sus4`...).
- **Rationale**: one chord vocabulary for generators, analysis and MGL; no duplicate rules.
- **Alternatives**: a separate MGL roman grammar (rejected: divergence risk).
- **Source**: standard functional-harmony roman numeral notation (textbook convention, e.g. Kostka & Payne, *Tonal Harmony*) as already encoded in src/theory/harmony.cpp; no copied musical material.

## R-152-2 Cadence types
- **Decision**: authentic, half, plagal, deceptive, checked with `theory::classifyCadence`.
- **Rationale**: same four types already classified by MG-023; checking only roman–roman pairs avoids guessing the function of absolute chords in modulating contexts.

## R-152-3 Voicing names
- **Decision**: close, open, drop2, drop3, spread as deterministic default realizations.
- **Rationale**: standard arranging terms (close/open position, drop-2/drop-3); concrete pitches let tests check them exactly. Generators may revoice unlocked chords later.

## R-152-4 Harmony-relative bar numbers
- **Decision**: LOCK/CADENCE/MODULATE count bars of the expanded progression.
- **Rationale**: a harmony is reusable across sections; plan-absolute bars would break when sections are reordered. Transposition and meter changes never move harmony-relative bars, so lock boundaries are invariant by construction and land on timeline bar starts.

## R-152-5 Lock enforcement point
- **Decision**: MGL marks spans locked; `applyHarmony` refuses changes to existing locked `ChordEvent`s (all-or-nothing).
- **Rationale**: locks live in the score of record (contract §6); MG-159 adds general transactional patches.

Provenance: textbook notation conventions only; no novel technique claimed, no external code or data used.
