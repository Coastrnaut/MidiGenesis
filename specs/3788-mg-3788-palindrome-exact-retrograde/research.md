# Research: MG-3788

- Decision: post-process the rendered notes with a general mirror helper. Rationale: the automaton and its draws stay
  as they are (first half identical to today's), and the helper works for any note lengths, so the planted
  mixed-length check exercises the same code. Alternative: re-run the automaton backwards per cell (exact only for the
  grid's equal lengths; rejected).
- Decision: first half = notes whose midpoint is at or before the middle. Rationale: a single rule covers odd step
  counts (the centre note mirrors onto itself) and notes crossing the middle.
- Decision: opt-in parameter, default 0. Rationale: default output, fingerprints and version unchanged.
