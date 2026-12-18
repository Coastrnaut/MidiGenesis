# Research: MG-3671

- R1 Written grid: the harness rebuilt with swing off, late=0 and lane looseness 0 (random calls for looseness skipped,
  loudness spread kept). Decision: the same in the expander behind an option. Alternatives: re-deriving the grid from the
  chart events (rejected: pairing needs the same note order as the delivered build).
- R2 Bend classes: bendcheck.py's rule (late reset within 45 ticks with the bend set before the note; left bent when no
  reset, or reset over 45 ticks later with the bend set over 60 ticks before). Decision: port unchanged; read the delivered
  bytes (Music F-8).
- R3 Answers: the word rule on pattern names only; drum patterns excluded.
