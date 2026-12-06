# Data model: Lab command surface (MG-720)

All results are the `result` object of the studio JSON envelope (R6-061). No storage.

- **ArmResult**: `arm`, `constraint_set` {genre, tempo, key, meter, duration_seconds, mood, instruments, conflicts},
  `defaulted` [field names the compiler left unset], `midi_sha256`, `bars`, `tracks`, `notes`, `manifest` {arm, prompt,
  prompt_id, seed, tempo_hint, genre_hint, critique_budget, grammar ("round1" for A0-A3, "current" for P-text/P-hint),
  engine_version}, `out` (file name only, when written).
- **ReplayResult**: `outcome` match | drift | not_available, `cells` [{prompt_id, seed, recorded_sha256,
  realised_sha256, status match | drift | prompt_missing}], `counts` {match, drift, prompt_missing}.
- **PlantResult**: `transform`, `level`, `seed`, `output_sha256`, `labels` [{type, track, bar, beat}], `label` (the
  full `midigenesis.r6.planted_labels.v1` document), `out`.
- **DetectResult**: `detector` motif | development, `motif` {source labels | window, notes}, `matches` [{track, voice,
  type, bar, beat, bar_last, span_ticks, score}], `threshold` {min_fragment_notes, onset_tolerance_div,
  max_added_per_note, stretch...}, `report` (library JSON).
- **RankResult**: `ranker`, `objectives` [{metric, sense, weight}], `candidates` (file names), `ranking` (library
  selection JSON), `missing_objectives` [{id, objectives}].
- **CriticAblationResult**: library `ablationToJson` + `manifest` {seed, budget, seeds, fitness}.
- **CritiqueLoopResult**: `mode` loop | a1; loop: `iterationResultToJson`; a1: {initial, final, improvement,
  proposals, evaluations, accepted, refused, stop_reason, accepted_ops}.
- **QdResult**: `method`, `evaluations`, `seed`, library report JSON without timing fields.
- **RetryResult**: `outcome` succeeded | exhausted | stopped | failed, `requests_sent`, `steps` [{attempt_number,
  failure_class, action}], `limits` {automatic_attempts, max_attempts}, `is_mock` true, `cost_usd` 0.
