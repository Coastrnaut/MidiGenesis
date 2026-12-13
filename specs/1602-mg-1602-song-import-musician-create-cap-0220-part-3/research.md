# Research: estimating form and chords

- Decision: sections from `formSegment` on per-track onset counts per bar; then, if only one is left, on pitch classes. It cuts too often by design (threshold = mean
  novelty), so neighbours with the same label are joined and parts under 4 bars go to the neighbour before. Alternative: a new method; rejected, the existing one is tested.
- Decision: chords by template: for each bar the share of sounding time per pitch class; score = share inside the chord minus share outside, minus 0.25 per missing
  chord tone and 0.05 per tone beyond three, plus 0.1 when the lowest first note is the root. Templates: major, minor, power chord, diminished, 7, maj7, m7, sus4.
  A chord needs a score of 0.3, two tones that sound, and at most one that does not. Two halves are used when they differ and fit better by 0.15.
- The numbers were chosen by hand from music theory, not fitted to data. Alternative: learned models; ruled out by the project's scope.
- Decision: no inversions. A bass that walks would give wrong ones, and a wrong detail in a guess costs more than a missing one.
