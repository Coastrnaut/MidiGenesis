# Research: MG-232 Groove algorithms

Concepts only; no groove template, quantise preset, MIDI file or recording is used or imitated.

## Sources (register `docs/research/source-register.md`)

- **S020** Witek et al. (2014), PLOS ONE (full text, CC BY): wanting-to-move and pleasure ratings follow an inverted U
  over syncopation in drum breaks. Used for: accent redistribution moves accents off the beat by a bounded amount
  rather than maximally. Limitation: self-report, single genre; no perceptual claim is made here.
- **S025** Janata, Tomic & Haberman (2012) (abstract): groove as a pleasurable urge to move linked to sensorimotor
  coupling. Used for: keeping a shared pulse (bounded deviations, layer-coherent offsets). Limitation: correlational.
- **S021** Toussaint (2005) (abstract): pulse-grid representation. Used for: the grid on which offsets are measured.
- General performance-practice concepts (no specific text relied on): swing as a long-short subdivision ratio,
  laid-back bass (playing behind the beat), push/pull between players, ghost notes as very soft anticipations,
  temporally correlated (non-white) timing deviations in human performance.

## Decisions

1. One bound for all approaches, B = floor(amount x pulse / 3); reference durations of at most a third of a pulse keep
   layers overlap-free under any two opposite shifts.
2. Correlated timing uses an AR(1) series (rho 0.9) per distinct onset, so simultaneous notes move together.
3. Swing is a ramp of the off-beat delay (0 -> B over the span) rather than a fixed ratio, to differ from the existing
   fixed-swing riff.
4. Base-free signature properties (offsets from the pulse grid) so existing strategies can be compared directly.

Alternatives: reusing `applyGroove` templates (rejected: fixed per-step templates, frozen fingerprints); learned or
extracted grooves (out of scope by the constitution).

## Provenance and licence

Original implementation, MIT; no code or data consulted or copied.
