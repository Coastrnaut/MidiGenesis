# Research: MG-671

- Measure: exact recurrence = share of 4-note windows of the melody line (melodyNotes, MG-617) that occur more than
  once, keyed on (pitch, duration, onset gap to the next note) for each note. Rationale: "exact" means literal repeats
  (C17-R2 concerns over-repetition); melody.motif_recurrence is transposition-invariant and so already counts
  sequences. Alternative: bar self-similarity (form.motif_recurrence) uses a 0.75 similarity threshold, not exact.
- Rejection mechanism: wrap the ScoreFn. Rationale: evolve and critiqueGuidedSearch only see scores; a sentinel -1
  makes flagged candidates lose every comparison without changing either algorithm. Alternative: a candidate filter
  inside evolve (would change mg_core evolution APIs used by other tools).
- Hard guards reused: checkSongGuards on melody.interval_entropy / stepwise_ratio / range_usage, values taken from the
  computeMetrics results the score already has (computeAllMetrics baseline values equal computeMetrics).
- CLI: --guard is stored in the config (guard:false) so resume needs no flag; giving it with --resume is refused.
