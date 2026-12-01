# Data model: MG-508

No schema change.

| Entity | Fields | Rules |
|---|---|---|
| AcceptanceSelection | tracks (candidate track ids; empty = all), fromBar, toBar (1-based inclusive; 0/0 = whole song), chords, sections | fromBar >= 1 and toBar >= fromBar unless both 0; tracks must exist in the candidate (`cand.partial.selection`) |
| DependencyProblem | kind (conflict, moved_outside, chord_dependency, nothing), identity, reason | plain sentence |
| SelectivePreview | target, staged (candidate, hash, author, provider, merge), selection, problems, previewHash, diff | safe() = no problems; previewHash = envelope hash of staged.merge.proposed |
| Partial acceptance (stored) | version (kind approval, author user, single parent, provider label), approve decision (rationale: candidate id, hash, selection, preview hash), revision.committed event | one transaction |
