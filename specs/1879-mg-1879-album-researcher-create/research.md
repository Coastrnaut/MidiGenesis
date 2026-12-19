# Research: MG-1879

- Decision: hooks are figures recurring at least twice in their own song (fingerprint unit of 4 steps = 6 notes, top
  lines). Rationale: a hook is a figure the song repeats; the fingerprint is transposition- and tempo-invariant and is
  the album's existing figure definition (MG-1234). Alternatives: stored song motifs (degrees need a key, rarely
  stored); every figure (too many detector runs, noisy).
- Decision: the MG-703 motif-map detector does the search, with its song chance rate threshold. Rationale: AC-1 names it;
  no second matcher.
- Decision: bible hold-out by equal figure. Rationale: MG-1234 holds out exact statements of bible motifs the same way.
- Decision: cap four hooks per song. Rationale: bounds detector runs (each draws 1,000 chance patterns per song).
