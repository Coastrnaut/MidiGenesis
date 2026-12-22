# Research: MG-1641

## R1 Strict restore is already strict
- Decision: keep it; prove it on the planted song. `decodeAllVersions` refuses on the first unreadable version
  (restore.cpp:45-66) and `createRestoredWorkspace` removes staging and made folders on failure (restore.cpp:167+).

## R2 Classifying versions
- Decision: a version is intact when `snapshotAt(id)` succeeds and `verifyGraph(true)` has no finding with that
  version as subject; otherwise lost with the first error code (`ws.blob.*`, `ws.envelope.*`, `ws.graph.*`).
- Rationale: matches the strict check (same decode) plus the stored hash re-check.

## R3 Rebuilding history
- Decision: re-commit each kept envelope into a new song: branch `main` first, then other branches in order of
  their fork sequence; a branch forks from the new copy of its nearest intact ancestor on the first-parent line;
  merges keep only their first parent. Kept versions are new versions (new ids), reason names the source id.
- Alternatives: copy the database and delete damaged rows (writes outside the service, forbidden); keep only the
  heads (loses intact history).

## R4 Report storage
- Decision: one `workspace.salvaged` event in the new song (ids and numbers only) plus the returned report.
- Rationale: the record travels with the song; no table or schema change.
