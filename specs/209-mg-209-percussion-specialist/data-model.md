# Data model: MG-209 Percussion specialist

- **PercFinding**: code (`perc.channel`, `perc.unmapped_key`, `perc.timing`, `perc.duplicate`, `perc.limbs`, `perc.hihat`), severity, bar, track, keys, tick, explanation.
- **PercBar**: track, bar (1-based), hits, fill (only meaningful for a section's last bar), sectionEnd.
- **PercReview**: drum tracks, bars, findings, playable (no findings), summary, commentary, provenance, error (`orch.perc.no_drums`), truncated.
- **PercRequest**: track ("" = first drum track), section, genre ("" = none), candidates 1..8, minHitsPerBar, maxHitsPerBar (0 = unbounded), fill (bool), strategies (optional).
- **PercCandidate**: id, strategy, seed, genreMatch, hits (section notes of the dry run), meanHitsPerBar, fill, distanceToCurrent, score, rationale, transaction.
- **PercResult**: candidates, dropped, genreStrategy, error, provenance.

Errors: `orch.perc.no_drums`, `orch.perc.bad_request`, `orch.perc.locked`, `orch.perc.infeasible`.
