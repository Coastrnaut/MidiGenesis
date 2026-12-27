# Data model: MG-4191

- **Naming table (present)**: (root offset from the tonic, quality) to roman, per mode; unchanged. Used by the tie-break
  and, through the cadence vocabulary, by the cadence checks.
- **Naming table (wide)**: the present table plus major (9, min7) "vi7", (0, maj7) "I7", (5, maj7) "IV7"; minor
  (0, min7) "i7". Used for the label's roman and status and for chord-map spans written with a chord symbol only.
- **Chord label** (SpanLabel): status labelled when the wide table names the winner, else unknown (as today for other
  chords); roman, root, quality, pitch classes, coverage, bass, weights, tied: unchanged in meaning.
- **Not-applicable entry** (CadenceNotApplicable): tick, reason, detail. For reason `unknown_chord`, detail is the name of
  the first of the two spans (penultimate, then final) that the wide table names but the cadence vocabulary does not
  contain; otherwise empty. JSON writes `detail` only when non-empty.
