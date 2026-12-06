# Evaluation visualization (MG-276, `mg.evaluation_view.v1`)

Computation: `include/midigenesis/analysis/evaluation_view.h` (Qt-free, mg_core). Presentation: studio dock
**Evaluation** (`src/gui/evaluation.h`), tabified with Quality, Variations and Jobs.

## What is shown

| View | Definition | Notes |
|---|---|---|
| Self-similarity heatmap | MG-266 transposition-normalized bar Jaccard matrix (Foote 2000, register S028) | capped at the first 256 bars, as in MG-266 |
| Tension curve | MG-262 per-bar tonal tension proxy | unknown for bars without sounding pitched material; a proxy, not perceived tension |
| Energy curve | (onsets per quarter note) x (mean onset velocity / 127), divided by the busiest bar | 0 for bars without onsets; a proxy, not loudness or arousal |
| Per-track breakdown | default metrics `pitch.range_semitones`, `pitch.class_entropy_weighted`, `interval.mean_abs`, `rhythm.onset_entropy`, `rhythm.syncopation`, `texture.polyphony_mean`, `expressive.dynamic_range`, `harmony.dissonance_rate`, each recomputed with the unchanged registry computation on one track's notes | unknown values shown as "unknown"; audio descriptors refused (`evaluation.unsupported_family`) |
| Candidate differences | union of metric ids, B - A on the normalized scale | largest absolute difference first; rows with an unknown side last, never as 0 |

Bars run from 0 to the bar of the last note end (or the matrix size if larger). The panel recomputes only while
visible; document changes while hidden mark it stale and it recomputes when shown or on Refresh.

## Exports (Export JSON... / Export CSV..., written atomically)

- JSON: `schema`, `note`, `bars`, `self_similarity` (matrix), `tension` and `energy` (`[{bar, value|null}]`),
  `breakdown_metrics`, `tracks` (`[{track, name, role, notes, metrics:[{id, value|null, unknown, confidence}]}]`),
  `candidates` (`{a, b, note, differences:[{metric, a, b, delta}]}`).
- CSV: header `kind,row,column,value`; rows `similarity,i,j,v`, `tension,bar,,v`, `energy,bar,,v`,
  `track_metric,<track>,<metric>,v`, `difference,<metric>,a|b|delta,v`; empty value = unknown; RFC 4180 quoting.

## Tests

`tests/gui/test_evaluation.cpp` (offscreen): core view on an AABA-like fixture (repeated and transposed bars at
similarity 1), table models (counts, roles, headers), rendered plot pixels (heatmap cell colours equal the value
colour; tension and energy colours at computed curve points), exports (row counts per kind; unwritable path fails),
the studio dock and accessible names on every button and table.

Limitations: proxies describe measurable properties of the score, not listener experience; no audio view.
