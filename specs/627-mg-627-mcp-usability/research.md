# Research: MCP usability (MG-627)

Sources: `docs/lab/engineering-plan.md` EP-19, `docs/lab/mcp-trial.md` (proposals P4-P8, P10-P12, quoted errors
1-11), current tool code in `src/mcp/*_tools.cpp`, predecessor specs MG-618 (gate track ids), MG-622 (guards) and
MG-626 (authoring). No external sources are added (no new source IDs).

## R-1 Section activity map (P4)

- Decision: `active_sections` per track in `score.summary` and `active_tracks` per section in `score.sections`,
  computed from note onsets inside each section's tick window.
- Rationale: one call (`score.summary`) gives the agent the map the trial had to probe with `score.notes`; the
  per-section view is free and helps arrangement questions.
- Alternatives: make `generator.apply`/search genes skip inactive sections (changes mutation semantics; rejected for
  this feature, noted as follow-up); a separate tool (one more call).

## R-2 Named failing gene (P5)

- Decision: attribute transaction refusals via the diagnostic path `/ops/<i>` (gene `i/2`, two ops per gene) and
  guard refusals via the finding's region label; aggregate `code x n [gene i TRACK region]` in the failure message;
  `rejected_gene` per individual; regions in genome entries.
- Alternatives: per-gene dry-run before search (extra cost, changes the evaluation count).

## R-3 Styles list (P6)

- Decision: new read-only `metrics.styles` tool (catalog family next to `metrics.catalog`) listing union of advisory
  table styles and calibrated styles with counts; the unknown-style refusal points to it.
- Alternatives: an enum in the `style` schema (the trial's first suggestion): enum text bloats every
  `tools/list` and does not tell calibrated from advisory; kept the free pattern.

## R-4 Consistent track ids (P7)

- Finding: MG-618 already gives gate diagnostics `track` and 0-based `track_index`; `evaluate.diagnose` slices give
  only an integer `track` (0-based index, -1 for bar/phrase slices). Decision: add `track_name`; add `index` and
  stable `id` to `score.summary` tracks so `track_id` (stable) and `track_index` both join to the summary.

## R-5 Per-track metric scope (P8)

- Decision: `evaluate.metrics` scope by track and section or score bars, computed on a filtered copy (same technique
  as MG-272 localization track slices: other tracks' notes cleared). Melody metrics then measure the scoped track
  (the melody line picks the lead or the highest pitched non-empty track).
- Alternatives: diagnose-against-band option (P8 second half): deferred, follow-up.

## R-6 Compact outputs and score labels (P10, P11)

- Decision: opt-in `compact`; labels added beside old fields (`score`, `metric_value`, `a_score`...), old fields
  documented as kept for compatibility. Measured size target: compact full-catalogue metrics ≤ 50% of default.

## R-7 Journey song and named metric

- Measurement (existing Release server, style `pop_rock`, before this feature): `rock_iron_road` reads
  `melody.stepwise_ratio` 0.406 below the calibrated band 0.458..0.783 and `melody.interval_entropy` 0.763 above
  0.503..0.669; gate passes. These bands are non-degenerate. Decision: journey on `rock_iron_road`, LEAD track,
  `melody.stepwise_ratio` (style `pop_rock`), searched with a target objective on the band; final song/metric/seed
  confirmed by the test and recorded in the evidence (if the search cannot reach the band, another corpus song/metric
  from the same measurement is used and recorded).

## R-8 Roman numerals (P12)

- Finding: compiled MGL chords leave `ChordEvent::roman` empty. Decision: derive in the MCP view from the key in
  force (key changes honoured), same numeral rules as the mutation catalogue's `romanFor` (degree, b/# for chromatic
  roots, case by quality); `roman_source` tells stored from derived. Inversions not shown.

## R-9 Degenerate calibrated bands review (P12)

- Finding: bands are `[q10 - 0.02, q90 + 0.02]` clamped to 0..1 (`kCalibrationBandMargin`). When the synthetic
  calibration set gives a constant value, q10 = q90 and the band collapses to width ≤ 0.04: `0..0.02` (constant 0),
  `0.98..1` (constant 1), `0.48..0.52` (constant 0.5). Measured on the corpus with `pop_rock`, such bands include
  `harmony.cadence_strength`, `melody.leap_recovery`, `harmony.chromaticism`, `arrangement.section_contrast`,
  `form.motif_recurrence`, `rhythm.density_consistency` and others: songs read "above"/"below" for values that are
  ordinary. The full list per style is produced by `metrics.styles` (`degenerate_bands`) and by the test log.
- Decision: in the MCP interpretation, a degenerate band falls back to the advisory range with
  `band_degenerate: true`; calibration data and `mg_core` unchanged (no fixture hash change). Recalibrating with a
  richer set is a follow-up for the calibration owner.
