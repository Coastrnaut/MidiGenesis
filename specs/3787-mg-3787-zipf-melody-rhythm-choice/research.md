# Research: MG-3787

- Decision: opt-in whole-number parameter with default 0 (MG-1477 / MG-621 pattern). Rationale: default output and
  fingerprints unchanged; samplers skip opt-in parameters. Alternative: new engine id (catalogue growth; rejected).
- Decision: durations drawn after the degrees. Rationale: the pitch sequence is the same for every rhythm on one seed,
  so the choice changes rhythm only. Alternative: interleaved draws (pitches would change too).
- Decision: Zipf over ranks eighth, quarter, sixteenth, dotted quarter, half with exponent 1, the same `zipf` helper the
  degrees use. Rationale: the most common value is the eighth, so the Zipf rhythm stays close to the engine's character.
- Decision: rhythm 0 keeps fixed 240 ticks; rhythms 1 and 2 use the start bar's beat. Rationale: byte identity for 0.
