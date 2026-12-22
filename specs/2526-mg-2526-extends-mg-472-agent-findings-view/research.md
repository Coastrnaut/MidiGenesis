# Research: MG-2526

## Decision 1: link by revision id, resolve with snapshotAt

- Decision: `resolveFindingAt(song, revision, finding)` reads `song.snapshotAt(revision)` and calls the existing
  `resolveTarget(score, finding.track, finding.bar, finding.bars, finding.noteIds)`, then sets `target.revision`.
- Rationale: revisions are immutable; the same inputs as the view give the same target on the same revision.
- Alternatives: store a copy of each target (rejected: duplicates data and still cannot jump to the old notes).

## Decision 2: stale by token

- Decision: `findingsViewStale(song, view)` is `song.snapshot(view.branch).token != view.token`.
- Rationale: the token names the head version exactly; reading stores nothing.

## Decision 3: text unchanged

- Decision: no field is added to any `text()`; the planted check compares the view text with the MG-472 shape.
