# Amendment 001: second read (lead, 2026-12-13 01:02)

- The chords are written only over the melody's own bars (first to last, `melodyBarRange`); every chord outside them,
  every locked chord, the chords of locked sections and of chord region locks stay (`mergeHarmonizedChords`); the new
  track plays only the chords added.
- A strong beat counts within a stated tolerance (a 32nd note in the command); with no strong-beat note the share is
  "none found", never 1.00.
- A file without a key signature gets a printed note naming the assumed key.
- Refused: a drum track as melody, no free melodic channel. Tracks that still play the old chords in those bars are named.
- Tests: `core.harmony.harmonize_melody` checks 7 (played timing) and 8 (late entry, early end, merge);
  `cli.harmonize` part 3. Written and compiled, not run.
