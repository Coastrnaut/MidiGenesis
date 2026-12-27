# Research: MG-1451

- Decision: reuse `edit::regenerateRegion` + `edit::checkScopedResult`. Rationale: MG-1059 already guarantees lock safety and outside-scope identity and reports the first offending note. Alternative: new regeneration code (duplicate risk).
- Decision: alternatives are stored candidates of one chooser task. Rationale: `compareCandidates` and the inbox reject flow need stored candidate records. Alternative: bare draft branches as in MG-1452 (no metric comparison without a record).
- Decision: seeds `seed + k`. Rationale: reproducible and distinct. Alternative: random seeds (not repeatable).
- Decision: melody = first Lead track. Rationale: `TrackRole` has Lead and no separate melody role. Alternative: ask the musician (UI split can add an override).
