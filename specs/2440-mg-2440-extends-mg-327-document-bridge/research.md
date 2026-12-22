# Research: MG-2440

## R1 Walking the history
- Decision: `WorkspaceService::history(branch, kMaxHistoryLimit)` (first-parent, newest first), stop at the base id.
- Rationale: the existing read; first parents are the branch's own line, merges show as one version.
- Alternatives: `graph()` walk (reads the whole workspace, more than needed).

## R2 Combining the person's change
- Decision: `mergeEnvelopes(&base, head, personal, whole-song scope)` where `personal` is the base envelope with the
  edited score; `current` = head so locks of the head are respected (a locked clash is a conflict "locked").
- Rationale: reuses MG-384's identity rules and lock checks; no new rule.
- Alternatives: replaying the gesture as a note diff (a second, untested clash rule).

## R3 Storing
- Decision: `bridge.refresh()` then `bridge.edit(proposed.score, "reapply: " + label)`.
- Rationale: one manual edit of the person through the normal stale, lock, read-only and no-op paths (FR-004).

## R4 Planted faults
- AC-1: the test runs its assertions against a planted "MG-327 behaviour" function that drops the gesture (no version,
  empty listing) and requires the checks to fail on it.
- AC-2: a planted check against a missing id (an id the store never held) must fail, showing the reachability check reads
  the store rather than passing vacuously.

## R5 Relation to MG-1633
- `stale_edit.h` (MG-1633) re-prepares an AI part (a scoped proposal) on the current song. This feature covers a person's
  own gesture in the document bridge; it reuses the MG-384 merge instead. The check program is named
  `gesture_reapply_check` because `stale_reapply_check` is MG-1633's.
