# Data model: MG-282

- **StagedCampaignConfig**: name, jobs (1..256), evolution defaults, finalists (1..64).
- **StagedJob**: id (1-64 chars [A-Za-z0-9._-], unique), compose request, seed, weight profile, budget.
- **JobBudget**: population (0 | 2..256), generations (0 | 1..1000), refineProposals (0..100 000), maxNotes (1..50 000 000), wallSeconds (>= 0).
- **Stage record** (jobs/<id>/<stage>.json): evolve {projectSha256, score, generationsRun, stopReason, population, generations, notes}; critique {critique, findings, provenance}; refine {projectSha256, accepted, note}; finalize = result.json {scores, counts, bestMidiSha256, request, seed, budget}.
- **LineageEntry**: seq (1..), job, stage (evolve|critique|refine|finalize|job_failed), artifact, artifactSha256, parentSha256, entrySha256.
- **StagedCheckpoint**: configSha256, sessions, lineage, finished job results, integritySha256.
- **FinalistManifest**: configSha256, note, finalists [rank, job, score, midi, midiSha256, lineageSeq].
- State per job: not started -> evolve -> critique -> refine -> finalize (complete) | job_failed.
