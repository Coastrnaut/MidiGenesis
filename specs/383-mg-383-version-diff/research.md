# Research: MG-383 Version diff

Sources: S731 (new; git-diff rename detection). Notes: docs/round3/research/mg-383-version-diff.md.

| Decision | Rationale | Alternatives |
|---|---|---|
| Notes and tracks matched by stable ID; a changed start or track is one move | Text diff tools infer renames and moves heuristically from content similarity with a threshold (S731); the song already carries stable IDs, so no guessing is needed | Similarity matching of notes (rejected: ambiguous for repeated notes) |
| Chords and sections matched by position | They carry no ID; adding IDs needs a score schema change | Score schema migration adding chord/section IDs (deferred) |
| Locks reported apart from content | Acceptance requires changed locks to be visible; a lock flip is not a musical change | Treating locked as a field (rejected: hides lock changes among edits) |
| Plan compared by state and hash only | The envelope never compiles MGL (MG-320) | Recompiling to compare (rejected) |
| Oracle independent of the implementation | Acceptance asks for independent fixtures | Golden files produced by the implementation (rejected: circular) |
