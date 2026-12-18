# Research: A fair-pair setting that really listens to the other tracks

## What the current settings do

`makeFairPair` (src/orchestration/fair_ab.cpp) makes side A with the plain offline regeneration and side B with a native variant job whose options are `contextAware` (MG-1061: the track's own held note and the chords at the edges) and `motif` (MG-1062: the hook of the bar before). `buildRegionContext` collects other tracks' onsets in the edge windows only, and nothing reads them to choose pitches. Amendment 001 of MG-1384 names this.

## Where to listen

- **Decision**: a new step in `regenerateRegion`, after the strategy's fresh notes (and after the context step when both are asked), driven by `RegenSpec::listen`.
- **Rationale**: every caller with the option gets the same rule; the variant job already passes options through `NativeVariantOptions`.
- **Alternatives considered**: post-processing the candidate in fair_ab (would bypass the regeneration's lock protection and report check).

## What a clash is

- **Decision**: 1 or 11 semitones modulo 12 against a note of a listened-to track whose sounding time overlaps the fresh note's.
- **Rationale**: the measurable core of "rubs"; other dissonances are style choices.

## The song's motif

- **Decision**: the track's notes in the first bar with at least two onsets, in the starting version; placed at each section start in the region (or every four bars without sections) with its rhythm and steps, shifted as a whole by the smallest shift (0, -1, +1, ... ±11) that keeps every note in the track's range and free of clashes; fresh notes that start inside a placed statement's span are replaced.
- **Rationale**: true "repetition" of one motif across the song; works for imported songs without MGL themes.
- **Alternatives considered**: MGL theme motifs (`Composition::motifs`): absent from imported songs and stated in scale degrees.

## Record labels

- **Decision**: new labels `native, listens: fits the other tracks` and `native, listens: fits the other tracks and repeats the song's motif`.
- **Rationale**: the old label `native, fits the other tracks` already means "joins the bars around it" for records made before amendment 001, so it cannot be reused.

## Guard rail

The fair pair stores candidates only; the new options are off for every other caller of `regenerateRegion` (chart morphs, MGL, studio regenerate), so no chart export, score or delivered song changes.
