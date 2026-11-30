# Data model: MG-210 Counterpoint specialist

- **CpStyle**: name, allowCrossings, forbidParallelPerfects, strongDissonance (`none` | `prepared` | `free`), weakStepwise, maxDissonance (0..1), maxSpacing (1..48), maxSimilarRun (1..64).
- **CpFinding**: code (`cp.crossing`, `cp.parallel_perfect`, `cp.strong_dissonance`, `cp.weak_dissonance`, `cp.dissonance_share`, `cp.spacing`, `cp.similar_run`, `cp.texture`), severity (Warning; Info for an allowed crossing), allowed (bool), bar, upper and lower track, tick, pitches, explanation.
- **CpMeasures**: simultaneities, crossings, parallels, dissonances, dissonanceShare, contraryShare, rhythmicIndependence, violations.
- **CpPair**: id (e.g. `STRINGS:upper/STRINGS:lower` or `LEAD/BASS`), upper track, lower track, split (bool), measures.
- **CpOptions**: tracks (empty = all), style, maxFindings 500.
- **CpReview**: style, pairs, findings, summary, commentary, provenance, error (`orch.cp.no_voices`), truncated.
- **CpRequest**: track, section, style, candidates 1..8, strategies (optional).
- **CpCandidate**: id, strategy, seed, notes (section notes of the dry run), measures, metrics (registry id -> value), distanceToCurrent, score, rationale, transaction.
- **CpResult**: candidates, dropped, error, provenance.

Errors: `orch.cp.no_voices`, `orch.cp.bad_request`, `orch.cp.locked`, `orch.cp.infeasible`.
