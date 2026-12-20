# Research: MG-1535

## R1 What "the played tempo" is
- Decision: the tempo map of the played song (imported MIDI tempo events), copied whole with the meter map and ticks
  per quarter.
- Rationale: the failure mode is a fixed 120 BPM output; copying the time map makes every bar start at the same time.
- Alternatives: estimate tempo from onsets (out of scope, a later part; would need beat tracking).

## R2 Harmony source
- Decision: MG-1469 `harmonizeMelody` over the bars from the first to the last played note (`melodyBarRange`),
  strong-beat tolerance 60 ticks at 480 PPQ (a sixteenth's half) scaled by PPQ, grammar pop by default.
- Rationale: reuses the measured harmonizer; played notes land slightly off the beat.
- Alternatives: chord recognition per bar from all notes (duplicates the harmonizer).

## R3 Bass
- Decision: the chord root, in the lowest octave inside [36, 52] that holds it, one note per chord span.
- Rationale: plain, testable "bass plays the roots" behaviour; engine-based bass lines are a later part.
