# Data Model: MG-192

- **Target** (MG-186): `session_id`, `project_id`, `candidate_id`?.
- **Assessment**: {`aesthetic_judgement`: false, `statement`: string}.
- **evaluate.gate**: target + `required_roles` 0..13 role names, `exact_bars` 1..100000, `enforce_ranges` (default true) →
  `passed`, `errors`, `warnings`, `diagnostics` (<= 200) [{`severity` info|warning|error, `code`, `message`, `track_id`, `note_id`,
  `tick`}], `truncated`, `lock_reference` project|none.
- **evaluate.metrics**: target + `family`?, `ids`? (1..64 strings), `style`? (enum), `offset`, `limit` 1..200 (default 50) → page
  of {`id`, `family`, `kind`, `version`, `value`? (0..1), `raw`, `units`, `confidence`, `unknown`, `explanation`, `direction`,
  `advisory_low`, `advisory_high`, `fit`?, `fit_source`?, `band_low`?, `band_high`?}; `summary` {`known`, `unknown`,
  `mean_confidence`}; `assessment`.
- **evaluate.diagnose**: target + `metric` (1..64), `kinds` subset of bar|track|phrase, `threshold` 0.01..1 (default 0.15),
  `max_flagged` 1..50 (default 10) → `metric`, `global` {value?, confidence, unknown}, `typical` {bar?, track?, phrase?},
  `flagged` [{`kind`, `label`, `start_bar`, `end_bar`, `track`, `value`, `deviation`, `confidence`, `suggestion`, `note_ids`
  (<= 64), `note_count`}], `slices`, `assessment`.
- **evaluate.compare**: `session_id`, `project_id`, `candidate_a`?, `candidate_b`, `ids`?, `objectives`? 1..16 {`metric`, `sense`
  more|less|target, `low` 0..1, `high` 0..1, `weight` 0..100} → `rows` (<= 200) {`metric`, `a`?, `b`?, `delta`?}, `objectives`
  [{`metric`, `sense`, `a`?, `b`?}], `relation` a_dominates|b_dominates|equal|incomparable|none, `assessment`.
- **evaluate.uncertainty**: target + `perturbation` transpose|tempo|velocity|thin, `steps` 1..6 (3), `ids`? → `rows` {`metric`,
  `values` (number|null per step), `max_abs_change`, `classification`}, `confidence` {`known`, `unknown`, `mean_confidence`,
  `min_confidence`}, `assessment`.
