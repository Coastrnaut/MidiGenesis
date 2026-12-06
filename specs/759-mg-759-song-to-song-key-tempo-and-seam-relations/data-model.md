# Data model: MG-759

- RelationPlan (`mg.album.relations/1`): pairs[n-1] of {key: same|relative|dominant|subdominant|step|free,
  tempo: {relation: band|half_double|free, min, max}, seams: {metric id: [min, max]}}. Validation per plan §Design 1.
- PairResult: {pair: [i, i+1] (1-based), tracks: [id, id], key: {declared, measured: {keys, fifths, profile_distance},
  outcome}, tempo: {declared, measured: {bpm_end, bpm_start, ratio}, outcome}}.
- SeamResult: {pair, windows: {bars_before, bars_after, window_short}, metrics: {id: {value | reason, band, outcome}}}.
- RelationsReport: {schema `mg.album.relations_report/1`, plan_source, pairs[], seams[], outcome}.
