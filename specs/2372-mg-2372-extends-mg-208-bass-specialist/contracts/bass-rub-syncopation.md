# Contract: bass rubs and syncopated kicks (MG-2372)

analyseBass(snapshot, options):
- options.deliberateRubs non-empty: each id validated (orch.bass.rub in BassReview::error, no findings); rubs give
  `bass.deliberate_rub` Info findings, no `bass.flam`, not in measures.flams; measures.deliberateRubs = count.
- options.syncopatedKicks: measures.syncopated*; each missed kick a `bass.syncopated_kick_missed` Info finding.
- Summary text gains ", N deliberate rubs" / ", syncopated kicks met a/b" only when set.
- bassReviewToJson adds `deliberate_rubs` / `syncopated_kicks`, `syncopated_met`, `syncopated_alignment` under
  measures only when set.

proposeBassLines(snapshot, request):
- request.deliberateRubs: validated against the snapshot (error orch.bass.rub); each candidate keeps them (dropped
  "<tag>: lost deliberate rub <id>" otherwise), keptRubs listed, flams exclude them, rationale appends
  " Deliberate rubs kept: <n> (notes <ids>)."
- request.syncopatedKicks: score = round4(0.8 x base + 0.2 x (share < 0 ? 0.5 : share)); rationale appends
  " Syncopated kicks met <share or n/a>."
- Options off: byte-identical to MG-208.
