# Data model: MCP usability (MG-627)

All entities are JSON views computed per request; nothing is stored.

| entity | fields | rules |
|---|---|---|
| TrackSummary (score.summary) | existing + `index` (0-based), `id` (stable track id), `active_sections[]` | sections in score order; a section counts when the track has a note onset in `[start, end)` of the section |
| SectionItem (score.sections) | existing + `active_tracks[]` | tracks in score order, same onset rule |
| ChordItem (score.harmony) | existing + `roman_source` | `score` when stored numeral non-empty; `derived` when computed; `none` with empty `roman` |
| StyleEntry (metrics.styles) | `name`, `calibrated`, `calibrated_metrics`, `degenerate_bands`, `advisory_metrics` | sorted by name; union of advisory and calibrated styles |
| MetricScope (evaluate.metrics) | `whole_song`, `track`, `track_index`, `section`, `from_bar`, `to_bar`, `notes` | `track_index` -1 and `track` "" without a track; bars are 1-based score bars inclusive; `notes` counts notes kept |
| MetricItem | existing + `band_degenerate` (when a calibrated band exists) | `explanation`/`direction` omitted in compact |
| ObjectiveEntry (rank/search) | `metric`, `value` (kept), `score`, `metric_value` | `score == value`; `metric_value` = metric value on the 0..1 scale of evaluate.metrics |
| CompareObjective | `metric`, `sense`, `a`, `b` (kept), `a_score`, `b_score`, `a_value`, `b_value` | absent when unknown |
| SearchIndividual | existing + `rejected_gene` | absent when not attributable |
| GenomeEntry | `track`, `strategy`, `seed` + `section` or `from_bar`/`to_bar` | as given in the gene |
| DiagnoseSlice | existing + `track_name` | `track` = 0-based index, -1 for bar/phrase |
