# Data model: MG-374 Critique revision loop

No migration. Events (subject = task id), append-only:

| Kind | Schema | Fields |
|---|---|---|
| critique.round | mg.critique.round/1 | loop, round, seed, base_token, kept, reason, finding_id, citation {tool, metric, kind, track, bar, bars, value, typical, deviation}, load_before/after, findings_before/after, deviation_before/after, objective_delta, notes_added/removed/modified, patch_hash, revision_after, candidate_branch / candidate_revision / candidate_hash (kept rounds; null otherwise), basis, aesthetic_judgement=false |
| critique.stopped | mg.critique.stopped/1 | loop, stop (max_rounds, no_findings, no_candidate, stagnation, budget, time, cancelled), detail, rounds, kept, final_load, final_findings, base_token, basis, aesthetic_judgement=false |

Blobs: kind patch = canonical JSON of the round's MG-202 transaction (content hash = patch_hash).

Candidates (kept rounds): the cumulative version (base envelope with the kept score, `envelopeWithScore`) saved by
MG-329 `saveCandidate` as one agent_patch revision by `agent:revision_specialist` on draft branch
`critique/<loop>/r<round>-<base sequence>`; the round record holds branch, revision and envelope hash. A recomputed
round that finds that branch with the same envelope hash reuses it (no duplicate). Critique transactions may change
more than notes (chords, track settings), so the whole version is stored rather than an MG-362 note patch.

Rules: rounds numbered 1..n without gaps; at most one stop record; a loop's records all name one base token; resume
state = last kept round's candidate (else base); patience counted from trailing rejected records.
