# Research: MG-229 Counterpoint expansion

Concepts only; no exercise, cantus or melody copied. Thresholds, patterns and the search are original.

1. **Species counterpoint** (J. J. Fux, *Gradus ad Parnassum*, 1725; K. Jeppesen, *Counterpoint*; F. Salzer & C. Schachter, *Counterpoint in Composition*): second species allows weak-beat passing dissonance; third species four notes per cantus note with passing and neighbour figures; fourth species syncopation with prepared suspensions resolving down by step; fifth (florid) species mixes these values. Decision: per-species rhythm events with role-based consonance rules; suspension at the tied downbeat must resolve down by one or two semitones; at least one suspension.
2. **Consonance in two voices**: thirds, sixths, perfect fifth, octave/unison consonant; the fourth above the bass dissonant. Decision: interval classes 0, 3, 4, 7, 8, 9.
3. **Independence**: avoid parallel perfect intervals and long runs of similar motion; avoid voice crossing (pedagogy). Decision: no parallel perfects between structural sonorities; at most 3 consecutive similar motions; no crossing; at most 19 semitones apart.
4. **Playable range**: voices of about a tenth (pedagogical cantus ranges). Decision: ambitus <= 16 semitones; leaps <= minor sixth or an octave; no tritone leaps.
5. **Invertible counterpoint at the octave** (pedagogy): fifths become fourths when inverted, so only thirds, sixths and octaves are safe. Decision: inner intervals restricted to thirds and sixths.
6. **Imitation**: a voice repeats material of another after a delay; here only the rhythm is imitated (original simplification), one bar later.

Alternatives considered: constraint solvers or learned models (rejected: new dependency / out of scope); reuse of the MG-029 first-species generator (kept unchanged; its line generator does not cover multi-note rhythms).

No composer's style is imitated beyond textbook rules.
