# Research: Harmony-aware themes

Sources: research EP-2 (`docs/lab/engineering-plan.md`), `docs/lab/songs/TRIAL.md`, song-craft register row MG-620
(S1120, S016), lab metric `docs/lab/songs/fit.py`. No new external sources.

## D1 Fit predicate
- Decision: theme length T and loop length L in whole notes (rational); fit iff L/T or T/L is an integer.
- Rationale: equals MG-619's whole-bar rule (max % min == 0) for whole-bar themes and extends it to 1.5-bar hooks,
  the measured 49% case.
- Alternatives: only "T divides L" (rejects an 8-bar theme over a 4-bar loop, which realigns every cycle).

## D2 Strong beats and chord tones
- Decision: beat 1, plus beat 3 when the meter numerator is 4 (lab `fit.py`, MG-619 lint); chord tones = pitch
  classes of the score chord containing the note start.
- Rationale: the acceptance is measured with `fit.py`; the core test reimplements the same definition.

## D3 Snap rule
- Decision: nearest pitch whose class is a chord tone; ties: nearer to the previous realized note of the cell, then
  lower. Only strong-beat notes move.
- Rationale: smallest change to the written hook; S1120 shows departures off strong beats are idiomatic.
- Alternatives: snap all notes (destroys passing tones); snap to root only (larger leaps).

## D4 Transpose rule
- Decision: diatonic shift by the scale steps from the tonic to the chord root, smallest magnitude (range -3..+3 for
  heptatonic scales, ties down); chromatic roots shift by semitones (-6..+5); non-scale theme pitches move with the
  scale tone below them.
- Rationale: maps tonic-triad tones onto each diatonic triad's tones; keeps register near the written theme.
- Alternatives: chromatic transposition (out-of-key notes on ii/iii/vi).

## D5 Syntax
- Decision: `FOLLOW HARMONY [name [SNAP|TRANSPOSE]]`, mode words case-insensitive contextual identifiers read only
  after a harmony name; JSON `follow.mode` optional "snap"|"transpose"; canonical text always writes the target.
- Rationale: zero ambiguity with existing plans (an identifier there was a parse error before); no new reserved word.

## D6 Measured baseline
- Pinned pre-repair pop song, seed 1: MIDI sha256 3f25f949... (matches pin); `fit.py` HOOK_LINE strong-beat chord
  tones 0.486 (264 notes).
