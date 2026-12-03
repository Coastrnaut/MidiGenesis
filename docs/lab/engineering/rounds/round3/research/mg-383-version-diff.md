# MG-383 Version diff: research notes

Round 3 research note (one file per feature). New source S731 is registered in docs/lab/engineering/research/sources.json and
docs/lab/engineering/research/source-register.md (read live on 2026-12-01, read-only page fetch). Claims are paraphrased. Nothing was
downloaded or committed.

| ID | Source | Exact section | Paraphrase | Design hypothesis | Alternatives | Test |
|---|---|---|---|---|---|---|
| S731 | git-diff documentation | OPTIONS: -M / --find-renames | A deleted and an added file are paired as a rename when their content is similar enough (threshold, default 50 percent). | Song notes and tracks carry stable IDs, so moves are reported exactly by identity rather than inferred from similarity. | Similarity matching; position-only matching. | `core.workspace_version_diff_standalone` |

## Design summary

`mg::ws::diffEnvelopes(from, to)` compares notes and tracks by stable ID (a changed start or track is one move),
chords by start tick and sections by start bar (no IDs in the score), constraints by ID, the plan by state, content hash
and detach reason (never compiled), and song settings; lock changes of every kind (note, track, chord, section, region)
are reported separately from content changes. Lists are sorted by identity. `diffVersions` resolves revision ids,
branch heads and named versions through verified reads and writes nothing. MG-384 and MG-385 reuse the identities.

## Limits

Position identity for chords and sections: a chord whose start moves is reported as removed plus added. Controller
events are compared per track as an ordered list. Timing is measured on this host only. No GUI comparison view here.
