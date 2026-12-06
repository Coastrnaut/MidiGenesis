# Research: MG-671

- Measure: exact recurrence = share of 4-note windows of the melody line (melodyNotes, MG-617) that occur more than
  once, keyed on the four pitches and the three onset gaps after snapping each onset to the nearest sixteenth note
  (ppq/4). Found in implementation: the humanizer moves onsets by up to 20 ticks and scales durations by 0.6..1.2,
  so a literal tick comparison found 0 recurrence in every generated song; durations are left out for the same reason. Rationale: "exact" means literal repeats
  (C17-R2 concerns over-repetition); melody.motif_recurrence is transposition-invariant and so already counts
  sequences. Alternative: bar self-similarity (form.motif_recurrence) uses a 0.75 similarity threshold, not exact.
- Rejection mechanism: wrap the ScoreFn. Rationale: evolve and critiqueGuidedSearch only see scores; a sentinel -1
  makes flagged candidates lose every comparison without changing either algorithm. Alternative: a candidate filter
  inside evolve (would change mg_core evolution APIs used by other tools).
- Hard guards reused: checkSongGuards on melody.interval_entropy / stepwise_ratio / range_usage, values taken from the
  computeMetrics results the score already has (computeAllMetrics baseline values equal computeMetrics).
- CLI: --guard is stored in the config (guard:false) so resume needs no flag; giving it with --resume is refused.
