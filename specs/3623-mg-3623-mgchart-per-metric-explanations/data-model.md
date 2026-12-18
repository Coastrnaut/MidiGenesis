# Data Model: Per-metric explanations (MG-3623)

## Score report (input; produced by `suggest --json`)
- `chart`, `midi`: each with `score` (0..1), `coverage`, `terms` {metric: {value, weight, contribution}}, `known` {metric: ...}, `unknown` {metric: reason}.
- Added by this feature: `midi.melody` {weighted_terms_track, melody_source (lead|theme|fallback|none), melody_source_tracks[], note};
  `midi.unknown` {metric: "unknown: ..."}; `midi.explanations` {metric: measured counts}; `chart.unknown` {metric: reason}.

## Term explanation (`mg.term.explanation/1`, output)
- `sides.chart`, `sides.midi`: `score` [before, after], `delta`, `coverage` [before, after], `terms` (rows sorted by points ascending),
  `lost`, `gained`, `lost_reasons`, `comparable` (no lost and no gained), `weakest` (metric or null), `tie` (|delta| <= floor).
- `refusals`: list of strings (lost known term, gained terms, silent_new, needs_probe).
- `audio`: "not measured (reported separately)".
- `shared_sources`: {terms, independent_votes: false, note}.
- `melody`: copied from the child's `midi.melody`.
- `velocity` (optional): span [before, after] in 0..127, units, chart_points_per_unit, chart_points, reconciled.
- `timing` (optional): moved, one_tick, max_ticks, one_tick_off_grid, weakness_gain, timing_chart_points, one_tick_only, first[<=5]; or status "note counts differ: shifts not paired".
- `silent`, `silent_new` (optional, when a key map is given).

## Term row
- metric, before, after, share [before, after], delta (when known on both), points, unknown_reason (when unknown in the child), measured (child's explanation).

## Validation rules
- A row's points sum per side equals 100 x side delta (by construction of contributions).
- `comparable` is false whenever `lost` or `gained` is non-empty, and each such case adds a refusal.
