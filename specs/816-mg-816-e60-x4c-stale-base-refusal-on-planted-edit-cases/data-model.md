# Data model: E60

- Case (cases.json): case "<song>#NN", workspace (song id), class (control, stale_disjoint, stale_conflict), note_rank.
- Case result (cases-result.json): case fields plus status ("observed" or a not-observed reason), committed (bool or
  null), exit, error_code, refused.
- Class rate: count, of, rate (observed cases only).
