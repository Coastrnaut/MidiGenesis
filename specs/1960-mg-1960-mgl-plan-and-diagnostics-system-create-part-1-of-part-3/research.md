# Research: MG-1960

- Decision: compute the value with `analysis::computeMetrics` on the compiled song and read `harmony.chord_tone_ratio`
  (known only). Rationale: the same value `analyze` reports; no second definition. Alternative: a local re-implementation
  (rejected: two definitions could drift).
- Decision: run only when the genre's band edge is below 1.00. Rationale: a ratio cannot exceed 1.00, so other compiles
  skip the metric pass. Alternative: always compute (rejected: needless cost).
- Decision: compare unrounded, print three decimals. Rationale: avoids "0.97 is above 0.97" for 0.9705.
- Decision: the code is registered with an unreachable note (the census compiles no GENRE plan above an edge) naming the
  test that covers it, unless the census reaches it; the regenerated catalogues decide. Alternative: a census seed
  (rejected for now: seeds are generic plan text, the value depends on engine output).
- Decision: a public helper `chordToneFitAlarm(genre, ratio)` returns the note or nothing; the compiler uses it.
  Rationale: the exact-edge planted fault is tested directly.
- Phrase-end marking (CAP-0410 AC5) is MG-1966; nothing here.
